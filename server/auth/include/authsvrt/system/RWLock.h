#pragma once

#include <cstddef>
#include <windows.h>

namespace authsvrt { namespace system {

class CRWLock {
public:
    CRWLock();
    ~CRWLock();

    void ReadLock();
    void ReadUnlock();
    void WriteLock();
    void WriteUnlock();
    bool WriteTryLock();

private:
    void Wait();
    void Enter();
    void Leave();

    volatile LONG m_nCount;
    volatile LONG m_nLock;
    HANDLE m_hREvent;
    HANDLE m_hWEvent;
    DWORD m_dwEIP[2];
};

static_assert(sizeof(CRWLock) == 24, "CRWLock must retain its original Win32 layout");

} } // namespace authsvrt::system
