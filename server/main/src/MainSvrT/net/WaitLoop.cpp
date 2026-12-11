#include "mainsvrt/net/WaitLoop.h"

#include <algorithm>
#include <array>
#include <utility>

namespace mainsvrt {
namespace {

ULONGLONG ReadWaitTick()
{
    return GetTickCount64();
}

} // namespace

CIOWaitLoop::CIOWaitLoop(TickSource tickSource)
    : wake_(CreateEventW(nullptr, FALSE, FALSE, nullptr)), tickSource_(tickSource ? tickSource : ReadWaitTick)
{
}

CIOWaitLoop::~CIOWaitLoop()
{
    if (wake_) {
        CloseHandle(wake_);
    }
}

bool CIOWaitLoop::Register(HANDLE event, Callback callback)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!wake_ || !event || !callback || stopping_ || registrations_.size() == MAXIMUM_WAIT_OBJECTS - 1) {
        return false;
    }
    registrations_.push_back({event, std::move(callback)});
    SetEvent(wake_);
    return true;
}

bool CIOWaitLoop::Schedule(DWORD delay, Callback callback)
{
    const auto deadline = tickSource_() + delay;
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!wake_ || !callback || stopping_) {
        return false;
    }
    const bool earlier = timers_.empty() || deadline < timers_.front().deadline;
    timers_.push_back({deadline, std::move(callback)});
    std::push_heap(timers_.begin(), timers_.end());
    if (earlier) {
        SetEvent(wake_);
    }
    return true;
}

void CIOWaitLoop::Run()
{
    if (!wake_) {
        return;
    }

    std::array<HANDLE, MAXIMUM_WAIT_OBJECTS> handles = {};
    handles[0] = wake_;
    for (;;) {
        Callback callback;
        DWORD count = 1;
        DWORD timeout = INFINITE;
        {
            const std::lock_guard<std::mutex> lock(mutex_);
            if (stopping_) {
                break;
            }
            const auto now = tickSource_();
            if (!timers_.empty() && timers_.front().deadline <= now) {
                std::pop_heap(timers_.begin(), timers_.end());
                callback = std::move(timers_.back().callback);
                timers_.pop_back();
            } else {
                if (!timers_.empty()) {
                    timeout = static_cast<DWORD>((std::min)(timers_.front().deadline - now,
                                                            static_cast<ULONGLONG>(INFINITE - 1)));
                }
                for (const auto& registration : registrations_) {
                    handles[count++] = registration.event;
                }
            }
        }
        if (!callback) {
            const DWORD result = WaitForMultipleObjects(count, handles.data(), FALSE, timeout);
            if (result == WAIT_FAILED) {
                break;
            }
            if (result > WAIT_OBJECT_0 && result < WAIT_OBJECT_0 + count) {
                const std::lock_guard<std::mutex> lock(mutex_);
                if (!stopping_) {
                    callback = registrations_[result - WAIT_OBJECT_0 - 1].callback;
                }
            }
        }
        if (callback) {
            callback();
        }
    }

    std::vector<Timer> pending;
    std::vector<Registration> registrations;
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
        registrations.swap(registrations_);
        pending.swap(timers_);
    }
}

void CIOWaitLoop::Stop()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    stopping_ = true;
    if (wake_) {
        SetEvent(wake_);
    }
}

} // namespace mainsvrt
