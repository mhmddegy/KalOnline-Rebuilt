#include "authsvrt/net/IOSocket.h"
#include "authsvrt/net/IOBuffer.h"
#include "authsvrt/system/IOException.h"
#include "authsvrt/system/Log.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <climits>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <process.h>
#include <queue>
#include <vector>

namespace authsvrt { namespace net {

#ifdef AUTHSVRT_TIMER_SENTINEL_FIXTURE
namespace timer_sentinel_fixture {
DWORD GetTickCount();
void ObserveWait(DWORD tick, LONG timeout);
}
using timer_sentinel_fixture::GetTickCount;
#endif

#ifdef AUTHSVRT_TIMER_ORDER_FIXTURE
namespace timer_order_fixture {
DWORD ScheduleTick(DWORD milliseconds, int id);
void SignalWake(HANDLE event);
}
#endif

namespace {

struct CIOTimer {
    DWORD deadline;
    CIOObject* object;
    int id;

    bool operator<(const CIOTimer& other) const
    {
        return static_cast<LONG>(deadline - other.deadline) > 0;
    }
};

constexpr DWORD kTimerInstancePeriod = 86400000;
using WorkerRetirement = CIOSocket::WorkerRetirement;
using WorkerSlot = system::CIOException::WorkerSlot;

struct CBufferPoolCleanup {
    ~CBufferPoolCleanup()
    {
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
        shutdown_lifetime_fixture::Record("iocp-worker-storage-destroyed");
#endif
        CIOBuffer::FreeAll();
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
        shutdown_lifetime_fixture::Record("io-buffer-pool-drained");
#endif
    }
};

struct Runtime {
    std::recursive_mutex lock;
    // Shutdown can signal the timer event while a callback holds the runtime lock.
    std::mutex timerEventLock;
    std::priority_queue<CIOTimer> timers;
    std::array<HANDLE, MAXIMUM_WAIT_OBJECTS> handles = {};
    std::array<CIOObject*, MAXIMUM_WAIT_OBJECTS> waitObjects = {};
    // Native CInit frees the worker storage at 0x40DF17 before draining buffers at 0x40DF1C.
    // Member destruction reverses declaration order.
    CBufferPoolCleanup bufferPoolCleanup;
    std::vector<WorkerSlot> workers;
#ifdef AUTHSVRT_ODBC_FIXTURE
    unsigned int failedWorkerSlot = UINT_MAX;
    CIOSocket::PoolSetupFailure setupFailure = CIOSocket::PoolSetupFailure::None;
    bool failNextAssociation = false;
#endif
    DWORD handleCount = 0;
    DWORD topTime = 0;
    HANDLE event = nullptr;
    HANDLE port = nullptr;
    bool timerActive = false;
    std::atomic<bool> stopping{false};
    WorkerRetirement retirement = WorkerRetirement::Join;
    volatile LONG runningWorkers = 0;
};

Runtime g_runtime;

class CIOTimerInstance final : public CIOObject {
public:
    void OnTimerCallback(int id) override
    {
        g_runtime.timers.push({GetTickCount() + kTimerInstancePeriod, this, id});
        g_runtime.topTime = g_runtime.timers.top().deadline;
    }

