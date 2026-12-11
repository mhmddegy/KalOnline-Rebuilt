#include "dbsvrt/system/IOException.h"

#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif
#include <winsock2.h>
#include <windows.h>
#include <dbghelp.h>

#include <cstdarg>
#include <ctime>
#include <cstdio>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")

namespace dbsvrt { namespace system {

namespace {

void WriteText(HANDLE file, const char* text)
{
    if (file == INVALID_HANDLE_VALUE || text == nullptr) return;
    DWORD written = 0;
    WriteFile(file, text, static_cast<DWORD>(lstrlenA(text)), &written, nullptr);
}

void WriteFormat(HANDLE file, const char* format, ...)
{
    char buffer[1024] = {};
    va_list args;
    va_start(args, format);
    _vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, format, args);
    va_end(args);
    WriteText(file, buffer);
}

void CreateMiniDump()
{
    HANDLE file = CreateFileA(
        CIOException::DumpPath().c_str(),
        GENERIC_WRITE,
        0,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    if (file == INVALID_HANDLE_VALUE) return;

    MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal, nullptr, nullptr, nullptr);
    CloseHandle(file);
}

bool ReadDwordSafe(const DWORD* address, DWORD* value)
{
    __try {
        *value = *address;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *value = 0;
        return false;
    }
}

void WriteStackWords(HANDLE file, DWORD* cursor, DWORD start, DWORD end, DWORD stackTop)
{
    if (*cursor < start) {
        *cursor = start & 0xFFFFFFE0;
    }
    DWORD limit = end <= stackTop ? ((end + 31) & 0xFFFFFFE0) : stackTop;
    char line[96] = {};
    char* out = line;
    while (*cursor < limit) {
        if ((*cursor & 0x1F) == 0) {
            out += wsprintfA(out, "%08x:", *cursor);
        }
        DWORD value = 0;
        ReadDwordSafe(reinterpret_cast<const DWORD*>(*cursor), &value);
        out += wsprintfA(out, " %08x", value);
        *cursor += 4;
        if ((*cursor & 0x1F) == 0) {
            WriteFormat(file, "%s\r\n", line);
            line[0] = 0;
            out = line;
        }
    }
}

bool IsMainModuleAddress(DWORD64 address)
{
    MEMORY_BASIC_INFORMATION memory = {};
    return VirtualQuery(reinterpret_cast<LPCVOID>(address), &memory, 0x1C) &&
           memory.AllocationBase == GetModuleHandleA(nullptr);
}

void WriteSymbolFrame(HANDLE file, const STACKFRAME64& frame, DWORD* stackCursor, DWORD stackTop)
{
    WriteStackWords(
        file,
        stackCursor,
        static_cast<DWORD>(frame.AddrFrame.Offset - 16),
        static_cast<DWORD>(frame.AddrFrame.Offset + 12),
        stackTop);
    WriteFormat(file, "\r\n%08x  %08x ", static_cast<DWORD>(frame.AddrFrame.Offset), static_cast<DWORD>(frame.AddrPC.Offset));

    char symbolBuffer[sizeof(SYMBOL_INFO) + 512] = {};
    SYMBOL_INFO* symbol = reinterpret_cast<SYMBOL_INFO*>(symbolBuffer);
    symbol->SizeOfStruct = 600;
    symbol->MaxNameLen = 512;
    DWORD64 displacement = 0;
    char undecorated[512] = {};

    if (!IsMainModuleAddress(frame.AddrPC.Offset) &&
        SymFromAddr(GetCurrentProcess(), frame.AddrPC.Offset, &displacement, symbol) &&
        (WriteFormat(file, "%s +%x\r\n", symbol->Name, static_cast<DWORD>(displacement)),
         UnDecorateSymbolName(symbol->Name, undecorated, sizeof(undecorated), 0),
         true)) {
        IMAGEHLP_LINE64 line = {};
        line.SizeOfStruct = 24;
        DWORD lineDisplacement = 0;
        if (SymGetLineFromAddr64(GetCurrentProcess(), frame.AddrPC.Offset, &lineDisplacement, &line)) {
            WriteFormat(file, "%s %d %s\r\n", line.FileName, line.LineNumber, undecorated);
        } else {
            char filename[MAX_PATH + 12] = {};
            MEMORY_BASIC_INFORMATION memory = {};
            if (VirtualQuery(reinterpret_cast<LPCVOID>(frame.AddrPC.Offset), &memory, 0x1C)) {
                GetModuleFileNameA(reinterpret_cast<HMODULE>(memory.AllocationBase), filename, MAX_PATH);
            }
            WriteFormat(file, "%s %s\r\n", filename, undecorated);
        }
    } else {
        char filename[MAX_PATH + 12] = {};
        MEMORY_BASIC_INFORMATION memory = {};
        if (VirtualQuery(reinterpret_cast<LPCVOID>(frame.AddrPC.Offset), &memory, 0x1C)) {
            GetModuleFileNameA(reinterpret_cast<HMODULE>(memory.AllocationBase), filename, MAX_PATH);
        }
        WriteFormat(file, "%s %s\r\n", filename, undecorated);
    }

    WriteFormat(
        file,
        "Params:   %08x %08x %08x %08x\r\n",
        static_cast<DWORD>(frame.Params[0]),
        static_cast<DWORD>(frame.Params[1]),
        static_cast<DWORD>(frame.Params[2]),
        static_cast<DWORD>(frame.Params[3]));
}

void WriteModuleList(HANDLE file)
{
    WriteText(file, "Module list:\r\n");
    HMODULE module = GetModuleHandleA(nullptr);
    char path[MAX_PATH] = {};
    if (!GetModuleFileNameA(module, path, sizeof(path))) return;

    const BYTE* base = reinterpret_cast<const BYTE*>(module);
    const IMAGE_DOS_HEADER* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return;
    const IMAGE_NT_HEADERS* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return;

    const std::time_t stamp = static_cast<std::time_t>(nt->FileHeader.TimeDateStamp) + 9 * 60 * 60;
    std::tm kr = {};
    gmtime_s(&kr, &stamp);
    WriteFormat(
        file,
        "%s, loaded at 0x%08x - %02d/%02d/%02d %02d:%02d:%02d (KR)\r\n",
        path,
        reinterpret_cast<DWORD>(module),
        kr.tm_year % 100,
        kr.tm_mon + 1,
        kr.tm_mday,
        kr.tm_hour,
        kr.tm_min,
        kr.tm_sec);
}

void WriteThreadStackWalk(HANDLE file, HANDLE thread)
{
    if (thread == nullptr || thread == INVALID_HANDLE_VALUE) return;

    SuspendThread(thread);
    CONTEXT context = {};
    context.ContextFlags = CONTEXT_FULL;
    if (!GetThreadContext(thread, &context)) {
        ResumeThread(thread);
        return;
    }

    WriteText(file, "\r\nRegisters:\r\n");
    WriteFormat(file, "EAX=%08x CS=%04x EIP=%08x EFLGS=%08x\r\n", context.Eax, context.SegCs, context.Eip, context.EFlags);
    WriteFormat(file, "EBX=%08x SS=%04x ESP=%08x EBP=%08x\r\n", context.Ebx, context.SegSs, context.Esp, context.Ebp);
    WriteFormat(file, "ECX=%08x DS=%04x ESI=%08x FS=%04x\r\n", context.Ecx, context.SegDs, context.Esi, context.SegFs);
    WriteFormat(file, "EDX=%08x ES=%04x EDI=%08x GS=%04x\r\n", context.Edx, context.SegEs, context.Edi, context.SegGs);
    WriteText(file, "\r\nStack dump:\r\n");
    DWORD stackCursor = context.Esp & 0xFFFFFFE0;
    const DWORD stackTop = 0x80000000;
    WriteStackWords(file, &stackCursor, context.Esp & 0xFFFFFFE0, (context.Esp & 0xFFFFFFE0) + 160, stackTop);
    WriteText(file, "\r\nCall Stack:\r\n");

    STACKFRAME64 frame = {};
    frame.AddrPC.Offset = context.Eip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrStack.Offset = context.Esp;
    frame.AddrStack.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = context.Ebp;
    frame.AddrFrame.Mode = AddrModeFlat;

    while (StackWalk64(
               IMAGE_FILE_MACHINE_I386,
               GetCurrentProcess(),
               thread,
               &frame,
               &context,
               nullptr,
               SymFunctionTableAccess64,
               SymGetModuleBase64,
               nullptr) &&
           frame.AddrFrame.Offset != 0) {
        WriteSymbolFrame(file, frame, &stackCursor, stackTop);
    }
    WriteText(file, "\r\n");
    ResumeThread(thread);
}

bool SendAll(SOCKET socket, const char* data, int length)
{
    int sentTotal = 0;
    while (sentTotal < length) {
        const int sent = send(socket, data + sentTotal, length - sentTotal, 0);
        if (sent <= 0) return false;
        sentTotal += sent;
    }
    return true;
}

bool SendText(SOCKET socket, const char* text)
{
    return SendAll(socket, text, static_cast<int>(std::strlen(text)));
}

bool SendFileBody(SOCKET socket, const char* path)
{
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    char buffer[2048] = {};
    DWORD read = 0;
    bool ok = true;
    while (ReadFile(file, buffer, sizeof(buffer), &read, nullptr) && read != 0) {
        if (!SendAll(socket, buffer, static_cast<int>(read))) {
            ok = false;
            break;
        }
    }
    CloseHandle(file);
    return ok;
}

bool SendSmtpMail(const std::string& host, const std::string& from, const std::string& to, const std::string& bodyPath)
{
    if (host.empty()) return false;

    WSADATA wsaData = {};
    if (WSAStartup(0x202, &wsaData) != 0) return false;

    SOCKET socketHandle = socket(AF_INET, SOCK_STREAM, 0);
    if (socketHandle == INVALID_SOCKET) {
        WSACleanup();
        return false;
    }

    int timeout = 5000;
    bool ok = setsockopt(socketHandle, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout)) != SOCKET_ERROR &&
              setsockopt(socketHandle, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout)) != SOCKET_ERROR;

