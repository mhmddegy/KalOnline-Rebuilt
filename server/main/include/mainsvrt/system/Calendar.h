#pragma once

#include <cstdint>
#include <functional>

namespace mainsvrt {

struct CalendarDate {
    int year = 0;
    int month = 1;
    int day = 1;
    int hour = 0;
    int minute = 0;
    int second = 0;
};

// Independent of the combat clock. Both providers use the system clock in production.
struct CalendarSources {
    CalendarDate (*localDate)() = nullptr;
    std::uint32_t (*ticks)() = nullptr;
};

class CCalendar {
public:
    enum class Event { Keepalive, Second, Minute, Census, WorldEvent };
    using Observer = std::function<void(Event)>;

    explicit CCalendar(CalendarSources sources = {});
    void Start();
    void Stop() noexcept;
    void Advance(std::uint32_t now, std::uint32_t system, std::uint32_t events, const Observer& observer);
    std::uint32_t ReadTicks() const;
    std::uint32_t Delay(std::uint32_t sampledTick) const noexcept;
    const CalendarDate& Date() const noexcept { return date_; }
    bool Running() const noexcept { return running_; }

private:
    void AdvanceDay();
    CalendarSources sources_;
    CalendarDate date_;
    std::uint32_t next_ = 0;
    bool running_ = false;
};

} // namespace mainsvrt