    void OnIOCallback(BOOL, DWORD remaining, OVERLAPPED*) override
    {
        if (remaining != 0) {
            PostObject(static_cast<int>(remaining - 1));
        } else {
            std::lock_guard<std::mutex> guard(g_runtime.timerEventLock);
            SetEvent(g_runtime.event);
        }
        SuspendThread(GetCurrentThread());
    }
};

CIOTimerInstance g_instance;

void* VTableAddress(const CIOObject* object)
{
    void* address;
    std::memcpy(&address, object, sizeof(address));
    return address;
}

bool IsImageVTable(const void* table)
{
    const auto* image = reinterpret_cast<const BYTE*>(GetModuleHandleA(nullptr));
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    const auto* pe = reinterpret_cast<const IMAGE_NT_HEADERS*>(image + dos->e_lfanew);
    const auto address = reinterpret_cast<std::uintptr_t>(table);
    const auto base = reinterpret_cast<std::uintptr_t>(image);
    return address >= base && address - base < pe->OptionalHeader.SizeOfImage &&
        (address & (alignof(void*) - 1)) == 0;
}

unsigned RefOffset(const CIOObject* object, const volatile LONG* counter)
{
    return static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(counter) -
                                 reinterpret_cast<std::uintptr_t>(object));
}

} // namespace

CIOObject::CIOObject() : m_nRef(1), m_nTimerRef(0), m_nObjectRef(1)
{
}

CIOObject::~CIOObject() = default;

void CIOObject::AddRef()
{
    AddRef(&m_nObjectRef);
}

void CIOObject::AddRef(volatile LONG* counter)
{
    if (InterlockedIncrement(&m_nRef) == 1) {
        system::EBREAK();
        m_nRef = 100;
    }
    InterlockedIncrement(counter);
}

void CIOObject::Release()
{
    Release(&m_nObjectRef);
}

void CIOObject::Release(volatile LONG* counter)
{
    const LONG subcount = InterlockedDecrement(counter);
    if (subcount < 0) {
        system::ELOG("CIOObject::Release %p %p %x %d\n", static_cast<void*>(this), VTableAddress(this),
                     RefOffset(this, counter), static_cast<int>(subcount));
        system::EBREAK();
        *counter = 100;
        m_nRef = 100;
        return;
    }

    const LONG refs = InterlockedDecrement(&m_nRef);
    if (refs > 0) return;
    if (refs < 0) {
        system::ELOG("CIOObject::Release %p %p %d\n", static_cast<void*>(this), VTableAddress(this),
                     static_cast<int>(refs));
        system::EBREAK();
        m_nRef = 100;
        return;
    }
    const LONG remaining = *counter;
    if (remaining != 0) {
        system::ELOG("CIOObject::Release %p %p %x %d\n", static_cast<void*>(this), VTableAddress(this),
                     RefOffset(this, counter), static_cast<int>(remaining));
        system::EBREAK();
        *counter = 100;
        m_nRef = 100;
        return;
    }
    OnFree();
}

bool CIOObject::PostObject(int id)
{
    return PostQueuedCompletionStatus(g_runtime.port, static_cast<DWORD>(id),
                                      reinterpret_cast<ULONG_PTR>(this), nullptr) != FALSE;
}

bool CIOObject::RegisterWait(HANDLE handle)
{
    std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
    if (!g_runtime.timerActive || g_runtime.stopping ||
        g_runtime.handleCount == g_runtime.handles.size()) return false;

    const DWORD slot = g_runtime.handleCount++;
    g_runtime.handles[slot] = handle;
    g_runtime.waitObjects[slot] = this;
    SetEvent(g_runtime.event);
    return true;
}

void CIOObject::AddTimer(DWORD milliseconds, int id)
{
    // IDA 0x40E348 samples the tick before entering the timer lock at 0x40E359.
#ifdef AUTHSVRT_TIMER_ORDER_FIXTURE
    const DWORD deadline = timer_order_fixture::ScheduleTick(milliseconds, id) + milliseconds;
#else
    const DWORD deadline = GetTickCount() + milliseconds;
#endif
    std::unique_lock<std::recursive_mutex> guard(g_runtime.lock);
    if (!g_runtime.timerActive || g_runtime.stopping) return;

    AddRef(&m_nTimerRef);
    g_runtime.timers.push({deadline, this, id});
    if (static_cast<LONG>(g_runtime.topTime - deadline) > 0) {
        g_runtime.topTime = deadline;
        // IDA 0x40E398 releases the queue before signaling at 0x40E3A3.
        // Keep shutdown from closing or replacing this event across the unlock.
        std::lock_guard<std::mutex> eventGuard(g_runtime.timerEventLock);
        guard.unlock();
#ifdef AUTHSVRT_TIMER_ORDER_FIXTURE
        timer_order_fixture::SignalWake(g_runtime.event);
#else
        SetEvent(g_runtime.event);
#endif
    }
}

void CIOObject::OnFree()
{
    delete this;
}

void CIOObject::OnTimer(int)
{
}

void CIOObject::OnTimerCallback(int id)
{
    if (!PostObject(id)) {
        system::EBREAK();
        // 0x40E3EA calls the general Release overload on this edge.
        Release();
    }
}

void CIOObject::OnWaitCallback()
{
}

void CIOObject::OnIOCallback(BOOL, DWORD transferred, OVERLAPPED* overlapped)
{
    if (overlapped != nullptr) system::EBREAK();
    OnTimer(static_cast<int>(transferred));
    Release(&m_nTimerRef);
}

bool CIOSocket::Associate(SOCKET socket)
{
    std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
    // Native Initialize passes the shared port even when setup left it null.
    // A newly created per-socket port is left to process teardown.
    HANDLE port = g_runtime.port;
#ifdef AUTHSVRT_ODBC_FIXTURE
    if (g_runtime.failNextAssociation) {
        port = INVALID_HANDLE_VALUE;
        g_runtime.failNextAssociation = false;
    }
#endif
    if (CreateIoCompletionPort(reinterpret_cast<HANDLE>(socket), port,
                               reinterpret_cast<ULONG_PTR>(this), 0) != nullptr) return true;
    const DWORD error = GetLastError();
    system::ELOG("CreateIoCompletionPort: %d %x %x\n", static_cast<int>(error),
                 static_cast<unsigned>(socket), static_cast<unsigned>(reinterpret_cast<ULONG_PTR>(port)));
    return false;
}

HANDLE CIOSocket::CreateWorker(unsigned int slot, unsigned int* id)
{
#ifdef AUTHSVRT_ODBC_FIXTURE
    if (g_runtime.failedWorkerSlot == slot) {
        g_runtime.failedWorkerSlot = UINT_MAX;
        return nullptr;
    }
#endif
    return reinterpret_cast<HANDLE>(_beginthreadex(
        nullptr, 0, IOThread, reinterpret_cast<void*>(static_cast<ULONG_PTR>(slot)), 0, id));
}

bool CIOSocket::CreateIOThread(int count, WorkerRetirement retirement)
{
    std::unique_lock<std::recursive_mutex> guard(g_runtime.lock);
    if (count <= 0 || g_runtime.timerActive || g_runtime.port != nullptr) return false;
    g_runtime.workers.reserve(count);
    SetProcessPriorityBoost(GetCurrentProcess(), TRUE);
    HANDLE event = nullptr;
#ifdef AUTHSVRT_ODBC_FIXTURE
    const auto failure = g_runtime.setupFailure;
    g_runtime.setupFailure = PoolSetupFailure::None;
    if (failure != PoolSetupFailure::TimerEvent)
#endif
        event = CreateEventA(nullptr, FALSE, FALSE, nullptr);
    if (event == nullptr && retirement == WorkerRetirement::Join) return false;
#ifdef AUTHSVRT_ODBC_FIXTURE
    if (failure == PoolSetupFailure::CompletionPort) g_runtime.port = nullptr;
    else
#endif
        g_runtime.port = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
    if (g_runtime.port == nullptr && retirement == WorkerRetirement::Join) {
        CloseHandle(event);
        return false;
    }

    g_runtime.retirement = retirement;
    {
        std::lock_guard<std::mutex> eventGuard(g_runtime.timerEventLock);
        g_runtime.event = event;
        g_runtime.stopping = false;
        g_runtime.timerActive = true;
    }
    g_instance.OnTimerCallback(0);
    g_instance.AddRef(&g_instance.m_nTimerRef);
    if (
#ifdef AUTHSVRT_ODBC_FIXTURE
        failure == PoolSetupFailure::TimerWait ||
#endif
        !g_instance.RegisterWait(g_runtime.event)) {
        system::LOG_ERR("RegisterWait error for timer");
        if (retirement == WorkerRetirement::Join) {
            CloseIOThread();
            guard.unlock();
            WaitThread();
        }
        return false;
    }
    for (int i = 0; i < count; ++i) {
        WorkerSlot worker{};
        worker.handle = CreateWorker(static_cast<unsigned int>(i), &worker.id);
        // The application keeps every configured slot and continues the loop after failure.
        if (worker.handle == nullptr && retirement == WorkerRetirement::Join) {
            CloseIOThread();
            guard.unlock();
            WaitThread();
            return false;
        }
        g_runtime.workers.push_back(worker);
    }
    return true;
}

unsigned int CIOSocket::AddIOThread()
{
    std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
    if (g_runtime.port == nullptr ||
        (g_runtime.stopping && g_runtime.retirement == WorkerRetirement::Join)) return 0;

    const auto index = g_runtime.workers.size();
    // The original dispatch leaves jump-table index 1 in ECX, which seeds the
    // thread ID slot before _beginthreadex. It counts the slot even on failure.
    g_runtime.workers.push_back({nullptr, 1});
    auto& worker = g_runtime.workers.back();
    worker.handle = CreateWorker(static_cast<unsigned int>(index), &worker.id);
    return worker.id;
}

#ifdef AUTHSVRT_ODBC_FIXTURE
void CIOSocket::FailWorkerCreationAtSlotFixture(unsigned int slot)
{
    std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
    g_runtime.failedWorkerSlot = slot;
}

void CIOSocket::FailPoolSetupFixture(PoolSetupFailure stage)
{
    std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
    g_runtime.setupFailure = stage;
}

bool CIOSocket::WaitForWorkerExitFixture(unsigned int slot, DWORD timeout, DWORD& exitCode)
{
    HANDLE worker = nullptr;
    {
        std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
        if (slot >= g_runtime.workers.size() || !g_runtime.workers[slot].handle) return false;
        const HANDLE process = GetCurrentProcess();
        if (!DuplicateHandle(process, g_runtime.workers[slot].handle, process, &worker, 0, FALSE,
                             DUPLICATE_SAME_ACCESS)) return false;
    }
    const bool exited = WaitForSingleObject(worker, timeout) == WAIT_OBJECT_0 &&
        GetExitCodeThread(worker, &exitCode) != FALSE;
    CloseHandle(worker);
    return exited;
}

void CIOSocket::FailNextSocketAssociationFixture()
{
    std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
    g_runtime.failNextAssociation = true;
}
#endif

bool CIOSocket::CloseIOThread()
{
    std::lock_guard<std::mutex> guard(g_runtime.timerEventLock);
    if (!g_runtime.timerActive || g_runtime.stopping.exchange(true)) return false;
    SetEvent(g_runtime.event);
    return true;
}

void CIOSocket::DrainTimers()
{
    while (!g_runtime.timers.empty()) {
        CIOObject* object = g_runtime.timers.top().object;
        object->Release(&object->m_nTimerRef);
        g_runtime.timers.pop();
    }
}

void CIOSocket::WaitThread()
{
    int workerCount;
    WorkerRetirement retirement;
    for (;;) {
        std::array<HANDLE, MAXIMUM_WAIT_OBJECTS> handles;
        DWORD count;
        LONG timeout;
        {
            std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
            if (!g_runtime.timerActive) return;

            const DWORD tick = GetTickCount();
            timeout = static_cast<LONG>(g_runtime.topTime - tick);
            while (timeout <= 0) {
                const CIOTimer timer = g_runtime.timers.top();
                g_runtime.timers.pop();
                void* const table = VTableAddress(timer.object);
                if (IsImageVTable(table)) {
                    timer.object->OnTimerCallback(timer.id);
                } else {
                    system::ELOG("illegal object %p %p\n", static_cast<void*>(timer.object), table);
                    system::EBREAK();
                }
                g_runtime.topTime = g_runtime.timers.top().deadline;
                timeout = static_cast<LONG>(g_runtime.topTime - tick);
            }
            handles = g_runtime.handles;
            count = g_runtime.handleCount;
#ifdef AUTHSVRT_TIMER_SENTINEL_FIXTURE
            timer_sentinel_fixture::ObserveWait(tick, timeout);
#endif
        }
        const DWORD result = WaitForMultipleObjects(count, handles.data(), FALSE, timeout);
        CIOObject* object = nullptr;
        {
            std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
            // IDA 0x40E5EB checks termination after the wait has had a chance to consume the event.
            if (g_runtime.stopping) {
                DrainTimers();
                workerCount = static_cast<int>(g_runtime.workers.size());
                retirement = g_runtime.retirement;
                if (retirement == WorkerRetirement::Join) {
                    workerCount = static_cast<int>(std::count_if(g_runtime.workers.begin(), g_runtime.workers.end(),
                        [](const WorkerSlot& worker) { return worker.handle != nullptr; }));
                }
                break;
            }
            if (result < count) object = g_runtime.waitObjects[result];
        }
        if (object) object->OnWaitCallback();
    }

    if (workerCount != 0 || retirement == WorkerRetirement::Suspend) g_instance.PostObject(workerCount - 1);
    if (retirement == WorkerRetirement::Suspend) {
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
        shutdown_lifetime_fixture::RecordRetirementPost();
#endif
        WaitForSingleObject(g_runtime.event, INFINITE);
        std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
        std::lock_guard<std::mutex> eventGuard(g_runtime.timerEventLock);
        if (g_runtime.event) CloseHandle(g_runtime.event);
        g_runtime.event = nullptr;
        g_runtime.timerActive = false;
        g_runtime.handleCount = 0;
        // The original lets process exit reclaim the IOCP and worker handles.
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
        shutdown_lifetime_fixture::Record("iocp-retirement-wait-returned");
#endif
        return;
    }
    for (const auto& worker : g_runtime.workers) {
        if (!worker.handle) continue;
        WaitForSingleObject(worker.handle, INFINITE);
        CloseHandle(worker.handle);
    }
    std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
    std::lock_guard<std::mutex> eventGuard(g_runtime.timerEventLock);
    g_runtime.workers.clear();
    CloseHandle(g_runtime.port);
    CloseHandle(g_runtime.event);
    g_runtime.port = nullptr;
    g_runtime.event = nullptr;
    g_runtime.timerActive = false;
    g_runtime.handleCount = 0;
    g_runtime.stopping = false;
}

LONG CIOSocket::RunningWorkers()
{
    return InterlockedCompareExchange(&g_runtime.runningWorkers, 0, 0);
}

void CIOSocket::DumpStack()
{
    std::vector<WorkerSlot> workers;
    {
        std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
        workers = g_runtime.workers;
    }
    system::CIOException::DumpStack(workers.data(), workers.size());
    system::CIOException::SendMail();
}

unsigned __stdcall CIOSocket::IOThread(void*)
{
    SetThreadIdealProcessor(GetCurrentThread(), MAXIMUM_PROCESSORS);
    for (;;) {
        DWORD transferred = 0;
        ULONG_PTR key = 0;
        OVERLAPPED* overlapped = nullptr;
        const BOOL success = GetQueuedCompletionStatus(g_runtime.port, &transferred, &key, &overlapped, INFINITE);
        if (key == reinterpret_cast<ULONG_PTR>(&g_instance)) {
            WorkerRetirement retirement;
            {
                std::lock_guard<std::recursive_mutex> guard(g_runtime.lock);
                retirement = g_runtime.retirement;
            }
            if (retirement == WorkerRetirement::Join) {
                if (transferred != 0) g_instance.PostObject(static_cast<int>(transferred - 1));
                return 0;
            }
        }
        if (key == 0) return 0;
        InterlockedIncrement(&g_runtime.runningWorkers);
        reinterpret_cast<CIOObject*>(key)->OnIOCallback(success, transferred, overlapped);
        InterlockedDecrement(&g_runtime.runningWorkers);
    }
}

} } // namespace authsvrt::net
