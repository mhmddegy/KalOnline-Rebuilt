#include "mainsvrt/net/CompletionTimer.h"
#include "mainsvrt/net/CompletionPort.h"
#include "mainsvrt/net/WaitLoop.h"

#include <condition_variable>
#include <mutex>
#include <new>
#include <utility>

namespace mainsvrt {

class CIOCompletionTimer::State final : public CIOCompletionTarget {
public:
    explicit State(Callback callback)
        : callback_(callback ? std::make_shared<Callback>(std::move(callback)) : nullptr) {}

    bool Active() const
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        return callback_ != nullptr;
    }

    void Post(CIOCompletionPort* port, const std::shared_ptr<State>& state, DWORD kind)
    {
        // Cancel must finish after any in-flight submission, before its caller
        // can destroy the port. Do not dereference port outside this gate.
        const std::lock_guard<std::mutex> lock(mutex_);
        if (callback_) port->PostOwned(state, kind);
    }

    void Cancel()
    {
        std::shared_ptr<Callback> released;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            released = std::move(callback_);
        }
    }

    void WaitForCallbacks()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        drained_.wait(lock, [this] { return executing_ == 0; });
    }

    void OnCompletion(bool, DWORD kind, OVERLAPPED*) noexcept override
    {
        std::shared_ptr<Callback> callback;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            callback = callback_;
            if (!callback) return;
            ++executing_;
        }
        (*callback)(kind);
        callback.reset();
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            if (--executing_ == 0) drained_.notify_all();
        }
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable drained_;
    std::shared_ptr<Callback> callback_;
    std::size_t executing_ = 0;
};

CIOCompletionTimer::CIOCompletionTimer(CIOCompletionPort& port, CIOWaitLoop& waitLoop, Callback callback)
    : port_(port), waitLoop_(waitLoop), state_(std::make_shared<State>(std::move(callback))) {}

CIOCompletionTimer::~CIOCompletionTimer()
{
    Cancel();
    WaitForCallbacks();
}

bool CIOCompletionTimer::Schedule(DWORD delay, DWORD kind)
{
    if (!state_->Active()) return false;
    try {
        auto state = state_;
        auto* port = &port_;
        return waitLoop_.Schedule(delay, [state, port, kind] {
            state->Post(port, state, kind);
        });
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void CIOCompletionTimer::Cancel() { state_->Cancel(); }
void CIOCompletionTimer::WaitForCallbacks() { state_->WaitForCallbacks(); }

} // namespace mainsvrt
