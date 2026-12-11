#include "mainsvrt/world/SealEvent.h"
#include <cstdio>
#include <string>
#include <vector>

bool RunSealEventTests()
{
    using namespace mainsvrt;
    CSealEvent event;
    const auto check = [](bool ok, const char* message) {
        if (!ok) std::fprintf(stderr, "Seal event: %s\n", message);
        return ok;
    };
    if (!check(event.Advance(0) == SealEventTransition::None, "inactive event stays quiet") ||
        !check(event.Start(1000) == SealEventTransition::Started && event.State() == 1 && event.Deadline() == 101000, "start and first delay") ||
        !check(event.Advance(100999) == SealEventTransition::None, "first stage waits until deadline") ||
        !check(event.Advance(101000) == SealEventTransition::StageTwo && event.Deadline() == 241000, "second stage delay") ||
        !check(event.Advance(241000) == SealEventTransition::StageThree && event.Deadline() == 271000, "third stage delay") ||
        !check(event.Advance(271000) == SealEventTransition::StageFour && event.Deadline() == 301000, "fourth stage delay") ||
        !check(event.Advance(301000) == SealEventTransition::SpawnBoss && event.State() == 0, "final spawn request and reset")) return false;
    event.Start(0xfffffff0u);
    if (!check(event.Advance(99983u) == SealEventTransition::None &&
               event.Advance(99984u) == SealEventTransition::StageTwo, "wrapped clock deadline")) return false;

    std::vector<std::string> calls;
    std::uint32_t outer = 1, central = 0;
    const SealEventEffects effects{
        [&](bool isCentral, std::uint32_t bits, bool add) {
            auto& state = isCentral ? central : outer;
            state = add ? state | bits : state & ~bits;
            calls.push_back(isCentral ? "central" : "outer");
        },
        [&](std::uint8_t state, std::uint8_t notice) {
            calls.push_back(std::to_string(state) + "/" + std::to_string(notice));
        },
        [&] { calls.push_back("spawn"); }
    };
    CSealEvent live;
    DispatchSealEventTransition(live.Start(0), effects);
    DispatchSealEventTransition(live.Advance(100000), effects);
    if (!check(outer == 3 && central == 4, "stage2 late-entry actor states")) return false;
    DispatchSealEventTransition(live.Advance(240000), effects);
    if (!check(outer == 3 && central == 12, "stage3 late-entry actor states")) return false;
    DispatchSealEventTransition(live.Advance(270000), effects);
    DispatchSealEventTransition(live.Advance(300000), effects);
    return check(calls == std::vector<std::string>{"1/95", "outer", "central", "2/96", "central", "3/97", "4/98", "spawn"},
                 "original timed stage effect ordering and final spawn");
}
