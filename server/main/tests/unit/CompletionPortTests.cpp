#include "mainsvrt/net/CompletionPort.h"
#include "mainsvrt/net/WaitLoop.h"

#include <memory>
#include <thread>

namespace {

class PostedTarget : public mainsvrt::CIOCompletionTarget {
public:
    PostedTarget(mainsvrt::CIOCompletionPort& port, HANDLE finished)
        : port_(port), finished_(finished)
    {
    }

    void OnCompletion(bool success, DWORD transferred, OVERLAPPED* overlapped) noexcept override
    {
        if (success && !overlapped && transferred >= 1 && transferred <= 3 && port_.RunningThreads()) {
            const LONG mask = 1L << transferred;
            if ((InterlockedOr(&seen_, mask) | mask) == 0x0E) {
                SetEvent(finished_);
            }
        }
    }

private:
    mainsvrt::CIOCompletionPort& port_;
    HANDLE finished_;
    volatile LONG seen_ = 0;
};

} // namespace

bool RunWaitLoopTests()
{
    mainsvrt::CIOWaitLoop loop;
    const HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    const HANDLE done = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!event || !done) {
        if (event) CloseHandle(event);
        if (done) CloseHandle(done);
        return false;
    }

    auto payload = std::make_shared<int>(1);
    const std::weak_ptr<int> pending = payload;
    bool firedLate = false;
    bool firedEarly = false;
    const bool lateScheduled = loop.Schedule(60000, [payload, &firedLate] { firedLate = *payload == 1; });
    payload.reset();
    std::thread dispatcher([&loop] { loop.Run(); });
    const bool registered = loop.Register(event, [&] {
        loop.Schedule(25, [&] {
            firedEarly = true;
            SetEvent(done);
        });
    });
    SetEvent(event);
    const bool dispatched = WaitForSingleObject(done, 3000) == WAIT_OBJECT_0;
    loop.Stop();
    dispatcher.join();
    CloseHandle(done);
    CloseHandle(event);
    return lateScheduled && registered && dispatched && firedEarly && !firedLate
        && pending.expired() && !loop.Schedule(0, [] {});
}

bool RunCompletionPortTests()
{
    mainsvrt::CIOCompletionPort port;
    HANDLE finished = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    if (!finished) {
        return false;
    }
    PostedTarget target(port, finished);
    const bool delivered = !port.AddThread() && port.Open(2) && !port.Open(2) && port.AddThread() != 0
        && port.Post(target, 1) && port.Post(target, 2) && port.Post(target, 3)
        && WaitForSingleObject(finished, 3000) == WAIT_OBJECT_0;
    port.Close();
    CloseHandle(finished);
    const bool quiescent = port.RunningThreads() == 0 && !port.Post(target, 4);
    const bool reopenedEmpty = port.Open(0);
    port.Close();
    return delivered && quiescent && reopenedEmpty && RunWaitLoopTests();
}
