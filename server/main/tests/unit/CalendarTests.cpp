#include "mainsvrt/system/Calendar.h"
#include "mainsvrt/system/PopulationCensus.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/protocol/PopulationStatistics.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <string>
#include <vector>

namespace {

using Calendar = mainsvrt::CCalendar;
using Event = Calendar::Event;
mainsvrt::CalendarDate sample;
std::uint32_t tick;
mainsvrt::CalendarDate ReadDate() { return sample; }
std::uint32_t ReadTick() { return tick; }

bool Check(bool condition, const char* what)
{
    if (!condition) std::fprintf(stderr, "FAIL calendar/census: %s\n", what);
    return condition;
}

bool TestCalendar()
{
    Calendar calendar({ReadDate, ReadTick});
    sample = {2026,11,28,17,59,58};
    tick = 10000;
    calendar.Start();
    std::vector<Event> events;
    const auto observe = [&](Event event) { events.push_back(event); };
    calendar.Advance(9999, 0, 0, observe);
    if (!Check(events.empty(), "before calendar origin")) return false;
    calendar.Advance(11000, 0, 0, observe);
    if (!Check(events == std::vector<Event>{Event::Second,Event::Keepalive,Event::Second,Event::Minute,Event::Census} &&
               calendar.Date().hour == 18 && calendar.Date().minute == 0 && calendar.Date().second == 0 &&
               calendar.Delay(11000) == 1000, "first scheduled callback counts two steps and orders keepalive first")) return false;
    events.clear();
    calendar.Advance(11999, 0, 0, observe);
    if (!Check(events.empty(), "strict retained second deadline")) return false;
    calendar.Advance(12000, 0, 0, observe);
    if (!Check(events == std::vector<Event>{Event::Second}, "second deadline equality")) return false;
    events.clear();
    calendar.Advance(7211000, 2, 0, observe);
    if (!Check(std::count(events.begin(), events.end(), Event::Census) == 2 &&
               std::count(events.begin(), events.end(), Event::Keepalive) == 0 && calendar.Date().hour == 20,
               "two missed hours catch up while System2 suppresses keepalive only")) return false;
    calendar.Stop();
    events.clear();
    calendar.Advance(9000000, 0, 0, observe);
    if (!Check(events.empty(), "stop suppresses all calendar work")) return false;

    for (const auto year : {2026,2028,2000,2100,2400}) {
        sample = {year,2,28,23,59,59}; tick = 1000; calendar.Start();
        events.clear();
        int hourAtCensus = 0;
        calendar.Advance(1000, 0, 0, [&](Event event) {
            if (event == Event::Census) hourAtCensus = calendar.Date().hour;
        });
        const bool leap = year % 400 != 0;
        if (!Check(hourAtCensus == 24 && calendar.Date().month == (leap ? 2 : 3) &&
                   calendar.Date().day == (leap ? 29 : 1), "original February defect and census-before-midnight ordering")) return false;
    }
    sample = {2026,12,31,23,59,59}; tick = 0; calendar.Start();
    calendar.Advance(0, 0, 0, [](Event) {});
    if (!Check(calendar.Date().year == 2027 && calendar.Date().month == 1 && calendar.Date().day == 1,
               "year rollover")) return false;
    sample = {2026,11,28,17,59,59}; tick = 0xffffff00; calendar.Start();
    events.clear(); calendar.Advance(0x50, 0, 0, observe);
    if (!Check(events.empty(), "original unsigned compare stalls across wrapped clock")) return false;
    sample = {2026,11,28,17,59,59}; tick = 1000; calendar.Start();
    events.clear(); calendar.Advance(1000, 0x2002, 0, observe);
    return Check(events.front() == Event::Keepalive && events.back() == Event::Census,
                 "security mask restores keepalive without gating census");
}

bool TestCensus()
{
    mainsvrt::PopulationCensus census;
    struct Player { int level; unsigned characterClass; std::uint32_t state; };
    for (const Player player : {Player{1,0,0}, {10,1,16}, {11,2,32}, {20,0,48}, {21,1,0},
                                {90,2,0}, {91,0,0}, {100,1,48}, {101,2,48}})
        census.Add(player.level, player.characterClass, player.state);
    using Row = mainsvrt::PopulationCensus::Row;
    if (!Check(census.Totals() == Row{3,3,2,8,3,3} && census.Band(0) == Row{1,1,0,2,0,1} &&
               census.Band(1) == Row{1,0,1,2,2,1} && census.Band(9) == Row{1,1,0,2,1,1},
               "level bands, classes, independent flags and level101 exclusion")) return false;
    const auto packet = mainsvrt::protocol::EncodePopulationStatistics(census.Totals(), -7);
    const std::array<std::uint8_t,31> expected{{31,0,74,3,0,0,0,3,0,0,0,2,0,0,0,8,0,0,0,3,0,0,0,3,0,0,0,249,255,255,255}};
    if (!Check(packet == expected, "literal seven-DWORD negative-currency packet")) return false;
    if (!CreateDirectoryA("Log", nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return Check(false, "create the census fixture log directory");
    const auto attributes = GetFileAttributesA("Log");
    if (!Check(attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY),
               "census fixture Log is a directory")) return false;
    mainsvrt::CLog log;
    unsigned reads = 0;
    mainsvrt::protocol::PopulationStatisticsPacket published{};
    mainsvrt::PublishPopulationCensus(census, log, [&] { return ++reads == 1 ? -7 : -6; },
        [&](const Row& totals, std::int32_t currency) { published = mainsvrt::protocol::EncodePopulationStatistics(totals, currency); });
    log.Flush();
    if (!Check(reads == 2 && mainsvrt::protocol::ReadU32(published.data() + 27) == 0xfffffffau,
               "log and packet observe currency independently without reset")) return false;
    const auto now = std::time(nullptr); std::tm local{}; localtime_s(&local, &now);
    char path[80]{};
    std::snprintf(path,sizeof path,"Log/%02d%02d%02d.log",local.tm_year % 100,local.tm_mon+1,local.tm_mday);
    std::ifstream file(path); std::string line; std::vector<std::string> reports;
    while (std::getline(file,line)) {
        const auto start = line.find("##"); const auto flags = line.find("@@"); const auto currency = line.find("$$Currency");
        const auto index = std::min(start,std::min(flags,currency));
        if (index != std::string::npos) { auto text = line.substr(index); if (!text.empty() && text.back() == '\r') text.pop_back(); reports.push_back(text); }
    }
    return Check(reports.size() >= 23 && reports[reports.size()-23] == "##01 ~ 10 : 1 1 0 : 2" &&
                 reports[reports.size()-3] == "##Total Sum : 3 3 2 : 8" &&
                 reports[reports.size()-2] == "@@Total Sum : 3 3" && reports.back() == "$$Currency Increment : -7",
                 "all23 Normal report lines including signed currency");
}

} // namespace

bool RunCalendarTests()
{
    const bool passed = TestCalendar() && TestCensus();
    if (passed) std::puts("PASS calendar boundaries, census buckets, logs and DB74 encoding");
    return passed;
}
