#include "authsvrt/system/IOException.h"

#include <windows.h>
#include <dbghelp.h>

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <mutex>

namespace authsvrt { namespace system {
namespace {

constexpr char kReportName[] = "Auth_Exec.txt";
constexpr char kDumpName[] = "Exception.dmp";
constexpr int kLogCapacity = 1024;
const std::time_t g_startTime = std::time(nullptr);
std::atomic<bool> g_enabled{true};
std::atomic<bool> g_raise{true};
std::recursive_mutex g_logLock;
const char* g_mailHost = nullptr;
const char* g_mailFrom = nullptr;
const char* g_mailTo = nullptr;
bool g_reportedUnhandled = false;
constexpr DWORD kReservedException = 0xE0000001;

LONG WINAPI RecordExceptionInfo(EXCEPTION_POINTERS* exception);

// The native CIOException initializer registers this filter before WinMain.
LPTOP_LEVEL_EXCEPTION_FILTER g_previousFilter = SetUnhandledExceptionFilter(RecordExceptionInfo);

bool GetArtifactPath(char (&path)[MAX_PATH], const char* name)
{
    const DWORD length = GetModuleFileNameA(nullptr, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return false;
    char* separator = std::strrchr(path, '\\');
    const std::size_t nameSize = std::strlen(name) + 1;
    if (separator == nullptr || separator + 1 - path + nameSize > MAX_PATH) return false;
    std::memcpy(separator + 1, name, nameSize);
    return true;
}

void WriteReport(HANDLE file, const char* format, ...)
{
    char text[2004];
    va_list args;
    va_start(args, format);
    const int length = _vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    DWORD written;
    if (length >= 0) WriteFile(file, text, length, &written, nullptr);
}

void WriteModule(HANDLE file)
{
    WriteReport(file, "Module list:\r\n");
    const HMODULE module = GetModuleHandleA(nullptr);
    char path[MAX_PATH];
    const DWORD length = GetModuleFileNameA(module, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return;
    const auto* base = reinterpret_cast<const BYTE*>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* pe = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE || pe->Signature != IMAGE_NT_SIGNATURE) return;
    const std::time_t timestamp = static_cast<std::time_t>(pe->FileHeader.TimeDateStamp) + 32400;
    std::tm date{};
    if (gmtime_s(&date, &timestamp) != 0) return;
    WriteReport(file, "%s, loaded at 0x%08x - %02d/%02d/%02d %02d:%02d:%02d (KR)\r\n",
                path, reinterpret_cast<unsigned>(module), date.tm_year % 100, date.tm_mon + 1, date.tm_mday,
                date.tm_hour, date.tm_min, date.tm_sec);
}

void WriteStackWords(HANDLE file, DWORD& cursor, DWORD begin, DWORD end, DWORD& stackTop)
{
    if (cursor < begin) cursor = begin & ~31u;
    const DWORD limit = end <= stackTop ? (end + 31) & ~31u : stackTop;
    for (; cursor < limit; cursor += 32) {
        unsigned words[8];
        if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(cursor),
                               words, sizeof(words), nullptr)) {
            WriteReport(file, "Exception encountered during stack dump\r\n");
            // PrintStack at 0x40CCDF caps later frame reads at the first fault.
            stackTop = cursor;
            return;
        }
        WriteReport(file, "%08lx: %08x %08x %08x %08x %08x %08x %08x %08x\r\n", cursor,
                    words[0], words[1], words[2], words[3], words[4], words[5], words[6], words[7]);
    }
}

void WriteRegisters(HANDLE file, const CONTEXT& context)
{
    WriteReport(file, "Registers:\r\n");
    WriteReport(file, "EAX=%08lx CS=%04lx EIP=%08lx EFLGS=%08lx\r\n",
                context.Eax, context.SegCs, context.Eip, context.EFlags);
    WriteReport(file, "EBX=%08lx SS=%04lx ESP=%08lx EBP=%08lx\r\n",
                context.Ebx, context.SegSs, context.Esp, context.Ebp);
    WriteReport(file, "ECX=%08lx DS=%04lx ESI=%08lx FS=%04lx\r\n",
                context.Ecx, context.SegDs, context.Esi, context.SegFs);
    WriteReport(file, "EDX=%08lx ES=%04lx EDI=%08lx GS=%04lx\r\n",
                context.Edx, context.SegEs, context.Edi, context.SegGs);
}

void WriteModulePathAt(DWORD address, char (&path)[MAX_PATH])
{
    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info))) {
        const DWORD length = GetModuleFileNameA(static_cast<HMODULE>(info.AllocationBase), path, MAX_PATH);
        if (length >= MAX_PATH) path[0] = '\0';
    }
}

