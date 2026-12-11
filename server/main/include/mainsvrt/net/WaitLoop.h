#pragma once

#include <windows.h>

#include <functional>
#include <mutex>
#include <vector>

namespace mainsvrt {

class CIOWaitLoop {
public:
    using Callback = std::function<void()>;
    using TickSource = ULONGLONG (*)();

    explicit CIOWaitLoop(TickSource tickSource = nullptr);
    CIOWaitLoop(const CIOWaitLoop&) = delete;
    CIOWaitLoop& operator=(const CIOWaitLoop&) = delete;
    ~CIOWaitLoop();

    // Owners keep registered handles open until Run returns.
    bool Register(HANDLE event, Callback callback);
    bool Schedule(DWORD delay, Callback callback);
    void Run();
    void Stop();

private:
    struct Registration {
        HANDLE event;
        Callback callback;
    };
    struct Timer {
        ULONGLONG deadline;
        Callback callback;

        bool operator<(const Timer& other) const noexcept { return deadline > other.deadline; }
    };

    HANDLE wake_;
    TickSource tickSource_;
    std::mutex mutex_;
    std::vector<Registration> registrations_;
    std::vector<Timer> timers_;
    bool stopping_ = false;
};

} // namespace mainsvrt
