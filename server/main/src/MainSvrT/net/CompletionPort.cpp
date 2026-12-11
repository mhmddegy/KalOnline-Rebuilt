#include "mainsvrt/net/CompletionPort.h"
#include "mainsvrt/system/StackDump.h"

#include <new>
#include <process.h>
#include <chrono>

namespace mainsvrt {
namespace {

struct WorkerSnapshot {
    std::vector<StackDumpWorker> threads;

    ~WorkerSnapshot()
    {
        for (const auto& thread : threads) {
            CloseHandle(thread.handle);
        }
    }
};

} // namespace

struct CIOCompletionPort::OwnedCompletion {
    explicit OwnedCompletion(std::shared_ptr<CIOCompletionTarget> value) : target(std::move(value)) {}
    std::shared_ptr<CIOCompletionTarget> target;
};

CIOCompletionPort::CIOCompletionPort() = default;

CIOCompletionPort::~CIOCompletionPort()
{
    Close();
}

bool CIOCompletionPort::Open(int threadCount)
{
    std::unique_lock<std::mutex> lock(lifecycle_);
    if (port_) {
        return false;
    }
    if (threadCount > 0) {
        if (static_cast<std::size_t>(threadCount) > threads_.max_size()) {
            return false;
        }
        try {
            threads_.reserve(static_cast<std::size_t>(threadCount));
        } catch (const std::bad_alloc&) {
            return false;
        }
    }

    SetProcessPriorityBoost(GetCurrentProcess(), TRUE);
    port_ = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
    if (!port_) {
        return false;
    }
    for (int index = 0; index < threadCount; ++index) {
        if (!StartThread()) {
            lock.unlock();
            Close();
            return false;
        }
    }
    return true;
}

DWORD CIOCompletionPort::AddThread()
{
    const std::lock_guard<std::mutex> lock(lifecycle_);
    if (!port_ || closing_ || threads_.size() == threads_.max_size()) {
        return 0;
    }
    try {
        threads_.reserve(threads_.size() + 1);
    } catch (const std::bad_alloc&) {
        return 0;
    }
    return StartThread();
}

DWORD CIOCompletionPort::StartThread()
{
    unsigned id = 0;
    const auto worker = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, RunThread, this, 0, &id));
    if (worker) {
        threads_.push_back(worker);
    }
    return worker ? static_cast<DWORD>(id) : 0;
}

void CIOCompletionPort::Close()
{
    HANDLE port = nullptr;
    std::vector<HANDLE> workers;
    {
        const std::lock_guard<std::mutex> lock(lifecycle_);
        if (!port_ || closing_) {
            return;
        }
        closing_ = true;
        port = port_;
        workers.swap(threads_);
    }

    bool portClosed = false;
    for (std::size_t index = 0; index < workers.size(); ++index) {
        if (!PostQueuedCompletionStatus(port, 0, 0, nullptr)) {
            CloseHandle(port);
            portClosed = true;
            break;
        }
    }
    for (HANDLE thread : workers) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
    if (!portClosed) {
        CloseHandle(port);
    }
    std::map<ULONG_PTR, std::unique_ptr<OwnedCompletion>> abandoned;
    {
        const std::lock_guard<std::mutex> lock(lifecycle_);
        abandoned.swap(owned_);
        releasingOwned_ = abandoned.size();
    }
    // A zero-worker port can accept posted work without ever dequeuing it.
    // Release payloads outside the lifecycle lock, before publishing quiescence.
    abandoned.clear();
    {
        const std::lock_guard<std::mutex> lock(lifecycle_);
        releasingOwned_ = 0;
        port_ = nullptr;
        closing_ = false;
    }
    ownedDrained_.notify_all();
}

bool CIOCompletionPort::Associate(HANDLE handle, CIOCompletionTarget& target) const
{
    const std::lock_guard<std::mutex> lock(lifecycle_);
    return port_ && !closing_ && !threads_.empty()
        && CreateIoCompletionPort(handle, port_, reinterpret_cast<ULONG_PTR>(&target), 0) != nullptr;
}