void WriteFrameSymbol(HANDLE file, HANDLE process, DWORD address)
{
    // Both native walks pass the legacy buffer size to SymFromAddr.
    constexpr ULONG kNativeSymbolSize = 600;
    constexpr ULONG kMaxNameLength = 512;
    alignas(SYMBOL_INFO) char symbolBuffer[kNativeSymbolSize + kMaxNameLength - 1]{};
    auto* symbol = reinterpret_cast<SYMBOL_INFO*>(symbolBuffer);
    symbol->SizeOfStruct = kNativeSymbolSize;
    symbol->MaxNameLen = kMaxNameLength;
    DWORD64 displacement = 0;
    char undecorated[kMaxNameLength]{};
    IMAGEHLP_LINE64 line{};
    line.SizeOfStruct = sizeof(line);
    DWORD lineDisplacement = 0;
    const bool symbolFound = SymFromAddr(process, address, &displacement, symbol) != FALSE;
    if (symbolFound) {
        WriteReport(file, "%s +%lx\r\n", symbol->Name, static_cast<DWORD>(displacement));
        UnDecorateSymbolName(symbol->Name, undecorated, sizeof(undecorated), 0);
    }
    if (symbolFound && SymGetLineFromAddr64(process, address, &lineDisplacement, &line)) {
        WriteReport(file, "%s %lu %s\r\n", line.FileName, line.LineNumber, undecorated);
    } else {
        char path[MAX_PATH]{};
        WriteModulePathAt(address, path);
        WriteReport(file, "%s %s\r\n", path, undecorated);
    }
}

void WalkStack(HANDLE file, HANDLE thread, CONTEXT context, DWORD cursor, DWORD stackTop, DWORD beforeFrame)
{
    STACKFRAME frame{};
    frame.AddrPC = {context.Eip, 0, AddrModeFlat};
    frame.AddrStack = {context.Esp, 0, AddrModeFlat};
    frame.AddrFrame = {context.Ebp, 0, AddrModeFlat};
    const HANDLE process = GetCurrentProcess();
    while (StackWalk(IMAGE_FILE_MACHINE_I386, process, thread, &frame, &context, nullptr,
                     SymFunctionTableAccess, SymGetModuleBase, nullptr) && frame.AddrFrame.Offset) {
        WriteStackWords(file, cursor, frame.AddrFrame.Offset - beforeFrame, frame.AddrFrame.Offset + 12, stackTop);
        WriteReport(file, "\r\n%08lx  %08lx ", frame.AddrFrame.Offset, frame.AddrPC.Offset);
        WriteFrameSymbol(file, process, frame.AddrPC.Offset);
        WriteReport(file, "Params:   %08lx %08lx %08lx %08lx\r\n",
                    frame.Params[0], frame.Params[1], frame.Params[2], frame.Params[3]);
    }
    WriteReport(file, "\r\n");
}

void WriteWorkerStack(HANDLE file, HANDLE thread)
{
    // IDA 0x40D878 and 0x40D8A9 continue into the report regardless of either result.
    SuspendThread(thread);
    CONTEXT context{};
    context.ContextFlags = CONTEXT_FULL;
    GetThreadContext(thread, &context);
    WriteReport(file, "\r\n");
    WriteRegisters(file, context);
    WriteReport(file, "\r\nStack dump:\r\n");
    DWORD cursor = context.Esp & ~31u;
    DWORD stackTop = 0x80000000;
    WriteStackWords(file, cursor, cursor, cursor + 160, stackTop);
    WriteReport(file, "\r\nCall Stack:\r\n");
    WalkStack(file, thread, context, cursor, stackTop, 16);
    ResumeThread(thread);
}

void WriteStartTime(HANDLE file)
{
    std::tm start{};
    if (localtime_s(&start, &g_startTime) == 0) {
        WriteReport(file, "start at %02d/%02d/%02d %02d:%02d:%02d\r\n",
                    start.tm_year % 100, start.tm_mon + 1, start.tm_mday, start.tm_hour, start.tm_min, start.tm_sec);
    }
}

