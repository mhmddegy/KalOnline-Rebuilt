#include "mainsvrt/system/Calendar.h"

#include <windows.h>
#include <ctime>

namespace mainsvrt {
namespace {

CalendarDate LocalDate()
{
    const auto now = std::time(nullptr);
    std::tm value{};
    localtime_s(&value, &now);
    return {value.tm_year + 1900, value.tm_mon + 1, value.tm_mday,
            value.tm_hour, value.tm_min, value.tm_sec};
}

std::uint32_t Ticks() { return GetTickCount(); }

} // namespace

CCalendar::CCalendar(CalendarSources sources) : sources_(sources)
{
    if (!sources_.localDate) sources_.localDate = LocalDate;
    if (!sources_.ticks) sources_.ticks = Ticks;
}

void CCalendar::Start()
{
    date_ = sources_.localDate();
    next_ = ReadTicks();
    running_ = true;
}

void CCalendar::Stop() noexcept { running_ = false; }
std::uint32_t CCalendar::ReadTicks() const { return sources_.ticks(); }
std::uint32_t CCalendar::Delay(std::uint32_t sampledTick) const noexcept { return next_ - sampledTick; }

void CCalendar::AdvanceDay()
{
    static constexpr int monthDays[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    // Preserve the original 0x40A990 predicate, including its February defect.
    const bool extraDay = date_.month == 2 &&
        (date_.year % 400 != 0 || (date_.year % 100 == 0 && date_.year % 4 != 0));
    const auto days = extraDay ? 29 : monthDays[date_.month];
    if (++date_.day > days) {
        date_.day = 1;
        if (++date_.month > 12) {
            date_.month = 1;
            ++date_.year;
        }
    }
}

void CCalendar::Advance(std::uint32_t now, std::uint32_t system, std::uint32_t events,
                        const Observer& observer)
{
    while (running_ && now >= next_) {
        next_ += 1000;
        ++date_.second;
        if ((!(system & 2) || (system & 0x2000)) && date_.second % 30 == 0)
            observer(Event::Keepalive);
        observer(Event::Second);
        if (date_.second < 60) continue;
        date_.second = 0;
        ++date_.minute;
        observer(Event::Minute);
        if ((system & 2) && (events & 0x40) && date_.minute % 10 == 0)
            observer(Event::WorldEvent);
        if (date_.minute < 60) continue;
        date_.minute = 0;
        ++date_.hour;
        observer(Event::Census);
        if (!(system & 2) && (events & 0x40) &&
            (date_.hour == 1 || date_.hour == 12 || date_.hour == 20))
            observer(Event::WorldEvent);
        if (date_.hour >= 24) {
            date_.hour = 0;
            AdvanceDay();
        }
    }
}

} // namespace mainsvrt