bool CIOCompletionPort::Post(CIOCompletionTarget& target, DWORD id) const
{
    const std::lock_guard<std::mutex> lock(lifecycle_);
    return port_ && !closing_
        && PostQueuedCompletionStatus(port_, id, reinterpret_cast<ULONG_PTR>(&target), nullptr) != FALSE;
}

bool CIOCompletionPort::PostOwned(std::shared_ptr<CIOCompletionTarget> target, DWORD id)
{
    if (!target) return false;
    try {
        auto completion = std::make_unique<OwnedCompletion>(std::move(target));
        const auto key = reinterpret_cast<ULONG_PTR>(completion.get());
        std::unique_lock<std::mutex> lock(lifecycle_);
        if (!port_ || closing_) return false;
        const auto inserted = owned_.emplace(key, std::move(completion));
        if (PostQueuedCompletionStatus(port_, id, key, nullptr)) return true;
        completion = std::move(inserted.first->second);
        owned_.erase(inserted.first);
        lock.unlock();
        ownedDrained_.notify_all();
        return false;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

std::unique_ptr<CIOCompletionPort::OwnedCompletion> CIOCompletionPort::TakeOwned(ULONG_PTR key)
{
    const std::lock_guard<std::mutex> lock(lifecycle_);
    const auto found = owned_.find(key);
    if (found == owned_.end()) return {};
    auto completion = std::move(found->second);
    owned_.erase(found);
    ++executingOwned_;
    return completion;
}

void CIOCompletionPort::FinishOwned() noexcept
{
    const std::lock_guard<std::mutex> lock(lifecycle_);
    --executingOwned_;
    if (owned_.empty() && !executingOwned_ && !releasingOwned_) ownedDrained_.notify_all();
}

bool CIOCompletionPort::WaitForOwnedCompletions(DWORD timeout) const
{
    std::unique_lock<std::mutex> lock(lifecycle_);
    const auto idle = [this] { return owned_.empty() && !executingOwned_ && !releasingOwned_; };
    if (timeout == INFINITE) {
        ownedDrained_.wait(lock, idle);
        return true;
    }
    return ownedDrained_.wait_for(lock, std::chrono::milliseconds(timeout), idle);
}

unsigned CIOCompletionPort::RunningThreads() const
{
    return runningThreads_.load();
}

bool CIOCompletionPort::DumpWorkerStacks(const std::wstring& directory, std::time_t serverStarted) const
{
    WorkerSnapshot snapshot;
    try {
        {
            const std::lock_guard<std::mutex> lock(lifecycle_);
            if (closing_) {
                return false;
            }
            snapshot.threads.reserve(threads_.size());
            const HANDLE process = GetCurrentProcess();
            for (const auto thread : threads_) {
                const auto id = GetThreadId(thread);
                HANDLE copy = nullptr;
                if (!id || !DuplicateHandle(process, thread, process, &copy, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
                    return false;
                }
                snapshot.threads.push_back({copy, id});
            }
        }
        return WriteStackDump(directory, serverStarted, snapshot.threads);
    } catch (const std::bad_alloc&) {
        return false;
    }
}

unsigned __stdcall CIOCompletionPort::RunThread(void* parameter)
{
    auto& dispatcher = *static_cast<CIOCompletionPort*>(parameter);
    const HANDLE port = dispatcher.port_;
    SetThreadIdealProcessor(GetCurrentThread(), 0x20);
    for (;;) {
        DWORD transferred = 0;
        ULONG_PTR key = 0;
        OVERLAPPED* overlapped = nullptr;
        const bool success = GetQueuedCompletionStatus(port, &transferred, &key, &overlapped, INFINITE) != FALSE;
        if (!key) {
            return 0;
        }
        auto owned = dispatcher.TakeOwned(key);
        ++dispatcher.runningThreads_;
        if (owned) {
            auto target = std::move(owned->target);
            target->OnCompletion(success, transferred, overlapped);
            target.reset();
            owned.reset();
            dispatcher.FinishOwned();
        } else {
            auto& target = *reinterpret_cast<CIOCompletionTarget*>(key);
            target.OnCompletion(success, transferred, overlapped);
        }
        --dispatcher.runningThreads_;
    }
}

} // namespace mainsvrt