void WriteCodeBytes(HANDLE file, DWORD address)
{
    for (DWORD i = 0; i < 16; ++i) {
        BYTE byte;
        if (ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address + i),
                              &byte, sizeof(byte), nullptr)) {
            WriteReport(file, "%02x ", static_cast<unsigned>(byte));
        } else {
            WriteReport(file, "?? ");
        }
    }
}

bool IsWritableFrameWord(DWORD address)
{
    MEMORY_BASIC_INFORMATION info{};
    constexpr DWORD writable = PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    return VirtualQuery(reinterpret_cast<const void*>(address), &info, sizeof(info)) &&
        info.State == MEM_COMMIT && (info.Protect & writable) && !(info.Protect & PAGE_GUARD);
}

void WriteIntelFrames(HANDLE file, const CONTEXT& context, DWORD cursor, DWORD stackTop)
{
    WriteReport(file, "Intel Call Stack Information:\r\n");
    DWORD frame = context.Ebp;
    DWORD address = context.Eip;
    // IntelStackWalk at 0x40D04A prints the saved frame before validating the next link.
    for (;;) {
        WriteStackWords(file, cursor, frame - 32, frame + 12, stackTop);
        char module[MAX_PATH]{};
        WriteModulePathAt(address, module);
        WriteReport(file, "\r\n%08lx  %08lx  %s\r\nBytes at CS:EIP: ", frame, address, module);
        WriteCodeBytes(file, address);
        WriteReport(file, "\r\n");
        DWORD link[2];
        if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(frame),
                               link, sizeof(link), nullptr)) break;
        const DWORD next = link[0];
        if (next <= frame || (next & 3) || next > MAXDWORD - sizeof(DWORD) ||
            !IsWritableFrameWord(next) || !IsWritableFrameWord(next + sizeof(DWORD))) break;
        frame = next;
        address = link[1];
    }
}

void SetStackSymbolOptions()
{
    const DWORD options = SymGetOptions();
    if ((options & 0x16) != 0x14) SymSetOptions((options & ~0x16) | 0x14);
}

void CreateMiniDump(EXCEPTION_POINTERS* exception)
{
    char path[MAX_PATH];
    if (!GetArtifactPath(path, kDumpName)) return;
    const HANDLE file = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    const HANDLE thread = GetCurrentThread();
    SetThreadPriority(thread, THREAD_PRIORITY_HIGHEST);
    MINIDUMP_EXCEPTION_INFORMATION info{GetCurrentThreadId(), exception, TRUE};
    MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal,
                      exception ? &info : nullptr, nullptr, nullptr);
    SetThreadPriority(thread, THREAD_PRIORITY_NORMAL);
    CloseHandle(file);
}

const char* ExceptionDescription(DWORD code)
{
    static const struct {
        DWORD code;
        const char* name;
    } entries[] = {
        {0x40010005, "500"},
        {0x40010008, "600"},
        {EXCEPTION_DATATYPE_MISALIGNMENT, "a Datatype Misalignment"},
        {EXCEPTION_BREAKPOINT, "a Breakpoint"},
        {EXCEPTION_ACCESS_VIOLATION, "an Access Violation"},
        {EXCEPTION_IN_PAGE_ERROR, "an In Page Error"},
        {0xC0000017, "a No Memory"},
        {EXCEPTION_ILLEGAL_INSTRUCTION, "an Illegal Instruction"},
        {EXCEPTION_NONCONTINUABLE_EXCEPTION, "a Noncontinuable Exception"},
        {EXCEPTION_INVALID_DISPOSITION, "an Invalid Disposition"},
        {EXCEPTION_ARRAY_BOUNDS_EXCEEDED, "a Array Bounds Exceeded"},
        {EXCEPTION_FLT_DENORMAL_OPERAND, "a Float Denormal Operand"},
        {EXCEPTION_FLT_DIVIDE_BY_ZERO, "a Float Divide by Zero"},
        {EXCEPTION_FLT_INEXACT_RESULT, "a Float Inexact Result"},
        {EXCEPTION_FLT_INVALID_OPERATION, "a Float Invalid Operation"},
        {EXCEPTION_FLT_OVERFLOW, "a Float Overflow"},
        {EXCEPTION_FLT_STACK_CHECK, "a Float Stack Check"},
        {EXCEPTION_FLT_UNDERFLOW, "a Float Underflow"},
        {EXCEPTION_INT_DIVIDE_BY_ZERO, "an Integer Divide by Zero"},
        {EXCEPTION_INT_OVERFLOW, "an Integer Overflow"},
        {EXCEPTION_PRIV_INSTRUCTION, "a Privileged Instruction"},
        {EXCEPTION_STACK_OVERFLOW, "a Stack Overflow"},
        {0xC0000142, "a DLL Initialization Failed"},
        {0xE06D7363, "a Microsoft C++ Exception"},
    };
    for (const auto& entry : entries) {
        if (entry.code == code) return entry.name;
    }
    return "Unknown exception type";
}

