#include "mainsvrt/net/CompletionTimer.h"
#include "mainsvrt/net/CompletionPort.h"
#include "mainsvrt/net/WaitLoop.h"

#include <atomic>
#include <cstdio>
#include <memory>
#include <new>
#include <thread>

namespace {
constexpr DWORD timeout = 3000;
struct Event {
    HANDLE value = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    ~Event() { if (value) CloseHandle(value); }
    bool Wait(DWORD delay = timeout) const { return value && WaitForSingleObject(value, delay) == WAIT_OBJECT_0; }
    void Set() const { SetEvent(value); }
};
std::atomic<ULONGLONG> timerTick{0};
ULONGLONG ReadTimerTick() { return timerTick.load(); }

class LoopThread {
public:
    explicit LoopThread(mainsvrt::CIOWaitLoop& loop) : loop_(loop)
    {
        valid_ = wake_.value && loop_.Register(wake_.value, [this] { ResetEvent(wake_.value); });
        if (valid_) thread_ = std::thread([this] { id_ = GetCurrentThreadId(); loop_.Run(); });
    }
    ~LoopThread() { Stop(); }
    void Stop() { loop_.Stop(); if (thread_.joinable()) thread_.join(); }
    DWORD Id() const { return id_.load(); }
    bool Advance(ULONGLONG tick)
    {
        auto barrier = std::make_shared<Event>();
        timerTick.store(tick);
        if (!valid_ || !barrier->value || !loop_.Schedule(1, [barrier] { barrier->Set(); })) return false;
        timerTick.store(tick + 1);
        wake_.Set();
        return barrier->Wait();
    }
private:
    mainsvrt::CIOWaitLoop& loop_;
    Event wake_;
    bool valid_ = false;
    std::thread thread_;
    std::atomic<DWORD> id_{0};
};

class Blocker final : public mainsvrt::CIOCompletionTarget {
public:
    Event entered, release;
    void OnCompletion(bool, DWORD, OVERLAPPED*) noexcept override { entered.Set(); release.Wait(INFINITE); }
};

class Tracked final : public mainsvrt::CIOCompletionTarget {
public:
    Tracked(Event& entered, Event& release, Event& destroyed, std::atomic<unsigned>& calls,
            std::atomic<bool>& valid, DWORD caller)
        : entered_(entered), release_(release), destroyed_(destroyed), calls_(calls), valid_(valid), caller_(caller) {}
    ~Tracked() { destroyed_.Set(); }
    void OnCompletion(bool success, DWORD kind, OVERLAPPED* overlapped) noexcept override
    {
        valid_ = success && kind == 0xF1234567u && !overlapped && GetCurrentThreadId() != caller_;
        ++calls_; entered_.Set(); release_.Wait(INFINITE);
    }
private:
    Event& entered_; Event& release_; Event& destroyed_;
    std::atomic<unsigned>& calls_; std::atomic<bool>& valid_; DWORD caller_;
};

bool Check(bool value, const char* step)
{
    if (!value) std::fprintf(stderr, "Completion timer: %s\n", step);
    return value;
}

bool OwnedPortLifetime()
{
    mainsvrt::CIOCompletionPort port;
    Event entered, release, destroyed;
    std::atomic<unsigned> calls{0}; std::atomic<bool> valid{false};
    auto target = std::make_shared<Tracked>(entered, release, destroyed, calls, valid, GetCurrentThreadId());
    std::weak_ptr<Tracked> lifetime = target;
    const bool posted = port.Open(1) && port.PostOwned(std::move(target), 0xF1234567u);
    bool passed = posted && entered.Wait() && !lifetime.expired() && !port.WaitForOwnedCompletions(0);
    release.Set();
    passed = port.WaitForOwnedCompletions(timeout) && destroyed.Wait() && lifetime.expired() &&
        calls == 1 && valid && passed;
    port.Close();
    return Check(passed, "owned fence retains executing callback and payload until release");
}

bool FailedAndUndeliveredPosts()
{
    mainsvrt::CIOCompletionPort port;
    Event entered, release, destroyed;
    std::atomic<unsigned> calls{0}; std::atomic<bool> valid{false};
    auto target = std::make_shared<Tracked>(entered, release, destroyed, calls, valid, GetCurrentThreadId());
    std::weak_ptr<Tracked> failed = target;
    bool passed = !port.PostOwned(std::move(target), 7) && failed.expired() && calls == 0 &&
        port.WaitForOwnedCompletions(0);
    auto queued = std::make_shared<Tracked>(entered, release, destroyed, calls, valid, GetCurrentThreadId());
    std::weak_ptr<Tracked> retained = queued;
    passed = port.Open(0) && port.PostOwned(std::move(queued), 7) && !retained.expired() &&
        !port.WaitForOwnedCompletions(0) && passed;
    port.Close();
    passed = retained.expired() && calls == 0 && port.WaitForOwnedCompletions(0) && passed;
    auto closed = std::make_shared<Tracked>(entered, release, destroyed, calls, valid, GetCurrentThreadId());
    std::weak_ptr<Tracked> rejected = closed;
    passed = !port.PostOwned(std::move(closed), 7) && rejected.expired() && passed;
    return Check(passed, "failed and zero-worker posts release ownership without invocation");
}

bool CloseQueuedWork()
{
    mainsvrt::CIOCompletionPort port;
    Blocker blocker;
    Event entered, released, destroyed, closeStarted, closed;
    released.Set();
    std::atomic<unsigned> calls{0}; std::atomic<bool> valid{false};
    auto target = std::make_shared<Tracked>(entered, released, destroyed, calls, valid, GetCurrentThreadId());
    std::weak_ptr<Tracked> lifetime = target;
    bool passed = port.Open(1) && port.Post(blocker, 1) && blocker.entered.Wait() &&
        port.PostOwned(std::move(target), 0xF1234567u);
    class Probe final : public mainsvrt::CIOCompletionTarget {
        void OnCompletion(bool, DWORD, OVERLAPPED*) noexcept override {}
    } probe;
    std::thread close([&] { closeStarted.Set(); port.Close(); closed.Set(); });
    passed = closeStarted.Wait() && passed;
    const auto deadline = GetTickCount64() + timeout;
    bool rejected = false;
    while (GetTickCount64() < deadline) {
        if (!port.Post(probe, 1)) { rejected = true; break; }
        SwitchToThread();
    }
    passed = rejected && !closed.Wait(0) && !lifetime.expired() && passed;
    blocker.release.Set(); close.join();
    passed = closed.Wait(0) && lifetime.expired() && calls == 1 && valid &&
        port.WaitForOwnedCompletions(0) && passed;
    return Check(passed, "close rejects submissions and drains queued owned work behind a blocked worker");
}

bool FailedTimerPost()
{
    mainsvrt::CIOCompletionPort port;
    mainsvrt::CIOWaitLoop loop(ReadTimerTick);
    timerTick = 0; std::atomic<unsigned> calls{0};
    auto payload = std::make_shared<int>(17); std::weak_ptr<int> lifetime = payload;
    mainsvrt::CIOCompletionTimer timer(port, loop, [payload, &calls](DWORD) { ++calls; });
    payload.reset();
    LoopThread runner(loop);
    bool passed = timer.Schedule(0, 1) && runner.Advance(0) &&
        port.WaitForOwnedCompletions(0) && calls == 0;
    timer.Cancel(); timer.WaitForCallbacks();
    passed = lifetime.expired() && passed;
    runner.Stop();
    return Check(passed, "failed expiry submission never executes inline or retains a posted owner");
}

bool PendingCancellation()
{
    mainsvrt::CIOCompletionPort port;
    mainsvrt::CIOWaitLoop loop(ReadTimerTick);
    timerTick = 0;
    std::atomic<unsigned> calls{0};
    auto payload = std::make_shared<int>(23); std::weak_ptr<int> lifetime = payload;
    mainsvrt::CIOCompletionTimer timer(port, loop, [payload, &calls](DWORD) { ++calls; });
    payload.reset();
    bool passed = port.Open(1) && timer.Schedule(60000, 1) && !lifetime.expired();
    LoopThread runner(loop);
    timer.Cancel(); timer.WaitForCallbacks();
    passed = lifetime.expired() && !timer.Schedule(0, 1) && runner.Advance(60000) &&
        port.WaitForOwnedCompletions(timeout) && calls == 0 && passed;
    runner.Stop(); port.Close();
    return Check(passed, "pending cancellation drops owner payload and suppresses stale expiry");
}

bool QueuedCancellation()
{
    mainsvrt::CIOCompletionPort port;
    mainsvrt::CIOWaitLoop loop(ReadTimerTick);
    Blocker blocker; timerTick = 0;
    std::atomic<unsigned> calls{0};
    auto payload = std::make_shared<int>(42); std::weak_ptr<int> lifetime = payload;
    mainsvrt::CIOCompletionTimer timer(port, loop, [payload, &calls](DWORD) { ++calls; });
    payload.reset();
    bool passed = port.Open(1) && port.Post(blocker, 1) && blocker.entered.Wait();
    LoopThread runner(loop);
    passed = timer.Schedule(0, 1) && runner.Advance(0) && !port.WaitForOwnedCompletions(0) &&
        !lifetime.expired() && passed;
    timer.Cancel(); timer.WaitForCallbacks();
    passed = lifetime.expired() && calls == 0 && passed;
    blocker.release.Set();
    passed = port.WaitForOwnedCompletions(timeout) && calls == 0 && passed;
    runner.Stop(); port.Close();
    return Check(passed, "queued cancellation releases owner while port retains safe canceled target");
}

// Keep destroyed storage inaccessible until the wait loop has crossed all due
// expiries. A stale raw-port submission faults instead of relying on heap reuse.
class GuardedPort {
public:
    GuardedPort()
    {
        storage_ = VirtualAlloc(nullptr, sizeof(mainsvrt::CIOCompletionPort), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        if (storage_) port_ = new (storage_) mainsvrt::CIOCompletionPort;
    }
    ~GuardedPort()
    {
        if (port_) port_->~CIOCompletionPort();
        if (storage_) VirtualFree(storage_, 0, MEM_RELEASE);
    }
    mainsvrt::CIOCompletionPort* Get() const { return port_; }
    bool Destroy()
    {
        if (!port_) return false;
        port_->~CIOCompletionPort(); port_ = nullptr;
        DWORD previous = 0;
        return VirtualProtect(storage_, sizeof(mainsvrt::CIOCompletionPort), PAGE_NOACCESS, &previous) != FALSE;
    }
private:
    void* storage_ = nullptr;
    mainsvrt::CIOCompletionPort* port_ = nullptr;
};

bool ExpiryCancellationTeardown()
{
    mainsvrt::CIOWaitLoop loop(ReadTimerTick);
    Event hold, entered, release;
    timerTick = 0;
    std::atomic<unsigned> calls{0};
    bool passed = loop.Register(hold.value, [&] {
        ResetEvent(hold.value); entered.Set(); release.Wait(INFINITE);
    });
    LoopThread runner(loop);
    // The first expiry is deterministically pending at port destruction. The
    // remaining iterations race a batch of ready expiries against cancellation.
    for (unsigned iteration = 0; passed && iteration != 257; ++iteration) {
        ResetEvent(entered.value); ResetEvent(release.value); hold.Set();
        passed = entered.Wait() && passed;
        GuardedPort storage;
        if (!storage.Get()) { release.Set(); passed = false; break; }
        auto timer = std::make_unique<mainsvrt::CIOCompletionTimer>(*storage.Get(), loop,
            [&calls](DWORD) { ++calls; });
        passed = storage.Get()->Open(0) && passed;
        for (unsigned index = 0; passed && index != 32; ++index) passed = timer->Schedule(0, 1);
        if (iteration) release.Set();
        timer->Cancel(); timer->WaitForCallbacks();
        passed = storage.Destroy() && passed;
        timer.reset();
        release.Set();
        // The barrier is later than every expiry in this iteration. Port pages
        // stay protected until all those closures have actually returned.
        passed = runner.Advance(static_cast<ULONGLONG>(iteration) * 2) && calls == 0 && passed;
    }
    release.Set(); runner.Stop();
    return Check(passed, "pending and racing expiry cancellation completes before guarded port teardown");
}

bool ExecutingCancellation()
{
    mainsvrt::CIOCompletionPort port;
    mainsvrt::CIOWaitLoop loop(ReadTimerTick);
    Event entered, release, cancelled, stopped;
    timerTick = 0;
    std::atomic<DWORD> worker{0};
    auto payload = std::make_shared<int>(99); std::weak_ptr<int> lifetime = payload;
    mainsvrt::CIOCompletionTimer timer(port, loop, [payload, &entered, &release, &worker](DWORD kind) {
        worker = kind == 1 ? GetCurrentThreadId() : 0; entered.Set(); release.Wait(INFINITE);
    });
    payload.reset();
    bool passed = port.Open(1) && timer.Schedule(0, 1);
    LoopThread runner(loop);
    passed = entered.Wait() && runner.Advance(10) && worker != 0 && worker != runner.Id() &&
        !port.WaitForOwnedCompletions(0) && passed;
    std::thread stop([&] { timer.Cancel(); cancelled.Set(); timer.WaitForCallbacks(); stopped.Set(); });
    passed = cancelled.Wait() && !stopped.Wait(0) && !lifetime.expired() && passed;
    release.Set(); stop.join();
    passed = stopped.Wait(0) && port.WaitForOwnedCompletions(timeout) && lifetime.expired() && passed;
    runner.Stop(); port.Close();
    return Check(passed, "blocked worker callback leaves wait loop free and stop waits outside owner locks");
}

bool RelativeRearm()
{
    mainsvrt::CIOCompletionPort port;
    mainsvrt::CIOWaitLoop loop(ReadTimerTick);
    Blocker blocker; timerTick = 0;
    std::atomic<unsigned> visits{0}; std::atomic<ULONGLONG> observed{0}; std::atomic<bool> rearmed{false};
    mainsvrt::CIOCompletionTimer* current = nullptr;
    mainsvrt::CIOCompletionTimer timer(port, loop, [&](DWORD kind) {
        observed = timerTick.load();
        if (kind == 1 && ++visits == 1) rearmed = current->Schedule(1000, 1);
    }); current = &timer;
    bool passed = port.Open(1) && port.Post(blocker, 1) && blocker.entered.Wait();
    LoopThread runner(loop);
    passed = timer.Schedule(1000, 1) && runner.Advance(1000) && visits == 0 &&
        !port.WaitForOwnedCompletions(0) && passed;
    timerTick = 1500; blocker.release.Set();
    passed = port.WaitForOwnedCompletions(timeout) && visits == 1 && observed == 1500 && rearmed && passed;
    passed = runner.Advance(1999) && port.WaitForOwnedCompletions(timeout) && visits == 1 &&
        runner.Advance(2498) && port.WaitForOwnedCompletions(timeout) && visits == 1 &&
        runner.Advance(2500) && port.WaitForOwnedCompletions(timeout) && visits == 2 && passed;
    timer.Cancel(); timer.WaitForCallbacks(); runner.Stop(); port.Close();
    return Check(passed, "delayed execution rearms relative to completion with no absolute catch-up");
}
} // namespace

bool RunCompletionTimerTests()
{
    return OwnedPortLifetime() && FailedAndUndeliveredPosts() && CloseQueuedWork() && FailedTimerPost() && PendingCancellation() &&
        QueuedCancellation() && ExpiryCancellationTeardown() && ExecutingCancellation() && RelativeRearm();
}
