#include "dbsvrt/net/IOObject.h"

#include <process.h>

#include <array>
#include <mutex>
#include <queue>
#include <vector>

namespace dbsvrt { namespace net {

namespace {

constexpr int kMaxWaitHandles = 64;
constexpr DWORD kTimerInstancePeriod = 86400000;

struct TimerEntry {
    DWORD time;
    CIOObject* object;
    int id;
};

struct TimerCompare {
    bool operator()(const TimerEntry& left, const TimerEntry& right) const
    {
        return static_cast<LONG>(left.time - right.time) > 0;
    }
};

std::mutex g_waitLock;
std::recursive_mutex g_timerLock;
std::array<HANDLE, kMaxWaitHandles> g_waitHandles = {};
std::array<CIOObject*, kMaxWaitHandles> g_waitObjects = {};
LONG g_waitCount = 0;
HANDLE g_waitChangedEvent = nullptr;
HANDLE g_completionPort = nullptr;
HANDLE g_waitThread = nullptr;
volatile LONG g_terminating = 0;
std::vector<HANDLE> g_workerThreads;
std::vector<unsigned> g_workerThreadIds;
std::priority_queue<TimerEntry, std::vector<TimerEntry>, TimerCompare> g_timerQueue;
DWORD g_topTimerTime = 0;

class CIOTimerInstance : public CIOObject {
protected:
    void OnIOCallback(BOOL, DWORD transferred, OVERLAPPED*) override
    {
        if (transferred != 0) {
            PostObject(static_cast<int>(transferred - 1));
        } else if (g_waitChangedEvent != nullptr) {
            SetEvent(g_waitChangedEvent);
        }
    }

    void OnTimer(int id) override
    {
        RegisterTimer(kTimerInstancePeriod, id);
    }

    void OnFree() override
    {
    }
};

CIOTimerInstance g_timerInstance;

} // namespace

CIOObject::CIOObject()
    : refCount_(1)
    , timerRefCount_(0)
    , generalRefCount_(1)
{
}

CIOObject::~CIOObject()
{
}

void CIOObject::AddRef()
{
    AddRef(&generalRefCount_);
}

void CIOObject::AddRef(volatile LONG* ref)
{
    if (InterlockedIncrement(&refCount_) == 1) {
        refCount_ = 100;
    }
    InterlockedIncrement(ref);
}

void CIOObject::Release()
{
    Release(&generalRefCount_);
}

void CIOObject::Release(volatile LONG* ref)
{
    const LONG subRef = InterlockedDecrement(ref);
    if (subRef < 0) {
        *ref = 100;
        refCount_ = 100;
        return;
    }

    const LONG totalRef = InterlockedDecrement(&refCount_);
    if (totalRef > 0) return;

    if (totalRef < 0) {
        refCount_ = 100;
        return;
    }

    if (*ref != 0) {
        *ref = 100;
        refCount_ = 100;
        return;
    }

    OnFree();
}

bool CIOObject::PostObject(int id)
{
    if (g_completionPort == nullptr) return false;
    return PostQueuedCompletionStatus(g_completionPort, static_cast<DWORD>(id), reinterpret_cast<ULONG_PTR>(this), nullptr) != FALSE;
}

bool CIOObject::RegisterWait(HANDLE handle)
{
    std::lock_guard<std::mutex> guard(g_waitLock);
    if (g_waitCount >= kMaxWaitHandles) return false;

    const LONG index = g_waitCount++;
    g_waitHandles[static_cast<std::size_t>(index)] = handle;
    g_waitObjects[static_cast<std::size_t>(index)] = this;
    if (g_waitChangedEvent != nullptr) {
        SetEvent(g_waitChangedEvent);
    }
    return true;
}

void CIOObject::RegisterTimer(DWORD milliseconds, int id)
{
    const DWORD time = GetTickCount() + milliseconds;
    AddRef(&timerRefCount_);

    std::lock_guard<std::recursive_mutex> guard(g_timerLock);
    g_timerQueue.push(TimerEntry{ time, this, id });
    g_topTimerTime = g_timerQueue.top().time;
    if (g_waitChangedEvent != nullptr) {
        SetEvent(g_waitChangedEvent);
    }
}

bool CIOObject::RegisterWait(int threadCount)
{
    SetProcessPriorityBoost(GetCurrentProcess(), TRUE);
    g_terminating = 0;

    if (g_waitChangedEvent == nullptr) {
        g_waitChangedEvent = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    }
    if (g_completionPort == nullptr) {
        g_completionPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
    }
    if (g_completionPort == nullptr) return false;

    {
        std::lock_guard<std::recursive_mutex> guard(g_timerLock);
        if (g_timerQueue.empty()) {
            g_timerInstance.RegisterTimer(kTimerInstancePeriod, 0);
        }
    }

    if (g_waitThread == nullptr) {
        unsigned waitThreadId = 0;
        g_waitThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, WaitThread, nullptr, 0, &waitThreadId));
        if (g_waitThread == nullptr) return false;
    }

    for (int i = 0; i < threadCount; ++i) {
        AddIOThread();
    }
    return !g_workerThreads.empty() || threadCount == 0;
}

unsigned CIOObject::AddIOThread()
{
    if (g_completionPort == nullptr || g_terminating) return 0;

    unsigned threadId = 0;
    const std::size_t index = g_workerThreads.size();
    HANDLE thread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, IOThread, reinterpret_cast<void*>(index), 0, &threadId));
    if (thread == nullptr) return 0;

    g_workerThreads.push_back(thread);
    g_workerThreadIds.push_back(threadId);
    return threadId;
}

bool CIOObject::CloseIOThread()
{
    if (InterlockedExchange(&g_terminating, 1) != 0) return false;
    if (g_waitChangedEvent != nullptr) {
        SetEvent(g_waitChangedEvent);
    }
    return true;
}