// The x86 context capture uses its caller's frame.
#pragma optimize("y", off)
__declspec(noinline) void GenerateExceptionReport(EXCEPTION_POINTERS* exception)
{
    char path[MAX_PATH];
    const HANDLE report = GetArtifactPath(path, kReportName)
        ? CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_ALWAYS,
                      FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr)
        : INVALID_HANDLE_VALUE;
    if (report == INVALID_HANDLE_VALUE) {
        OutputDebugStringA("Error creating exception report");
        return;
    }

    SetFilePointer(report, 0, nullptr, FILE_END);
    SYSTEMTIME local{};
    GetLocalTime(&local);
    WriteReport(report, "[%lx %04d/%02d/%02d %02d:%02d:%02d]: ======================= %s\r\n",
                GetCurrentThreadId(), local.wYear, local.wMonth, local.wDay,
                local.wHour, local.wMinute, local.wSecond, g_raise ? "first excpetion" : "");
    CONTEXT captured{};
    EXCEPTION_RECORD synthesized{};
    EXCEPTION_POINTERS snapshot{&synthesized, &captured};
    if (exception == nullptr) {
        RtlCaptureContext(&captured);
        synthesized.ExceptionAddress = reinterpret_cast<void*>(captured.Eip);
        exception = &snapshot;
    }
    const CONTEXT& context = *exception->ContextRecord;
    const EXCEPTION_RECORD& record = *exception->ExceptionRecord;

    WriteStartTime(report);
    char modulePath[MAX_PATH]{};
    if (!GetModuleFileNameA(nullptr, modulePath, MAX_PATH)) std::strcpy(modulePath, "Unknown");
    modulePath[MAX_PATH - 1] = '\0';
    char user[200];
    DWORD userLength = sizeof(user);
    if (!GetUserNameA(user, &userLength)) std::strcpy(user, "Unknown");
    WriteReport(report, "%s, run by %s.\r\n", modulePath, user);
    SYSTEM_INFO system{};
    GetSystemInfo(&system);
    WriteReport(report, "%lu processor(s), type %lu.\r\n", system.dwNumberOfProcessors, system.dwProcessorType);
    MEMORYSTATUS memory{};
    memory.dwLength = sizeof(memory);
    GlobalMemoryStatus(&memory);
    WriteReport(report, "%lu MBytes physical memory.\r\n", (memory.dwTotalPhys + 0xFFFFF) >> 20);

    char faultModule[MAX_PATH]{};
    WriteModulePathAt(context.Eip, faultModule);
    const char* basename = std::strrchr(faultModule, '\\');
    WriteReport(report, "%s in module %s at %04lx:%08lx.\r\n", ExceptionDescription(record.ExceptionCode),
                basename ? basename + 1 : (*faultModule ? faultModule : "Unknown"), context.SegCs, context.Eip);
    if (record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record.NumberParameters >= 2) {
        WriteReport(report, "%s location %08lx caused an access violation.\r\n",
                    record.ExceptionInformation[0] ? "Write to" : "Read from",
                    static_cast<DWORD>(record.ExceptionInformation[1]));
    }
    WriteReport(report, "\r\n");
    WriteRegisters(report, context);
    WriteReport(report, "\r\nBytes at CS:EIP:\r\n");
    WriteCodeBytes(report, context.Eip);
    WriteReport(report, "\r\n\r\nStack dump:\r\n");
    DWORD cursor = context.Esp & ~31u;
    const auto* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    DWORD stackTop = reinterpret_cast<DWORD>(tib->StackBase) & ~31u;
    WriteStackWords(report, cursor, cursor, cursor + 160, stackTop);
    WriteReport(report, "\r\n");

    const HANDLE process = GetCurrentProcess();
    if (SymInitialize(process, nullptr, TRUE)) {
        SetStackSymbolOptions();
        WriteReport(report, "Call Stack Information:\r\n");
        WalkStack(report, GetCurrentThread(), context, cursor, stackTop, 32);
        SymCleanup(process);
    } else {
        WriteIntelFrames(report, context, cursor, stackTop);
    }
    WriteModule(report);
    CloseHandle(report);
    CreateMiniDump(exception);
}
#pragma optimize("", on)

