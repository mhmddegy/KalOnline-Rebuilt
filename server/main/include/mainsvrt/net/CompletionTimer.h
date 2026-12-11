#pragma once

#include <windows.h>
#include <functional>
#include <memory>

namespace mainsvrt {

class CIOCompletionPort;
class CIOWaitLoop;

// One-shot relative timers; a callback can rearm after completing its work.
// Cancel waits for an in-flight submission, not an executing owner callback.
// Destruction/WaitForCallbacks must occur outside a callback.
// Cancel and WaitForCallbacks finish expiry submissions and owner callbacks;
// canceled pending closures do not access the port after that boundary.
class CIOCompletionTimer {
public:
    using Callback = std::function<void(DWORD)>;
    CIOCompletionTimer(CIOCompletionPort& port, CIOWaitLoop& waitLoop, Callback callback);
    CIOCompletionTimer(const CIOCompletionTimer&) = delete;
    CIOCompletionTimer& operator=(const CIOCompletionTimer&) = delete;
    ~CIOCompletionTimer();

    bool Schedule(DWORD delay, DWORD kind);
    void Cancel();
    void WaitForCallbacks();

private:
    class State;
    CIOCompletionPort& port_;
    CIOWaitLoop& waitLoop_;
    std::shared_ptr<State> state_;
};

} // namespace mainsvrt