void CIOObject::FreeIOThread()
{
    g_workerThreadIds.clear();
}

bool CIOObject::BindCompletionHandle(HANDLE handle, CIOObject* object)
{
    if (handle == INVALID_HANDLE_VALUE || object == nullptr) return false;
    if (g_completionPort == nullptr) {
        g_completionPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
    }
    if (g_completionPort == nullptr) return false;

    return CreateIoCompletionPort(handle, g_completionPort, reinterpret_cast<ULONG_PTR>(object), 0) != nullptr;
}

int CIOObject::GetIOThreadSnapshot(HANDLE* threadHandles, unsigned* threadIds, int maxThreads)
{
    if (threadHandles == nullptr || threadIds == nullptr || maxThreads <= 0) return 0;

    const int count = static_cast<int>(std::min<std::size_t>(g_workerThreads.size(), static_cast<std::size_t>(maxThreads)));
    for (int i = 0; i < count; ++i) {
        threadHandles[i] = g_workerThreads[static_cast<std::size_t>(i)];
        threadIds[i] = g_workerThreadIds[static_cast<std::size_t>(i)];
    }
    return count;
}

void CIOObject::DrainTimerQueue()
{
    std::lock_guard<std::recursive_mutex> guard(g_timerLock);
    while (!g_timerQueue.empty()) {
        TimerEntry entry = g_timerQueue.top();
        g_timerQueue.pop();
        if (entry.object != nullptr) {
            entry.object->Release(&entry.object->timerRefCount_);
        }
    }
    g_topTimerTime = 0;
}

DWORD CIOObject::DispatchDueTimers()
{
    std::lock_guard<std::recursive_mutex> guard(g_timerLock);
    while (!g_timerQueue.empty()) {
        const DWORD tick = GetTickCount();
        const TimerEntry entry = g_timerQueue.top();
        const DWORD wait = entry.time - tick;
        if (static_cast<LONG>(wait) > 0) {
            g_topTimerTime = entry.time;
            return wait;
        }

        g_timerQueue.pop();
        if (entry.object != nullptr) {
            entry.object->OnTimer(entry.id);
            entry.object->Release(&entry.object->timerRefCount_);
        }
    }

    g_topTimerTime = 0;
    return INFINITE;
}

void CIOObject::ShutdownWait()
{
    CloseIOThread();

    if (g_completionPort != nullptr) {
        for (std::size_t i = 0; i < g_workerThreads.size(); ++i) {
            PostQueuedCompletionStatus(g_completionPort, 0, 0, nullptr);
        }
    }

    if (g_waitChangedEvent != nullptr) {
        SetEvent(g_waitChangedEvent);
    }

    if (g_waitThread != nullptr) {
        WaitForSingleObject(g_waitThread, INFINITE);
        CloseHandle(g_waitThread);
        g_waitThread = nullptr;
    }

    DrainTimerQueue();

    for (HANDLE thread : g_workerThreads) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
    g_workerThreads.clear();
    FreeIOThread();

    if (g_completionPort != nullptr) {
        CloseHandle(g_completionPort);
        g_completionPort = nullptr;
    }
    if (g_waitChangedEvent != nullptr) {
        CloseHandle(g_waitChangedEvent);
        g_waitChangedEvent = nullptr;
    }

    std::lock_guard<std::mutex> guard(g_waitLock);
    g_waitCount = 0;
    g_waitHandles = {};
    g_waitObjects = {};
}

void CIOObject::OnIOCallback(BOOL, DWORD transferred, OVERLAPPED* overlapped)
{
    if (overlapped != nullptr) {
        refCount_ = 100;
    }
    OnTimer(static_cast<int>(transferred));
    Release(&timerRefCount_);
}

void CIOObject::OnWaitCallback()
{
}

void CIOObject::OnTimer(int)
{
}

void CIOObject::OnFree()
{
    delete this;
}

unsigned __stdcall CIOObject::IOThread(void*)
{
    while (!g_terminating) {
        DWORD transferred = 0;
        ULONG_PTR completionKey = 0;
        OVERLAPPED* overlapped = nullptr;
        const BOOL success = GetQueuedCompletionStatus(g_completionPort, &transferred, &completionKey, &overlapped, INFINITE);
        if (completionKey == 0) {
            if (g_terminating) break;
            continue;
        }

        CIOObject* object = reinterpret_cast<CIOObject*>(completionKey);
        object->OnIOCallback(success, transferred, overlapped);
    }
    return 0;
}

unsigned __stdcall CIOObject::WaitThread(void*)
{
    while (!g_terminating) {
        const DWORD timeout = CIOObject::DispatchDueTimers();
        if (g_terminating) break;

        std::array<HANDLE, kMaxWaitHandles + 1> handles = {};
        std::array<CIOObject*, kMaxWaitHandles + 1> objects = {};
        DWORD count = 1;
        handles[0] = g_waitChangedEvent;

        {
            std::lock_guard<std::mutex> guard(g_waitLock);
            for (LONG i = 0; i < g_waitCount && count < handles.size(); ++i) {
                handles[count] = g_waitHandles[static_cast<std::size_t>(i)];
                objects[count] = g_waitObjects[static_cast<std::size_t>(i)];
                ++count;
            }
        }

        const DWORD result = WaitForMultipleObjects(count, handles.data(), FALSE, timeout);
        if (g_terminating) break;
        if (result == WAIT_TIMEOUT) continue;
        if (result == WAIT_OBJECT_0) continue;

        const DWORD index = result - WAIT_OBJECT_0;
        if (index < count && objects[index] != nullptr) {
            objects[index]->OnWaitCallback();
        }
    }
    return 0;
}

} } // namespace dbsvrt::net