    sockaddr_in local = {};
    local.sin_family = AF_INET;
    if (ok) ok = bind(socketHandle, reinterpret_cast<sockaddr*>(&local), sizeof(local)) != SOCKET_ERROR;

    sockaddr_in remote = {};
    remote.sin_family = AF_INET;
    remote.sin_port = htons(25);
    remote.sin_addr.s_addr = inet_addr(host.c_str());
    if (remote.sin_addr.s_addr == INADDR_NONE) {
        hostent* hostEntry = gethostbyname(host.c_str());
        if (hostEntry != nullptr) {
            std::memcpy(&remote.sin_addr, hostEntry->h_addr_list[0], hostEntry->h_length);
        } else {
            ok = false;
        }
    }

    char buffer[2048] = {};
    if (ok) ok = connect(socketHandle, reinterpret_cast<sockaddr*>(&remote), sizeof(remote)) != SOCKET_ERROR;
    if (ok) recv(socketHandle, buffer, sizeof(buffer), 0);
    if (ok) ok = SendText(socketHandle, "HELO www.inixsoft.com\r\n");
    if (ok) recv(socketHandle, buffer, sizeof(buffer), 0);
    if (ok) {
        wsprintfA(buffer, "MAIL From: <%s>\r\n", from.c_str());
        ok = SendText(socketHandle, buffer);
    }
    if (ok) recv(socketHandle, buffer, sizeof(buffer), 0);
    for (const char* cursor = to.c_str(); ok;) {
        cursor += std::strspn(cursor, " ,");
        if (*cursor == '\0') break;
        const size_t count = std::strcspn(cursor, ",");
        wsprintfA(buffer, "RCPT To: <%.*s>\r\n", static_cast<int>(count), cursor);
        ok = SendText(socketHandle, buffer);
        if (ok) recv(socketHandle, buffer, sizeof(buffer), 0);
        cursor += count;
    }
    if (ok) ok = SendText(socketHandle, "DATA\r\n");
    if (ok) recv(socketHandle, buffer, sizeof(buffer), 0);
    sockaddr_in socketName = {};
    int nameLength = sizeof(socketName);
    getsockname(socketHandle, reinterpret_cast<sockaddr*>(&socketName), &nameLength);
    if (ok) {
        wsprintfA(buffer, "From: <%s>\r\n", from.c_str());
        ok = SendText(socketHandle, buffer);
    }
    if (ok) {
        const unsigned char* addr = reinterpret_cast<const unsigned char*>(&socketName.sin_addr.s_addr);
        wsprintfA(buffer, "Subject: Exception (%d.%d.%d.%d)\r\n\r\n\r\n", addr[0], addr[1], addr[2], addr[3]);
        ok = SendText(socketHandle, buffer);
    }
    if (ok) ok = SendFileBody(socketHandle, bodyPath.c_str());
    if (ok) ok = SendText(socketHandle, "\r\n.\r\n");
    if (ok) recv(socketHandle, buffer, sizeof(buffer), 0);
    if (ok) ok = SendText(socketHandle, "QUIT\r\n");
    if (ok) recv(socketHandle, buffer, sizeof(buffer), 0);

