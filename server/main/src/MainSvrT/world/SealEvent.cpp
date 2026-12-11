#include "mainsvrt/world/SealEvent.h"

namespace mainsvrt {

void DispatchSealEventTransition(SealEventTransition transition, const SealEventEffects& effects)
{
    switch (transition) {
    case SealEventTransition::Started: effects.map(1, 95); break;
    case SealEventTransition::StageTwo:
        effects.actors(false, 2, true);
        effects.actors(true, 4, true);
        effects.map(2, 96);
        break;
    case SealEventTransition::StageThree:
        effects.actors(true, 8, true);
        effects.map(3, 97);
        break;
    case SealEventTransition::StageFour: effects.map(4, 98); break;
    case SealEventTransition::SpawnBoss: effects.spawn(); break;
    default: break;
    }
}

SealEventTransition CSealEvent::Start(std::uint32_t now) noexcept
{
    state_ = 1;
    deadline_ = now + 100000u;
    return SealEventTransition::Started;
}

SealEventTransition CSealEvent::Advance(std::uint32_t now) noexcept
{
    if (!state_ || static_cast<std::int32_t>(now - deadline_) < 0) return SealEventTransition::None;
    switch (state_) {
    case 1: state_ = 2; deadline_ = now + 140000u; return SealEventTransition::StageTwo;
    case 2: state_ = 3; deadline_ = now + 30000u; return SealEventTransition::StageThree;
    case 3: state_ = 4; deadline_ = now + 30000u; return SealEventTransition::StageFour;
    default: Reset(); return SealEventTransition::SpawnBoss;
    }
}

} // namespace mainsvrt
