#include "mainsvrt/system/StackDump.h"
#include "mainsvrt/config/Config.h"

#include <dbghelp.h>

#include <cstdio>
#include <cwchar>
#include <mutex>
#include <new>

namespace mainsvrt {
namespace {

constexpr unsigned maxFrames = 32;
std::mutex captureMutex;

class ArchiveFile {
public:
    explicit ArchiveFile(const std::wstring& path)
        : handle_(CreateFileW(path.c_str(), GENERIC_WRITE | DELETE, FILE_SHARE_READ, nullptr,
                              CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr))
    {
    }

    ArchiveFile(const ArchiveFile&) = delete;
    ArchiveFile& operator=(const ArchiveFile&) = delete;

    ~ArchiveFile()
    {
        if (IsOpen()) {
            if (!preserved_) {
                FILE_DISPOSITION_INFO disposition{};
                disposition.DeleteFile = TRUE;
                SetFileInformationByHandle(handle_, FileDispositionInfo, &disposition, sizeof disposition);
            }
            CloseHandle(handle_);
        }
    }

    bool IsOpen() const { return handle_ != INVALID_HANDLE_VALUE; }
    HANDLE Handle() const { return handle_; }
    void Preserve() { preserved_ = true; }

private:
    HANDLE handle_;
    bool preserved_ = false;
};

template <typename... Args>
bool WriteLine(HANDLE report, const char* format, Args... args)
{
    char line[MAX_PATH + 96];
    const int length = std::snprintf(line, sizeof line, format, args...);
    if (length < 0 || static_cast<std::size_t>(length) >= sizeof line) {
        return false;
    }
    const auto size = static_cast<DWORD>(length);
    DWORD written = 0;
    return WriteFile(report, line, size, &written, nullptr) && written == size;
}

bool CaptureContext(const StackDumpWorker& worker, CONTEXT& context)
{
    if (!worker.handle || worker.id == GetCurrentThreadId() ||
        GetThreadId(worker.handle) != worker.id || GetProcessIdOfThread(worker.handle) != GetCurrentProcessId()) {
        return false;
    }
    context.ContextFlags = CONTEXT_FULL;
    if (SuspendThread(worker.handle) == DWORD(-1)) {
        return false;
    }
    const BOOL captured = GetThreadContext(worker.handle, &context);
    const DWORD resumed = ResumeThread(worker.handle);
    return captured && resumed != DWORD(-1);
}

bool WriteWorkerFrames(HANDLE report, const StackDumpWorker& worker)
{
    CONTEXT context{};
    if (!CaptureContext(worker, context)) {
        return WriteLine(report, "Stack context unavailable\r\n");
    }
    if (!WriteLine(report, "Frame 0: %08lx\r\n", context.Eip)) {
        return false;
    }

    // The worker has resumed. Walk only frame pointers in its captured stack allocation.
    MEMORY_BASIC_INFORMATION stack{};
    if (!VirtualQuery(reinterpret_cast<const void*>(context.Esp), &stack, sizeof stack) || stack.State != MEM_COMMIT) {
        return true;
    }
    DWORD frame = context.Ebp;
    for (unsigned index = 1; index < maxFrames; ++index) {
        MEMORY_BASIC_INFORMATION region{};
        if (frame < context.Esp || (frame % sizeof(DWORD)) ||
            !VirtualQuery(reinterpret_cast<const void*>(frame), &region, sizeof region) ||
            region.AllocationBase != stack.AllocationBase || region.State != MEM_COMMIT ||
            (region.Protect & (PAGE_GUARD | PAGE_NOACCESS))) {
            break;
        }
        DWORD pair[2];
        const auto offset = frame - reinterpret_cast<ULONG_PTR>(region.BaseAddress);
        if (offset > region.RegionSize || region.RegionSize - offset < sizeof pair) {
            break;
        }
        SIZE_T bytes = 0;
        if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(frame), pair, sizeof pair, &bytes) ||
            bytes != sizeof pair || !pair[1]) {
            break;
        }
        if (!WriteLine(report, "Frame %u: %08lx\r\n", index, pair[1])) {
            return false;
        }
        if (pair[0] <= frame) {
            break;
        }
        frame = pair[0];
    }
    return true;
}