    closesocket(socketHandle);
    WSACleanup();
    return ok;
}

} // namespace

volatile long CIOException::enabled_ = 0;
bool CIOException::initialized_ = false;
std::string CIOException::mailServer_;
std::string CIOException::mailFrom_;
std::string CIOException::mailTo_;
std::string CIOException::exceptionDirectory_;
std::string CIOException::exceptionBodyPath_;
std::string CIOException::dumpPath_;
std::string CIOException::finalExceptionBodyPath_;
std::string CIOException::finalDumpPath_;
std::time_t CIOException::startTime_ = 0;
void* CIOException::criticalSection_ = nullptr;

void CIOException::BuildPath(std::string* path, const char* fileName)
{
    char modulePath[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    char* slash = modulePath;
    for (char* cursor = modulePath; *cursor != '\0'; ++cursor) {
        if (*cursor == '\\' || *cursor == '/' || *cursor == ':') {
            slash = cursor + 1;
        }
    }
    lstrcpyA(slash, fileName);
    *path = modulePath;
}

void CIOException::BuildDirectoryPath(std::string* path, const char* directoryName)
{
    char modulePath[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    char* slash = modulePath;
    for (char* cursor = modulePath; *cursor != '\0'; ++cursor) {
        if (*cursor == '\\' || *cursor == '/' || *cursor == ':') {
            slash = cursor + 1;
        }
    }
    lstrcpyA(slash, directoryName);
    *path = modulePath;
}

void CIOException::Initialize()
{
    if (initialized_) return;
    static CRITICAL_SECTION section;
    InitializeCriticalSection(&section);
    criticalSection_ = &section;
    BuildPath(&exceptionBodyPath_, "Exception.txt");
    BuildPath(&dumpPath_, "Exception.dmp");
    BuildDirectoryPath(&exceptionDirectory_, "Exception");
    PrepareExceptionOutputPaths();
    startTime_ = std::time(nullptr);
    initialized_ = true;
}

void CIOException::PrepareExceptionOutputPaths()
{
    if (exceptionDirectory_.empty()) {
        BuildDirectoryPath(&exceptionDirectory_, "Exception");
    }
    CreateDirectoryA(exceptionDirectory_.c_str(), nullptr);

    SYSTEMTIME systemTime = {};
    GetLocalTime(&systemTime);
    char name[64] = {};
    _snprintf_s(
        name,
        sizeof(name),
        _TRUNCATE,
        "%02d%02d%02d.%02d%02d%02d.dbg",
        systemTime.wYear % 100,
        systemTime.wMonth,
        systemTime.wDay,
        systemTime.wHour,
        systemTime.wMinute,
        systemTime.wSecond);

    finalExceptionBodyPath_ = exceptionDirectory_ + "\\" + name + ".txt";
    finalDumpPath_ = exceptionDirectory_ + "\\" + name + ".dmp";
}

void CIOException::Open(const char* mailServer, const char* mailFrom, const char* mailTo)
{
    Initialize();

    if (mailServer != nullptr && *mailServer != '\0') {
        mailServer_ = mailServer;
        mailFrom_ = mailFrom != nullptr ? mailFrom : "";
        mailTo_ = mailTo != nullptr ? mailTo : "";
    } else {
        mailServer_.clear();
        mailFrom_.clear();
        mailTo_.clear();
    }

    HANDLE body = CreateFileA(exceptionBodyPath_.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (body != INVALID_HANDLE_VALUE) {
        CloseHandle(body);
        SendMail();
    }
}

bool CIOException::Enable()
{
    return InterlockedExchange(&enabled_, 1) == 0;
}

long CIOException::Disable()
{
    return InterlockedExchange(&enabled_, 0);
}

long CIOException::IsEnable()
{
    return enabled_;
}

void CIOException::SendMail()
{
    Initialize();
    Lock();
    if (!mailServer_.empty()) {
        SendSmtpMail(mailServer_, mailFrom_, mailTo_, exceptionBodyPath_);
    }
    PrepareExceptionOutputPaths();
    MoveFileExA(exceptionBodyPath_.c_str(), finalExceptionBodyPath_.c_str(), MOVEFILE_REPLACE_EXISTING);
    MoveFileExA(dumpPath_.c_str(), finalDumpPath_.c_str(), MOVEFILE_REPLACE_EXISTING);
    DeleteFileA(exceptionBodyPath_.c_str());
    DeleteFileA(dumpPath_.c_str());
    Unlock();
}

void CIOException::ELog(const char* format, ...)
{
    if (!IsEnable() || format == nullptr) return;

    Lock();
    HANDLE file = CreateFileA(
        exceptionBodyPath_.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ,
        nullptr,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        SetFilePointer(file, 0, nullptr, FILE_END);

        SYSTEMTIME systemTime = {};
        GetLocalTime(&systemTime);
        char buffer[1024] = {};
        DWORD written = 0;
        int length = _snprintf_s(
            buffer,
            sizeof(buffer),
            _TRUNCATE,
            "[%x %04d/%02d/%02d %02d:%02d:%02d]: ",
            GetCurrentThreadId(),
            systemTime.wYear,
            systemTime.wMonth,
            systemTime.wDay,
            systemTime.wHour,
            systemTime.wMinute,
            systemTime.wSecond);
        if (length >= 0) {
            WriteFile(file, buffer, static_cast<DWORD>(length), &written, nullptr);

            va_list args;
            va_start(args, format);
            length = _vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, format, args);
            va_end(args);
            if (length >= 0) {
                for (int i = 0; i < length; i += 2) {
                    char* newline = static_cast<char*>(std::memchr(&buffer[i], '\n', static_cast<size_t>(length - i)));
                    if (newline == nullptr) break;
                    if (length < static_cast<int>(sizeof(buffer))) {
                        ++length;
                    }
                    i = static_cast<int>(newline - buffer);
                    std::memmove(newline + 1, newline, static_cast<size_t>(length - i - 1));
                    *newline = '\r';
                }
                WriteFile(file, buffer, static_cast<DWORD>(length), &written, nullptr);
            }
        }
        CloseHandle(file);
    }
    Unlock();
}

void CIOException::DumpStack(int threadCount, void** threadHandles, unsigned* threadIds)
{
    Initialize();

    HANDLE currentThread = GetCurrentThread();
    SetThreadPriority(currentThread, THREAD_PRIORITY_HIGHEST);
    Lock();

    HANDLE file = CreateFileA(
        exceptionBodyPath_.c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ,
        nullptr,
        OPEN_ALWAYS,
        0x80000080,
        nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        Unlock();
        SetThreadPriority(currentThread, THREAD_PRIORITY_NORMAL);
        return;
    }

    SetFilePointer(file, 0, nullptr, FILE_END);

    SYSTEMTIME systemTime = {};
    GetLocalTime(&systemTime);
    WriteFormat(
        file,
        "[%x %04d/%02d/%02d %02d:%02d:%02d]: Dump Stack =======================\r\n",
        GetCurrentThreadId(),
        systemTime.wYear,
        systemTime.wMonth,
        systemTime.wDay,
        systemTime.wHour,
        systemTime.wMinute,
        systemTime.wSecond);

    std::tm localStart = {};
    localtime_s(&localStart, &startTime_);
    WriteFormat(
        file,
        "start at %02d/%02d/%02d %02d:%02d:%02d\r\n",
        localStart.tm_year % 100,
        localStart.tm_mon + 1,
        localStart.tm_mday,
        localStart.tm_hour,
        localStart.tm_min,
        localStart.tm_sec);

    if (SymInitialize(GetCurrentProcess(), nullptr, TRUE)) {
        DWORD options = SymGetOptions();
        if ((options & 0x16) != 0x14) {
            SymSetOptions((options & 0xFFFFFFE9) | 0x14);
        }

        for (int i = 0; i < threadCount; ++i) {
            const unsigned threadId = threadIds != nullptr ? threadIds[i] : 0;
            WriteFormat(file, "Call Stack Information %d (%x):\r\n", i, threadId);
            if (threadHandles == nullptr || threadHandles[i] == nullptr) {
                WriteText(file, "\r\n");
            } else {
                WriteThreadStackWalk(file, reinterpret_cast<HANDLE>(threadHandles[i]));
            }
        }

        WriteModuleList(file);
        SymCleanup(GetCurrentProcess());
    }

    CloseHandle(file);
    CreateMiniDump();
    Unlock();
    SetThreadPriority(currentThread, THREAD_PRIORITY_NORMAL);
}

void CIOException::Lock()
{
    Initialize();
    EnterCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(criticalSection_));
}

void CIOException::Unlock()
{
    if (criticalSection_ != nullptr) {
        LeaveCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(criticalSection_));
    }
}

} } // namespace dbsvrt::system
