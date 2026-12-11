#include "mainsvrt/world/PlayerBlocking.h"

#include "mainsvrt/world/CharacterExperience.h"
#include "mainsvrt/world/CharacterProfile.h"

namespace mainsvrt {
namespace {
int Add(int left, int right)
{
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(left) + static_cast<std::uint32_t>(right));
}
int RankContribution(const CharacterProfile& profile, std::uint8_t index, int addition)
{
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, index);
    return slot == profile.skills.size() ? 0 : Add(profile.skills[slot].level,addition);
}
} // namespace

int LearnedBlockingContribution(const CharacterProfile& profile)
{
    if (profile.characterClass == 0) {
        return RankContribution(profile, 6, 0);
    }
    if (profile.characterClass == 2) {
        return Add(RankContribution(profile,8,7),RankContribution(profile,20,0));
    }
    return 0;
}

bool MeetsKnightBlockingUpgradeLevel(int level, int rank)
{
    if (rank < 1 || rank >= 15) {
        return false;
    }
    const int offset = rank <= 2 ? 29 : rank <= 5 ? 31 : rank <= 8 ? 33 : rank <= 11 ? 35 : 37;
    return level > rank + offset;
}

bool MeetsArcherBlockingUpgradeLevel(int level, int rank)
{
    return (rank == 1 && level >= 62) || (rank == 2 && level >= 68);
}

bool ResolvePlayerBlocking(const PlayerBlockingInput& input, const std::function<std::uint32_t()>& random)
{
    if (!input.statistic || input.characterClass == 1 || input.defenderLevel < 1 || input.defenderLevel > 100) {
        return false;
    }
    if (input.characterClass == 0 && !input.shield &&
        !((input.specialty & 4) && input.twoHanded && input.skill20Present)) {
        return false;
    }
    if ((input.characterClass != 0 && input.characterClass != 2) || input.attacker == BlockingAttacker::Other) {
        return false;
    }
    int threshold = input.statistic;
    bool strict = false;
    if (input.attacker == BlockingAttacker::Monster) {
        constexpr int knightBonus[] = {30, 21, 15, 12, 9, 5, 1};
        constexpr int archerBonus[] = {42, 26, 17, 14, 11, 6, 2};
        const auto category = MonsterLevelCategory(input.attackerLevel, input.defenderLevel);
        if (input.characterClass == 0 && input.attackType == 1) {
            threshold = Add(threshold, 3);
            if (input.twoHanded) {
                threshold /= 3;
            }
        }
        threshold = Add(threshold, input.characterClass == 0 ? knightBonus[category] : archerBonus[category]);
    } else if (input.characterClass == 0) {
        threshold = Add(threshold, input.defenderLevel / 3);
        strict = true;
    }
    const auto roll = static_cast<int>(random() % 100u) + 1;
    return strict ? threshold > roll : threshold >= roll;
}

PlayerBlockingInput MonsterBlockingInput(const CharacterProfile& profile, int attackerLevel, int attackType)
{
    return {profile.blocking, profile.characterClass, profile.properties.level, attackerLevel,
            profile.properties.specialty, profile.armor.itemIds[1] != 0, profile.weapon.twoHandedItemId != 0,
            protocol::FindPersistedSkillSlot(profile.skills, 20) != profile.skills.size(), BlockingAttacker::Monster, attackType};
}

} // namespace mainsvrt
