#include "mainsvrt/world/KnightPhysicalPassive.h"

#include "mainsvrt/world/CharacterProfile.h"

namespace mainsvrt {

KnightPhysicalPassiveBonus LearnedKnightPhysicalBonus(const CharacterProfile& profile)
{
    if (profile.characterClass != 0) {
        return {};
    }
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, knight_skill::physicalPassive);
    if (slot == profile.skills.size()) {
        return {};
    }
    const int halfRank = profile.skills[slot].level / 2;
    return {halfRank, halfRank + 1};
}

} // namespace mainsvrt
