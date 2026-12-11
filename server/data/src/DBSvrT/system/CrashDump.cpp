#include "dbsvrt/system/CrashDump.h"

#include "dbsvrt/compat/Types.h"
#include "dbsvrt/system/IOException.h"

#include <dbghelp.h>
#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <direct.h>
#include <cstdlib>

namespace {

LPTOP_LEVEL_EXCEPTION_FILTER g_previousFilter = nullptr;
LONG g_beenHere = 0;
LONG g_target = 1;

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

const char* GetFilePart(const char* path)
{
    if (path == nullptr) return "";
    const char* part = path;
    for (const char* cursor = path; *cursor != '\0'; ++cursor) {
        if (*cursor == '\\' || *cursor == '/' || *cursor == ':') {
            part = cursor + 1;
        }
    }
    return part;
}

const char* GetExceptionDescription(DWORD code)
{
    struct Entry {
        DWORD code;
        const char* text;
    };
    static const Entry entries[] = {
        {0x40010005, "a Control-C"},
        {0x40010008, "a Control-Break"},
        {0x80000002, "a Datatype Misalignment"},
        {0x80000003, "a Breakpoint"},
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
    for (const Entry& entry : entries) {
        if (entry.code == code) return entry.text;
    }
    return "Unknown exception type";
}

bool ReadByteSafe(const BYTE* address, BYTE* value)
{
    __try {
        *value = *address;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        *value = 0;
        return false;
    }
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

void WriteStackWords(HANDLE file, DWORD start, DWORD end)
{
    for (DWORD address = start; address < end; address += 32) {
        WriteFormat(file, "%08x:", address);
        for (int i = 0; i < 8; ++i) {
            DWORD value = 0;
            ReadDwordSafe(reinterpret_cast<const DWORD*>(address + static_cast<DWORD>(i * 4)), &value);
            WriteFormat(file, " %08x", value);
        }
        WriteText(file, "\r\n");
    }
}

bool IsMainModuleAddress(DWORD64 address)
{
    MEMORY_BASIC_INFORMATION memory = {};
    return VirtualQuery(reinterpret_cast<LPCVOID>(address), &memory, 0x1C) &&
           memory.AllocationBase == GetModuleHandleA(nullptr);
}

void WriteSystemInformation(HANDLE file)
{
    char modulePath[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, modulePath, MAX_PATH);
    char userName[128] = {};
    DWORD userNameSize = sizeof(userName);
    GetUserNameA(userName, &userNameSize);

    SYSTEM_INFO systemInfo = {};
    GetSystemInfo(&systemInfo);

    MEMORYSTATUSEX memory = {};
    memory.dwLength = sizeof(memory);
    GlobalMemoryStatusEx(&memory);

    WriteFormat(file, "%s, run by %s.\r\n", modulePath, userName[0] != '\0' ? userName : "Unknown");
    WriteFormat(file, "%u processor(s), type %u.\r\n", systemInfo.dwNumberOfProcessors, systemInfo.dwProcessorType);
    WriteFormat(file, "%u MBytes physical memory.\r\n", static_cast<unsigned>(memory.ullTotalPhys / (1024 * 1024)));
}

void WriteModuleList(HANDLE file)
{
    WriteText(file, "Module list:\r\n");
    HMODULE module = GetModuleHandleA(nullptr);
    _getdrive();
    char modulePath[MAX_PATH] = {};
    if (!GetModuleFileNameA(module, modulePath, sizeof(modulePath))) return;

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
        modulePath,
        reinterpret_cast<DWORD>(module),
        kr.tm_year % 100,
        kr.tm_mon + 1,
        kr.tm_mday,
        kr.tm_hour,
        kr.tm_min,
        kr.tm_sec);
}

void WriteCallStack(HANDLE file, CONTEXT* context)
{
    WriteText(file, "Call Stack Information:\r\n");
    if (context == nullptr) {
        WriteText(file, "\r\n");
        return;
    }

    HANDLE process = GetCurrentProcess();
    HANDLE thread = GetCurrentThread();
    CONTEXT walkContext = *context;

    STACKFRAME64 frame = {};
    frame.AddrPC.Offset = walkContext.Eip;
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrStack.Offset = walkContext.Esp;
    frame.AddrStack.Mode = AddrModeFlat;
    frame.AddrFrame.Offset = walkContext.Ebp;
    frame.AddrFrame.Mode = AddrModeFlat;

    for (int frameIndex = 0; frameIndex < 32; ++frameIndex) {
        if (!StackWalk64(
                IMAGE_FILE_MACHINE_I386,
                process,
                thread,
                &frame,
                &walkContext,
                nullptr,
                SymFunctionTableAccess64,
                SymGetModuleBase64,
                nullptr) ||
            frame.AddrFrame.Offset == 0) {
            break;
        }

        WriteStackWords(file, static_cast<DWORD>(frame.AddrFrame.Offset - 32), static_cast<DWORD>(frame.AddrFrame.Offset + 12));
        WriteFormat(file, "\r\n%08x  %08x ", static_cast<DWORD>(frame.AddrFrame.Offset), static_cast<DWORD>(frame.AddrPC.Offset));

        char symbolBuffer[sizeof(SYMBOL_INFO) + 512] = {};
        SYMBOL_INFO* symbol = reinterpret_cast<SYMBOL_INFO*>(symbolBuffer);
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = 512;
        DWORD64 displacement = 0;
        char undecorated[512] = {};
        if (!IsMainModuleAddress(frame.AddrPC.Offset) &&
            SymFromAddr(process, frame.AddrPC.Offset, &displacement, symbol)) {
            WriteFormat(file, "%s +%x\r\n", symbol->Name, static_cast<unsigned>(displacement));
            UnDecorateSymbolName(symbol->Name, undecorated, sizeof(undecorated), 0);
            IMAGEHLP_LINE64 line = {};
            line.SizeOfStruct = sizeof(line);
            DWORD lineDisplacement = 0;
            if (SymGetLineFromAddr64(process, frame.AddrPC.Offset, &lineDisplacement, &line)) {
                WriteFormat(file, "%s %u %s\r\n", line.FileName, line.LineNumber, undecorated);
            }
        } else {
            MEMORY_BASIC_INFORMATION memory = {};
            char filename[MAX_PATH] = {};
            if (VirtualQuery(reinterpret_cast<LPCVOID>(frame.AddrPC.Offset), &memory, sizeof(memory))) {
                GetModuleFileNameA(reinterpret_cast<HMODULE>(memory.AllocationBase), filename, sizeof(filename));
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
    WriteText(file, "\r\n");
}

void WriteExceptionReport(EXCEPTION_POINTERS* exceptionInfo)
{
    HANDLE file = CreateFileA(
        dbsvrt::system::CIOException::ExceptionBodyPath().c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ,
        nullptr,
        OPEN_ALWAYS,
        0x80000080,
        nullptr);
    if (file == INVALID_HANDLE_VALUE) return;
    SetFilePointer(file, 0, nullptr, FILE_END);

    SYSTEMTIME systemTime = {};
    GetLocalTime(&systemTime);
    const char* targetText = g_target != 0 ? "first excpetion" : "";
    WriteFormat(
        file,
        "[%x %04d/%02d/%02d %02d:%02d:%02d]: ======================= %s\r\n",
        GetCurrentThreadId(),
        systemTime.wYear,
        systemTime.wMonth,
        systemTime.wDay,
        systemTime.wHour,
        systemTime.wMinute,
        systemTime.wSecond,
        targetText);

    CONTEXT context = {};
    EXCEPTION_RECORD* exceptionRecord = nullptr;
    if (exceptionInfo != nullptr && exceptionInfo->ContextRecord != nullptr) {
        context = *exceptionInfo->ContextRecord;
    }
    if (exceptionInfo != nullptr) {
        exceptionRecord = exceptionInfo->ExceptionRecord;
    }

    std::tm localStart = {};
    const std::time_t startTime = dbsvrt::system::CIOException::StartTime();
    localtime_s(&localStart, &startTime);
    WriteFormat(
        file,
        "start at %02d/%02d/%02d %02d:%02d:%02d\r\n",
        localStart.tm_year % 100,
        localStart.tm_mon + 1,
        localStart.tm_mday,
        localStart.tm_hour,
        localStart.tm_min,
        localStart.tm_sec);
    WriteSystemInformation(file);

    char modulePath[MAX_PATH] = {};
    const char* moduleName = "Unknown";
    MEMORY_BASIC_INFORMATION memory = {};
    if (VirtualQuery(reinterpret_cast<LPCVOID>(context.Eip), &memory, sizeof(memory)) &&
        GetModuleFileNameA(reinterpret_cast<HMODULE>(memory.AllocationBase), modulePath, sizeof(modulePath))) {
        moduleName = GetFilePart(modulePath);
    }

    if (exceptionRecord != nullptr) {
        WriteFormat(
            file,
            "%s in module %s at %04x:%08x.\r\n",
            GetExceptionDescription(exceptionRecord->ExceptionCode),
            moduleName,
            context.SegCs,
            context.Eip);
        if (exceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && exceptionRecord->NumberParameters >= 2) {
            WriteFormat(
                file,
                "%s location %08x caused an access violation.\r\n",
                exceptionRecord->ExceptionInformation[0] != 0 ? "Write to" : "Read from",
                static_cast<DWORD>(exceptionRecord->ExceptionInformation[1]));
        }
    } else {
        WriteFormat(
            file,
            "Unknown exception type in module %s at %04x:%08x.\r\n",
            moduleName,
            context.SegCs,
            context.Eip);
    }

    WriteText(file, "\r\nRegisters:\r\n");
    WriteFormat(file, "EAX=%08x CS=%04x EIP=%08x EFLGS=%08x\r\n", context.Eax, context.SegCs, context.Eip, context.EFlags);
    WriteFormat(file, "EBX=%08x SS=%04x ESP=%08x EBP=%08x\r\n", context.Ebx, context.SegSs, context.Esp, context.Ebp);
    WriteFormat(file, "ECX=%08x DS=%04x ESI=%08x FS=%04x\r\n", context.Ecx, context.SegDs, context.Esi, context.SegFs);
    WriteFormat(file, "EDX=%08x ES=%04x EDI=%08x GS=%04x\r\n", context.Edx, context.SegEs, context.Edi, context.SegGs);

    WriteText(file, "\r\nBytes at CS:EIP:\r\n");
    for (int i = 0; i < 16; ++i) {
        BYTE value = 0;
        ReadByteSafe(reinterpret_cast<const BYTE*>(context.Eip + static_cast<DWORD>(i)), &value);
        WriteFormat(file, "%02x ", value);
    }

    WriteText(file, "\r\n\r\nStack dump:\r\n");
    const DWORD stackBase = context.Esp & 0xFFFFFFE0;
    WriteStackWords(file, stackBase, stackBase + 160);
    WriteText(file, "\r\n");

    HANDLE process = GetCurrentProcess();
    if (SymInitialize(process, nullptr, TRUE)) {
        DWORD options = SymGetOptions();
        if ((options & 0x16) != 0x14) {
            SymSetOptions((options & 0xFFFFFFE9) | 0x14);
        }
        WriteCallStack(file, &context);
        SymCleanup(process);
    } else {
        WriteCallStack(file, &context);
    }

    WriteModuleList(file);
    WriteFormat(
        file,
        "[%x %04d/%02d/%02d %02d:%02d:%02d]: .\\DBSvr.cpp:147(Thu Feb 16 21:39:26 2006) exception\r\n",
        GetCurrentThreadId(),
        systemTime.wYear,
        systemTime.wMonth,
        systemTime.wDay,
        systemTime.wHour,
        systemTime.wMinute,
        systemTime.wSecond);
    CloseHandle(file);
}

void InvalidParameterSecurityHandler(const wchar_t*, const wchar_t*, const wchar_t*, unsigned int, uintptr_t)
{
    dbsvrt::system::CrashDump::SecurityHandler();
}

LONG WINAPI RecordExceptionInfo(EXCEPTION_POINTERS* exceptionInfo)
{
    if (dbsvrt::system::CIOException::IsEnable() &&
        exceptionInfo != nullptr &&
        exceptionInfo->ExceptionRecord != nullptr &&
        exceptionInfo->ExceptionRecord->ExceptionCode != 0xE06D7361 &&
        InterlockedExchange(&g_beenHere, 1) == 0) {
        dbsvrt::system::CrashDump::WriteExceptionDump(exceptionInfo);
    }

    if (g_previousFilter != nullptr) {
        return g_previousFilter(exceptionInfo);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

} // namespace

namespace dbsvrt { namespace system {

void CrashDump::Install()
{
    CIOException::Initialize();
    g_previousFilter = SetUnhandledExceptionFilter(RecordExceptionInfo);
    _set_invalid_parameter_handler(InvalidParameterSecurityHandler);
}

void CrashDump::WriteExceptionDump(_EXCEPTION_POINTERS* exceptionInfo)
{
    if (exceptionInfo == nullptr) return;

    CIOException::Lock();
    WriteExceptionReport(exceptionInfo);
    HANDLE file = CreateFileA(
        CIOException::DumpPath().c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ,
        nullptr,
        CREATE_ALWAYS,
        0x80000080,
        nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        MINIDUMP_EXCEPTION_INFORMATION info = {};
        info.ThreadId = GetCurrentThreadId();
        info.ExceptionPointers = exceptionInfo;
        info.ClientPointers = TRUE;
        MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal, &info, nullptr, nullptr);
        CloseHandle(file);
    }
    CIOException::SendMail();
    CIOException::Unlock();
}

void CrashDump::WriteCurrentDump()
{
    CONTEXT context = {};
    RtlCaptureContext(&context);

    EXCEPTION_RECORD record = {};
    record.ExceptionCode = 0;
    record.ExceptionAddress = reinterpret_cast<void*>(context.Eip);

    EXCEPTION_POINTERS pointers = {};
    pointers.ExceptionRecord = &record;
    pointers.ContextRecord = &context;
    WriteExceptionDump(&pointers);
}

void CrashDump::EBreak()
{
    if (CIOException::IsEnable() && InterlockedExchange(&g_target, 0) != 0) {
        if (CIOException::IsEnable()) {
            CIOException::ELog("EASSERT\n");
            WriteCurrentDump();
        }
    }
}

void CrashDump::SecurityHandler()
{
    CIOException::ELog("Buffer Overrun\n");
    if (CIOException::IsEnable()) {
        WriteCurrentDump();
    }
    ExitProcess(1);
}

} } // namespace dbsvrt::system
