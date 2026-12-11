#include "mainsvrt/system/Calendar.h"
#include "mainsvrt/world/GuildRegistry.h"

#include <cstdio>
#include <vector>

namespace {
std::uint32_t Ticks() { return 1000; }
mainsvrt::CalendarDate Date() { return {2026, 12, 1, 12, 0, 58}; }
bool Check(bool value, const char* description)
{
    if (!value) std::fprintf(stderr, "Guild calendar: %s\n", description);
    return value;
}
}

bool RunGuildCalendarTests()
{
    using namespace mainsvrt;
    GuildSnapshot snapshot;
    snapshot.id=1;
    snapshot.name="Guild";
    GuildMemberSnapshot member;
    member.playerId=1;
    member.name="Member";
    snapshot.members.push_back(member);
    GuildRegistry registry;
    if (registry.Install(snapshot).status!=GuildInstallStatus::Installed ||
        registry.Associate(1,1,101,2).status!=GuildAssociationStatus::Associated ||
        !registry.Leave(1,1,101,1000).left) return false;
    if (!Check(registry.IdleDeadline(1)==601000, "last departure seeds ten-minute idle deadline")) return false;

    CCalendar calendar({Date,Ticks});
    calendar.Start();
    std::vector<std::uint32_t> sweeps;
    const auto advance = [&](std::uint32_t sampledTick) {
        calendar.Advance(sampledTick,0,0,[&](CCalendar::Event event) {
            if (event==CCalendar::Event::Minute) {
                sweeps.push_back(sampledTick);
                registry.Expire(sampledTick);
            }
        });
    };
    advance(2000);
    if (!Check(calendar.Date().second==0 && sweeps==std::vector<std::uint32_t>{2000} &&
        registry.Contains(1) && calendar.Delay(2000)==1000,
        "initial deadline catches up two seconds across seeded minute")) return false;
    advance(601000);
    if (!Check(sweeps.size()==10 && calendar.Date().second==59 && registry.Contains(1),
        "delayed minute sweeps retain cache at exact deadline")) return false;
    for (std::size_t i=1;i<sweeps.size();++i)
        if (!Check(sweeps[i]==601000,"catch-up sweeps share one sampled DWORD")) return false;
    advance(602000);
    if (!Check(sweeps.size()==11 && sweeps.back()==602000 && !registry.Contains(1),
        "next minute expires inactive cache strictly after deadline")) return false;
    calendar.Stop();
    advance(900000);
    return Check(sweeps.size()==11 && calendar.Date().second==0 && !calendar.Running(),
        "stopped clock emits no further sweep");
}
