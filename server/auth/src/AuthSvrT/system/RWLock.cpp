#include "authsvrt/system/RWLock.h"
#include "authsvrt/system/IOException.h"

#include <intrin.h>

namespace {

LONG SignedConstant(unsigned long value)
{
    return static_cast<LONG>(value);
}

} // namespace

namespace authsvrt { namespace system {

CRWLock::CRWLock()
    : m_nCount(0),
      m_nLock(0),
      m_hREvent(CreateEventA(nullptr, FALSE, FALSE, nullptr)),
      m_hWEvent(CreateEventA(nullptr, FALSE, FALSE, nullptr)),
      m_dwEIP{0, 0}
{
}

CRWLock::~CRWLock()
{
    if (m_nCount != 0) EBREAK();
    CloseHandle(m_hREvent);
    CloseHandle(m_hWEvent);
}

void CRWLock::Wait()
{
    for (int count = 4000; --count >= 0;) {
        if (InterlockedExchange(&m_nLock, 1) == 0) return;
        _mm_pause();
    }
    for (int count = 4000; --count >= 0;) {
        SwitchToThread();
        if (InterlockedExchange(&m_nLock, 1) == 0) return;
    }
    while (true) {
        Sleep(1000);
        if (InterlockedExchange(&m_nLock, 1) == 0) return;
    }
}

void CRWLock::Enter()
{
    if (InterlockedExchange(&m_nLock, 1) != 0) Wait();
}

void CRWLock::Leave()
{
    InterlockedExchange(&m_nLock, 0);
}

// The owner slots follow the saved x86 stack frames.
#pragma optimize("y", off)
__declspec(noinline) void CRWLock::ReadLock()
{
    LONG count = InterlockedIncrement(&m_nCount);
    if ((count & 0x0000FF00L) != 0) {
        Enter();
        do {
            count = m_nCount;
            if (count >= 0) {
                count = InterlockedExchangeAdd(&m_nCount, 0x7FFFFFFFL) + 0x7FFFFFFFL;
                if (static_cast<short>(count) == 0) {
                    Leave();
                    SetEvent(m_hWEvent);
                } else {
                    Leave();
                }
                WaitForSingleObject(m_hWEvent, INFINITE);
                Enter();
                count = InterlockedExchangeAdd(&m_nCount, SignedConstant(0x80000001UL)) - 0x7FFFFFFFL;
            } else {
                count = InterlockedExchangeAdd(&m_nCount, 0x0000FFFFL) + 0x0000FFFFL;
                if (static_cast<short>(count) == 0) {
                    Leave();
                    SetEvent(m_hWEvent);
                } else {
                    Leave();
                }
                WaitForSingleObject(m_hREvent, INFINITE);
                Enter();
                count = InterlockedExchangeAdd(&m_nCount, SignedConstant(0xFFFF0001UL)) - 0x0000FFFFL;
            }
        } while ((count & 0x0000FF00L) != 0);

        if ((count & 0x00FF0000L) != 0) {
            Leave();
            SetEvent(m_hREvent);
        } else {
            Leave();
        }
    }

    if (static_cast<signed char>(count) == 1) RecordCallSites(m_dwEIP, _AddressOfReturnAddress());
}

void CRWLock::ReadUnlock()
{
    const LONG count = InterlockedDecrement(&m_nCount);
    if ((count & 0x00008080L) != 0) EBREAK();
    if (static_cast<short>(count) == 0 && (count & SignedConstant(0xFF000000UL)) != 0) {
        SetEvent(m_hWEvent);
    }
}

__declspec(noinline) void CRWLock::WriteLock()
{
    LONG count = InterlockedExchangeAdd(&m_nCount, 0x00000100L);
    if (static_cast<short>(count) != 0) {
        Enter();
        do {
            count = InterlockedExchangeAdd(&m_nCount, 0x00FFFF00L) + 0x00FFFF00L;
            if (static_cast<short>(count) == 0) {
                Leave();
                SetEvent(m_hWEvent);
            } else {
                Leave();
            }
            WaitForSingleObject(m_hWEvent, INFINITE);
            Enter();
            count = InterlockedExchangeAdd(&m_nCount, SignedConstant(0xFF000100UL));
        } while (static_cast<short>(count) != 0);
        Leave();
    }
    RecordCallSites(m_dwEIP, _AddressOfReturnAddress());
}

void CRWLock::WriteUnlock()
{
    const LONG count = InterlockedExchangeAdd(&m_nCount, SignedConstant(0xFFFFFF00UL)) - 0x00000100L;
    if ((count & 0x00008080L) != 0) EBREAK();
    if (static_cast<short>(count) == 0 && (count & SignedConstant(0xFF000000UL)) != 0) {
        SetEvent(m_hWEvent);
    }
}

__declspec(noinline) bool CRWLock::WriteTryLock()
{
    const LONG count = InterlockedExchangeAdd(&m_nCount, 0x00000100L);
    if (static_cast<short>(count) != 0) {
        InterlockedExchangeAdd(&m_nCount, SignedConstant(0xFFFFFF00UL));
        return false;
    }
    RecordCallSites(m_dwEIP, _AddressOfReturnAddress());
    return true;
}

#pragma optimize("", on)

} } // namespace authsvrt::system
