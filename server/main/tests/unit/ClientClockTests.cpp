#include "mainsvrt/net/ClientClock.h"

#include <cstdint>

bool RunClientClockTests()
{
    using mainsvrt::ClientClockAction;
    using mainsvrt::CorrectClientClock;

    struct ClockCase {
        std::int32_t difference;
        std::int32_t correction;
        ClientClockAction action;
    };
    const ClockCase cases[] = {
        {-30001, -20001, ClientClockAction::Report},
        {-30000, -20000, ClientClockAction::Continue},
        {-10001, -1, ClientClockAction::Continue},
        {-10000, 0, ClientClockAction::Continue},
        {0, 0, ClientClockAction::Continue},
        {10000, 0, ClientClockAction::Continue},
        {10001, 1000, ClientClockAction::Continue},
        {30000, 1000, ClientClockAction::Continue},
        {30001, 0, ClientClockAction::Retire}
    };

    // The client clock can wrap independently of the server clock.
    constexpr std::uint32_t serverTick = 0xffffff00u;
    constexpr std::uint32_t initialOffset = 1024;
    for (const auto& test : cases) {
        auto offset = initialOffset;
        const auto tick = serverTick + offset + static_cast<std::uint32_t>(test.difference);
        const auto observed = CorrectClientClock(tick, serverTick, offset);
        if (observed.difference != test.difference || observed.action != test.action ||
            offset != initialOffset + static_cast<std::uint32_t>(test.correction)) {
            return false;
        }
    }
    return true;
}
