#include "mainsvrt/net/CompletionPort.h"

#include <array>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iterator>
#include <string>

namespace {

constexpr DWORD probeTimeout = 3000;

class WorkerProbe : public mainsvrt::CIOCompletionTarget {
public:
    WorkerProbe(const std::array<DWORD, 2>& workers, HANDLE arrived, HANDLE release)
        : workers_(workers), arrived_(arrived), release_(release)
    {
    }

    void OnCompletion(bool success, DWORD transferred, OVERLAPPED* overlapped) noexcept override
    {
        const DWORD threadId = GetCurrentThreadId();
        if (!success || transferred != 1 || overlapped || (threadId != workers_[0] && threadId != workers_[1])) {
            return;
        }
        const LONG bit = threadId == workers_[0] ? 1L : 2L;
        if ((InterlockedOr(&seen_, bit) | bit) == 3) {
            SetEvent(arrived_);
        }
        // Holding the first callback open lets the second worker take the other completion.
        WaitForSingleObject(release_, probeTimeout);
    }

private:
    const std::array<DWORD, 2> workers_;
    const HANDLE arrived_;
    const HANDLE release_;
    volatile LONG seen_ = 0;
};

bool BothWorkersDispatch(mainsvrt::CIOCompletionPort& port, const std::array<DWORD, 2>& workers)
{
    const HANDLE arrived = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    const HANDLE release = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!arrived || !release) {
        if (arrived) CloseHandle(arrived);
        if (release) CloseHandle(release);
        return false;
    }

    WorkerProbe probe(workers, arrived, release);
    const bool dispatched = port.Post(probe, 1) && port.Post(probe, 1) &&
        WaitForSingleObject(arrived, probeTimeout) == WAIT_OBJECT_0;
    SetEvent(release);
    port.Close();
    CloseHandle(release);
    CloseHandle(arrived);
    return dispatched;
}

std::wstring ReadReportFilename(const std::wstring& archive)
{
    WIN32_FIND_DATAW file = {};
    const HANDLE search = FindFirstFileW((archive + L"\\*.dbg.txt").c_str(), &file);
    if (search == INVALID_HANDLE_VALUE) {
        return {};
    }
    const std::wstring filename = file.cFileName;
    const bool singleFile = !FindNextFileW(search, &file) && GetLastError() == ERROR_NO_MORE_FILES;
    FindClose(search);
    constexpr std::size_t timestampLength = 13;
    if (!singleFile || filename.size() != timestampLength + 8 || filename[6] != L'.' ||
        filename.compare(timestampLength, 8, L".dbg.txt") != 0) {
        return {};
    }
    for (std::size_t index = 0; index < timestampLength; ++index) {
        if (index != 6 && (filename[index] < L'0' || filename[index] > L'9')) {
            return {};
        }
    }
    return filename;
}

std::string ReadTextFile(const std::wstring& path)
{
    std::ifstream stream(path.c_str(), std::ios::binary);
    return {std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>()};
}

bool CheckArchive(const std::wstring& archive, const std::array<DWORD, 2>& workers)
{
    const auto reportName = ReadReportFilename(archive);
    if (reportName.empty()) {
        return false;
    }
    const auto reportPath = archive + L"\\" + reportName;
    const auto dumpPath = reportPath.substr(0, reportPath.size() - 4) + L".dmp";
    const auto report = ReadTextFile(reportPath);
    if (report.find("Dump Stack =======================\r\n"
                    "start at 21/02/03 04:05:06\r\n") == std::string::npos) {
        return false;
    }
    std::size_t position = 0;
    for (std::size_t index = 0; index < workers.size(); ++index) {
        char heading[64] = {};
        std::snprintf(heading, sizeof heading, "Call Stack Information %u (%lx):\r\n",
                      static_cast<unsigned>(index), workers[index]);
        position = report.find(heading, position);
        if (position == std::string::npos) {
            return false;
        }
        position += std::char_traits<char>::length(heading);
    }
    const auto module = report.find("Module list:\r\n", position);
    if (module == std::string::npos || report.find(", loaded at 0x", module) == std::string::npos ||
        report.find(" (KR)\r\n", module) == std::string::npos) {
        return false;
    }

    std::ifstream dump(dumpPath.c_str(), std::ios::binary);
    char signature[4] = {};
    return static_cast<bool>(dump.read(signature, sizeof signature)) &&
        std::string(signature, sizeof signature) == "MDMP";
}

} // namespace

bool RunStackDumpTests()
{
    wchar_t rootPath[MAX_PATH] = {};
    if (!GetTempFileNameW(L".", L"msd", 0, rootPath) || !DeleteFileW(rootPath) ||
        !CreateDirectoryW(rootPath, nullptr)) {
        return false;
    }
    const std::wstring root = rootPath;
    const auto archive = root + L"\\Exception";
    const auto markerPath = archive + L"\\unrelated.txt";

    std::tm start = {};
    start.tm_year = 121;
    start.tm_mon = 1;
    start.tm_mday = 3;
    start.tm_hour = 4;
    start.tm_min = 5;
    start.tm_sec = 6;
    start.tm_isdst = -1;
    const auto serverStarted = std::mktime(&start);

    mainsvrt::CIOCompletionPort port;
    if (serverStarted == static_cast<std::time_t>(-1) || !port.Open(0)) {
        return false;
    }
    const std::array<DWORD, 2> workers{{port.AddThread(), port.AddThread()}};
    if (!workers[0] || !workers[1] || port.DumpWorkerStacks(root, serverStarted) ||
        GetFileAttributesW(archive.c_str()) != INVALID_FILE_ATTRIBUTES ||
        !CreateDirectoryW(archive.c_str(), nullptr)) {
        return false;
    }
    const std::string marker = "unrelated fixture file";
    {
        std::ofstream file(markerPath.c_str(), std::ios::binary);
        file << marker;
        file.close();
        if (!file) {
            return false;
        }
    }
    return port.DumpWorkerStacks(root, serverStarted) && CheckArchive(archive, workers) &&
        ReadTextFile(markerPath) == marker && BothWorkersDispatch(port, workers);
}
