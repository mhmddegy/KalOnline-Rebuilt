#include "mainsvrt/world/ArcherPhysicalPassive.h"
#include "mainsvrt/world/CharacterProfile.h"

namespace mainsvrt {
ArcherPhysicalPassiveBonus LearnedArcherPhysicalBonus(const CharacterProfile& profile)
{
    if (profile.characterClass != 2) return {};
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, archer_skill::physicalPassive);
    if (slot == profile.skills.size()) return {};
    const int rank = profile.skills[slot].level;
    return {rank / 2, rank};
}
} // namespace mainsvrt
