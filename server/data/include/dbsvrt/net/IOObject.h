#pragma once

#include "dbsvrt/compat/Types.h"

namespace dbsvrt { namespace net {

class CIOObject {
public:
    CIOObject();
    virtual ~CIOObject();

    void AddRef();
    void AddRef(volatile LONG* ref);
    void Release();
    void Release(volatile LONG* ref);
    bool PostObject(int id);
    bool RegisterWait(HANDLE handle);
    void RegisterTimer(DWORD milliseconds, int id);

    LONG RefCount() const { return refCount_; }
    LONG GeneralRefCount() const { return generalRefCount_; }
    LONG TimerRefCount() const { return timerRefCount_; }

    static bool RegisterWait(int threadCount);
    static unsigned AddIOThread();
    static bool CloseIOThread();
    static void FreeIOThread();
    static void ShutdownWait();
    static bool BindCompletionHandle(HANDLE handle, CIOObject* object);
    static int GetIOThreadSnapshot(HANDLE* threadHandles, unsigned* threadIds, int maxThreads);

protected:
    virtual void OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped);
    virtual void OnWaitCallback();
    virtual void OnTimer(int id);
    virtual void OnFree();

    volatile LONG refCount_;
    volatile LONG timerRefCount_;
    volatile LONG generalRefCount_;

private:
    static void DrainTimerQueue();
    static DWORD DispatchDueTimers();
    static unsigned __stdcall IOThread(void* arg);
    static unsigned __stdcall WaitThread(void* arg);
};

} } // namespace dbsvrt::net