void SendAndArchiveDumpArtifacts()
{
    std::lock_guard<std::recursive_mutex> guard(g_logLock);
    char reportPath[MAX_PATH];
    char dumpPath[MAX_PATH];
    if (!GetArtifactPath(reportPath, kReportName) || !GetArtifactPath(dumpPath, kDumpName)) return;

    if (g_mailHost) CIOException::SendMail(g_mailHost, g_mailFrom, g_mailTo, reportPath);
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    if (localtime_s(&local, &now) != 0) return;
    char prefix[32];
    std::snprintf(prefix, sizeof(prefix), "Exception\\%02d%02d%02d.%02d%02d%02d.dbg",
                  local.tm_year % 100, local.tm_mon + 1, local.tm_mday, local.tm_hour, local.tm_min, local.tm_sec);
    char name[40];
    char archive[MAX_PATH];
    std::snprintf(name, sizeof(name), "%s.txt", prefix);
    if (GetArtifactPath(archive, name)) MoveFileExA(reportPath, archive, MOVEFILE_REPLACE_EXISTING);
    std::snprintf(name, sizeof(name), "%s.dmp", prefix);
    if (GetArtifactPath(archive, name)) MoveFileExA(dumpPath, archive, MOVEFILE_REPLACE_EXISTING);
    DeleteFileA(reportPath);
    DeleteFileA(dumpPath);
}

bool ShouldReport(const EXCEPTION_POINTERS* exception)
{
    return CIOException::IsEnable() && exception->ExceptionRecord->ExceptionCode != kReservedException;
}

LONG WINAPI RecordExceptionInfo(EXCEPTION_POINTERS* exception)
{
    if (!ShouldReport(exception)) return EXCEPTION_CONTINUE_SEARCH;
    {
        std::lock_guard<std::recursive_mutex> guard(g_logLock);
        if (g_reportedUnhandled) return EXCEPTION_CONTINUE_SEARCH;
        g_reportedUnhandled = true;
        GenerateExceptionReport(exception);
        SendAndArchiveDumpArtifacts();
    }
    return g_previousFilter ? g_previousFilter(exception) : EXCEPTION_CONTINUE_SEARCH;
}

} // namespace

