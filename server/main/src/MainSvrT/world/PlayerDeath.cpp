#include "mainsvrt/world/PlayerDeath.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/CharacterExperience.h"
#include <algorithm>

namespace mainsvrt {
PaidDeathBuffPlan PlanPaidDeathBuffPurchase(std::uint8_t level, std::uint8_t selection, std::uint8_t hours) noexcept
{
    if (level < 6 || selection > 1 || (hours != 1 && hours != 3 && hours != 5)) return {};
    auto fee = static_cast<std::uint32_t>(hours) * ((selection == 0 ? 11u : 6u) * level * level / 2);
    if (hours == 3) fee = fee * 9 / 10;
    else if (hours == 5) fee = fee * 8 / 10;
    return {fee,3600u * hours};
}

void ApplyPaidDeathBuffs(CharacterProfile& profile, bool countDeath) noexcept
{
    if (countDeath && !(profile.extendedMagicState & protocol::deathCountProtectionMask))
        ++profile.properties.killed;
    if (profile.extendedMagicState & protocol::deathExperienceProtectionMask)
        profile.transientState |= character_transient_state::reducedRevivalLoss;
}

RevivalPenalty PlayerRevivalPenalty(CharacterProfile& profile, std::uint32_t terrain)
{
    using namespace character_transient_state;
    auto& flags = profile.transientState;
    if (profile.properties.level <= 5) return {};
    if (flags & noRevivalLoss) {
        flags &= ~noRevivalLoss;
        return {};
    }
    if (terrain & 0x100000u) return {};
    const auto cost = ExperienceForNextLevel(profile.properties.level);
    const auto percent = 2 + (std::min)(profile.properties.killed, std::uint32_t{20}) / 5;
    auto loss = cost * percent / 100;
    if (flags & reducedRevivalLoss) { loss /= 2; flags &= ~reducedRevivalLoss; }
    if (flags & killedPlayerKiller) { loss /= 2; flags &= ~killedPlayerKiller; }
    else if (flags & killedByPlayerKiller) { loss /= 10; flags &= ~killedByPlayerKiller; }
    return {true, loss};
}
} // namespace mainsvrt
