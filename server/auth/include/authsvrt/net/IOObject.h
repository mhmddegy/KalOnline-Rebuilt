#pragma once

#include <windows.h>

#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
namespace authsvrt { namespace shutdown_lifetime_fixture {
void Record(const char* event);
void RecordRetirementPost();
} }
#endif

namespace authsvrt { namespace net {

class CIOSocket;

class CIOObject {
public:
    CIOObject();
    virtual ~CIOObject();

    CIOObject(const CIOObject&) = delete;
    CIOObject& operator=(const CIOObject&) = delete;

    void AddRef();
    void Release();
    bool PostObject(int id);
    bool RegisterWait(HANDLE handle);
    void AddTimer(DWORD milliseconds, int id);

protected:
    virtual void OnFree();
    virtual void OnTimer(int id);
    virtual void OnTimerCallback(int id);
    virtual void OnWaitCallback();
    virtual void OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped);

private:
    friend class CIOSocket;
    void AddRef(volatile LONG* counter);
    void Release(volatile LONG* counter);

    volatile LONG m_nRef;
    volatile LONG m_nTimerRef;
    volatile LONG m_nObjectRef;
};

static_assert(sizeof(CIOObject) == 16, "CIOObject must retain its Win32 layout");

} } // namespace authsvrt::net