void CIOException::Open(const char* host, const char* from, const char* to)
{
    std::lock_guard<std::recursive_mutex> guard(g_logLock);
    g_mailHost = host && *host ? host : nullptr;
    g_mailFrom = g_mailHost ? from : nullptr;
    g_mailTo = g_mailHost ? to : nullptr;
    char reportPath[MAX_PATH];
    if (!GetArtifactPath(reportPath, kReportName)) return;
    const HANDLE report = CreateFileA(reportPath, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (report == INVALID_HANDLE_VALUE) return;
    CloseHandle(report);
    SendAndArchiveDumpArtifacts();
}

bool CIOException::Enable()
{
    return !g_enabled.exchange(true);
}

bool CIOException::Disable()
{
    return g_enabled.exchange(false);
}

bool CIOException::IsEnable()
{
    return g_enabled.load();
}

#ifdef AUTHSVRT_ODBC_FIXTURE
void CIOException::InstallUnhandledFilter()
{
    const auto previous = SetUnhandledExceptionFilter(RecordExceptionInfo);
    if (previous != RecordExceptionInfo) g_previousFilter = previous;
}
#endif

void RecordCallSites(DWORD (&sites)[2], const void* returnSlot)
{
    const auto* slot = static_cast<const DWORD*>(returnSlot);
    sites[0] = *slot;
    sites[1] = 0;
    const DWORD parent = slot[-1];
    const auto* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    const DWORD top = reinterpret_cast<DWORD>(tib->StackBase);
    if ((parent & 3) == 0 && parent > reinterpret_cast<DWORD>(slot) &&
        parent <= top - 2 * sizeof(DWORD)) {
        sites[1] = reinterpret_cast<const DWORD*>(parent)[1];
    }
}

LONG CIOException::Filter(EXCEPTION_POINTERS* exception)
{
    if (ShouldReport(exception)) {
        std::lock_guard<std::recursive_mutex> guard(g_logLock);
        GenerateExceptionReport(exception);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

void ELOG(const char* format, ...)
{
    if (!CIOException::IsEnable()) return;
    std::lock_guard<std::recursive_mutex> guard(g_logLock);
    char path[MAX_PATH];
    if (!GetArtifactPath(path, kReportName)) return;

    SYSTEMTIME local{};
    GetLocalTime(&local);
    const HANDLE file = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ,
                                    nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    SetFilePointer(file, 0, nullptr, FILE_END);

    char buffer[kLogCapacity];
    const int header = _snprintf(buffer, sizeof(buffer), "[%lx %04d/%02d/%02d %02d:%02d:%02d]: ",
                                 GetCurrentThreadId(), local.wYear, local.wMonth, local.wDay,
                                 local.wHour, local.wMinute, local.wSecond);
    if (header >= 0) {
        DWORD written;
        WriteFile(file, buffer, header, &written, nullptr);

        va_list args;
        va_start(args, format);
        int length = _vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        for (int start = 0; start < length; start += 2) {
            auto* newline = static_cast<char*>(std::memchr(buffer + start, '\n', length - start));
            if (newline == nullptr) break;
            if (length < kLogCapacity) ++length;
            start = static_cast<int>(newline - buffer);
            std::memmove(newline + 1, newline, length - start - 1);
            *newline = '\r';
        }
        if (length >= 0) WriteFile(file, buffer, length, &written, nullptr);
    }
    CloseHandle(file);
}

void EBREAK()
{
    if (!CIOException::IsEnable() || !g_raise.exchange(false) || !CIOException::IsEnable()) return;
    ELOG("EASSERT\n");
    std::lock_guard<std::recursive_mutex> guard(g_logLock);
    GenerateExceptionReport(nullptr);
    SendAndArchiveDumpArtifacts();
}

void TestException()
{
    ELOG("Exception Test\n");
    __try {
        __asm {
            xor eax, eax
            mov byte ptr [eax], 0
        }
    } __except (CIOException::Filter(GetExceptionInformation())) {
        ELOG("%s:%d(%s) exception\n", ".\\AuthSvr.cpp", 149, "Thu Jun 24 11:36:54 2004");
        SendAndArchiveDumpArtifacts();
    }
}

void CIOException::SendMail()
{
    SendAndArchiveDumpArtifacts();
}

void CIOException::DumpStack(const WorkerSlot* workers, std::size_t count)
{
    const HANDLE current = GetCurrentThread();
    SetThreadPriority(current, THREAD_PRIORITY_HIGHEST);
    {
        std::lock_guard<std::recursive_mutex> guard(g_logLock);
        char path[MAX_PATH];
        const HANDLE report = GetArtifactPath(path, kReportName)
            ? CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_ALWAYS,
                          FILE_ATTRIBUTE_NORMAL | FILE_FLAG_WRITE_THROUGH, nullptr)
            : INVALID_HANDLE_VALUE;
        // IDA 0x40D6C0 releases the lock and returns with the raised priority.
        if (report == INVALID_HANDLE_VALUE) return;
        SetFilePointer(report, 0, nullptr, FILE_END);
        SYSTEMTIME local{};
        GetLocalTime(&local);
        WriteReport(report, "[%lx %04d/%02d/%02d %02d:%02d:%02d]: Dump Stack =======================\r\n",
                    GetCurrentThreadId(), local.wYear, local.wMonth, local.wDay,
                    local.wHour, local.wMinute, local.wSecond);
        WriteStartTime(report);
        const HANDLE process = GetCurrentProcess();
        if (SymInitialize(process, nullptr, TRUE)) {
            SetStackSymbolOptions();
            for (std::size_t i = 0; i < count; ++i) {
                WriteReport(report, "Call Stack Information %u (%lx):\r\n",
                            static_cast<unsigned>(i), static_cast<unsigned long>(workers[i].id));
                WriteWorkerStack(report, workers[i].handle);
            }
            WriteModule(report);
            SymCleanup(process);
        }
        CloseHandle(report);
    }
    CreateMiniDump(nullptr);
    SetThreadPriority(current, THREAD_PRIORITY_NORMAL);
}

} } // namespace authsvrt::system