bool WriteModuleList(HANDLE report)
{
    if (!WriteLine(report, "Module list:\r\n")) {
        return false;
    }
    const auto module = GetModuleHandleA(nullptr);
    char filename[MAX_PATH] = {};
    const auto pathSize = module ? GetModuleFileNameA(module, filename, static_cast<DWORD>(sizeof filename)) : 0;
    const auto timestamp = CConfig::GetTimeStamp();
    constexpr int koreaOffsetSeconds = 9 * 60 * 60;
    const auto koreaTime = static_cast<std::time_t>(timestamp) + koreaOffsetSeconds;
    std::tm korea{};
    if (!pathSize || pathSize >= sizeof filename || !timestamp || gmtime_s(&korea, &koreaTime) != 0) {
        return true;
    }
    return WriteLine(report, "%s, loaded at 0x%08lx - %02d/%02d/%02d %02d:%02d:%02d (KR)\r\n",
                     filename, static_cast<unsigned long>(reinterpret_cast<ULONG_PTR>(module)),
                     korea.tm_year % 100, korea.tm_mon + 1, korea.tm_mday,
                     korea.tm_hour, korea.tm_min, korea.tm_sec);
}

bool WriteReport(HANDLE report, const SYSTEMTIME& now, std::time_t serverStarted,
                 const std::vector<StackDumpWorker>& workers)
{
    std::tm started{};
    if (localtime_s(&started, &serverStarted) != 0 ||
        !WriteLine(report, "[%lx %04d/%02d/%02d %02d:%02d:%02d]: Dump Stack =======================\r\n",
                   GetCurrentThreadId(), now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond) ||
        !WriteLine(report, "start at %02d/%02d/%02d %02d:%02d:%02d\r\n",
                   started.tm_year % 100, started.tm_mon + 1, started.tm_mday,
                   started.tm_hour, started.tm_min, started.tm_sec)) {
        return false;
    }
    for (std::size_t index = 0; index < workers.size(); ++index) {
        if (!WriteLine(report, "Call Stack Information %zu (%lx):\r\n", index, workers[index].id) ||
            !WriteWorkerFrames(report, workers[index])) {
            return false;
        }
    }
    return WriteModuleList(report);
}

} // namespace

bool WriteStackDump(const std::wstring& directory, std::time_t serverStarted,
                    const std::vector<StackDumpWorker>& workers)
{
    if (directory.empty()) {
        return false;
    }
    std::wstring reportPath;
    std::wstring dumpPath;
    const std::lock_guard<std::mutex> lock(captureMutex);
    SYSTEMTIME now{};
    GetLocalTime(&now);
    try {
        std::wstring archive = directory;
        if (archive.back() != L'\\' && archive.back() != L'/') {
            archive += L'\\';
        }
        archive += L"Exception";
        const DWORD attributes = GetFileAttributesW(archive.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY) ||
            (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
            return false;
        }
        wchar_t base[32];
        if (swprintf_s(base, sizeof base / sizeof *base, L"\\%02d%02d%02d.%02d%02d%02d.dbg",
                       now.wYear % 100, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond) < 0) {
            return false;
        }
        archive += base;
        reportPath = archive + L".txt";
        dumpPath = archive + L".dmp";
    } catch (const std::bad_alloc&) {
        return false;
    }

    ArchiveFile report(reportPath);
    if (!report.IsOpen()) {
        return false;
    }
    ArchiveFile dump(dumpPath);
    if (!dump.IsOpen() || !WriteReport(report.Handle(), now, serverStarted, workers) ||
        !MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), dump.Handle(), MiniDumpNormal,
                           nullptr, nullptr, nullptr)) {
        return false;
    }
    report.Preserve();
    dump.Preserve();
    return true;
}

} // namespace mainsvrt
