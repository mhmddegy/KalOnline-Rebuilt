#pragma once

#include <cstddef>
#include <windows.h>

namespace authsvrt { namespace system {

class CIOException {
public:
    static void Open(const char* host, const char* from, const char* to);
    static void SendMail();
    static bool SendMail(const char* host, const char* from, const char* to, const char* bodyPath);
    static bool Enable();
    static bool Disable();
    static bool IsEnable();
#ifdef AUTHSVRT_ODBC_FIXTURE
    static void InstallUnhandledFilter();
#endif
    static LONG Filter(EXCEPTION_POINTERS* exception);
    struct WorkerSlot {
        HANDLE handle;
        unsigned int id;
    };
    static void DumpStack(const WorkerSlot* workers, std::size_t count);
};

void ELOG(const char* format, ...);
void EBREAK();
void TestException();
void RecordCallSites(DWORD (&sites)[2], const void* returnSlot);

} } // namespace authsvrt::system
