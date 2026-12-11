#include "mainsvrt/world/SkillDefinitions.h"

#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/world/KnightPhysicalPassive.h"
#include "mainsvrt/world/ArcherPhysicalPassive.h"

#include <algorithm>
#include <iterator>

namespace mainsvrt {
namespace {

constexpr int monsterSkillCount = 41;
constexpr int firstTransformSkill = 64;
constexpr int lastTransformSkill = 72;

struct IndexRange {
    int first;
    int last;
};

// These keys use the original generic gate and the no-op passive for that action.
constexpr IndexRange classZeroLearn[] = {{0, 1}, {3, 5}, {7, 10}, {13, 29}, {31, 35}, {62, 62}, {80, 81}};
constexpr IndexRange classOneLearn[] = {{0, 5}, {8, 10}, {15, 29}, {31, 62}, {80, 81}};
constexpr IndexRange classTwoLearn[] = {
    {0, 1}, {3, 4}, {6, 7}, {9, 10}, {13, 19}, {21, 29}, {31, 31}, {33, 45}, {62, 62}, {80, 81}
};

constexpr IndexRange classZeroUpgrade[] = {
    {0, 1}, {3, 5}, {7, 10}, {13, 13}, {15, 15}, {20, 20}, {35, 35}, {62, 62}, {80, 81}
};
constexpr IndexRange classOneUpgrade[] = {
    {0, 5}, {8, 10}, {15, 29}, {34, 34}, {41, 41}, {43, 45}, {47, 48}, {59, 59}, {62, 62}, {80, 81}
};
constexpr IndexRange classTwoUpgrade[] = {
    {0, 1}, {3, 4}, {6, 6}, {9, 10}, {13, 15}, {62, 62}, {80, 81}
};
constexpr IndexRange classOneLevel64Upgrade[] = {{46, 46}, {50, 51}};
constexpr IndexRange classTwoLevel64Upgrade[] = {{24, 26}, {38, 39}};
constexpr IndexRange classTwoLevel65Upgrade[] = {{28, 29}, {34, 34}};

template<std::size_t count>
bool Includes(const IndexRange (&ranges)[count], int index)
{
    return std::any_of(std::begin(ranges), std::end(ranges), [index](const IndexRange& range) {
        return index >= range.first && index <= range.last;
    });
}

bool HasGenericProgression(int characterClass, int index, bool upgrade)
{
    switch (characterClass) {
    case 0: return upgrade ? Includes(classZeroUpgrade, index) : Includes(classZeroLearn, index);
    case 1: return upgrade ? Includes(classOneUpgrade, index) : Includes(classOneLearn, index);
    case 2: return upgrade ? Includes(classTwoUpgrade, index) : Includes(classTwoLearn, index);
    default: return false;
    }
}

bool HasPrototype(int characterClass, int index)
{
    if (index < 0) {
        return false;
    }
    const bool sharedPlayerSkill = index == 62 || index == 80 || index == 81;
    switch (characterClass) {
    case -2:
        return index < monsterSkillCount;
    case -1:
        return index >= firstTransformSkill && index <= lastTransformSkill;
    case 0:
        return index <= 36 || sharedPlayerSkill;
    case 1:
        return index <= 5 || (index >= 8 && index <= 61) || sharedPlayerSkill;
    case 2:
        return index <= 45 || sharedPlayerSkill;
    default:
        return false;
    }
}

} // namespace

CSkillDefinitions::Registration CSkillDefinitions::Register(int characterClass, int index, const Definition& definition)
{
    if (characterClass < -2 || characterClass > 2) {
        return Registration::InvalidClass;
    }
    if (characterClass == -2 && (index < 0 || index >= monsterSkillCount)) {
        return Registration::InvalidMonsterIndex;
    }
    if (!HasPrototype(characterClass, index)) {
        return Registration::MissingPrototype;
    }
    entries_[{characterClass, index}] = definition;
    return Registration::Accepted;
}

const CSkillDefinitions::Definition* CSkillDefinitions::Find(int characterClass, int index) const
{
    static constexpr Definition defaultDefinition{};
    const auto found = entries_.find({characterClass, index});
    if (found != entries_.end()) {
        return &found->second;
    }
    return HasPrototype(characterClass, index) ? &defaultDefinition : nullptr;
}

CSkillDefinitions::Progression CSkillDefinitions::ProgressionFor(int characterClass, int index, bool upgrade)
{
    if (characterClass < 0 || characterClass > 2) {
        return Progression::Unsupported;
    }
    if (index == protocol::passive_skill::resting) {
        return upgrade ? Progression::Resting : Progression::Generic;
    }
    if (index == protocol::passive_skill::reinforceVitality) {
        return Progression::ReinforceVitality;
    }
    if (characterClass == 0 && index == knight_skill::physicalPassive) {
        return Progression::Generic;
    }
    if (characterClass == 2 && index == archer_skill::physicalPassive) return Progression::Generic;
    if (characterClass == 2 && index == archer_skill::concentration) return Progression::Generic;
    if (characterClass == 0 && index == 6) {
        return upgrade ? Progression::KnightBlocking : Progression::Generic;
    }
    if ((characterClass == 0 || characterClass == 2) && index == 12) {
        return upgrade ? Progression::FatalPassive : Progression::Generic;
    }
    if (characterClass == 2 && index == 8) {
        return Progression::Generic;
    }
    if (characterClass == 2 && index == 20) {
        return upgrade ? Progression::ArcherBlocking : Progression::Generic;
    }
    //4865C0: fire timing is derived from the final learned rank; no property notice.
    if (characterClass == 1 && index == 14) return Progression::Generic;
    if(upgrade&&characterClass==0&&index==14)return Progression::KnightLevel53And62;
    if(upgrade&&characterClass==0&&index==18)return Progression::KnightLevel56And62And70;
    if(upgrade&&characterClass==2&&index==7)return Progression::ArcherLevel35To50;
    if (HasGenericProgression(characterClass, index, upgrade)) {
        return Progression::Generic;
    }
    if (!upgrade) {
        return Progression::Unsupported;
    }
    if ((characterClass == 1 && Includes(classOneLevel64Upgrade, index)) ||
        (characterClass == 2 && Includes(classTwoLevel64Upgrade, index))) {
        return Progression::RankOneAtLevel64;
    }
    if ((characterClass == 1 && index == 52) ||
        (characterClass == 2 && Includes(classTwoLevel65Upgrade, index))) {
        return Progression::RankOneAtLevel65;
    }
    return Progression::Unsupported;
}

bool CSkillDefinitions::MeetsFatalPassiveUpgradeLevel(int level, int currentRank)
{
    if (currentRank >= 1 && currentRank < 5) return level > currentRank + 9;
    if (currentRank >= 5 && currentRank < 10) return level > currentRank + 28;
    if (currentRank >= 10 && currentRank < 15) return level > currentRank + 36;
    return false;
}

bool CSkillDefinitions::SpendsPoint(int characterClass, int index, std::uint32_t specialty, int resultingRank)
{
    constexpr int rest = 11;
    if (index == rest) {
        return false;
    }
    if (specialty > 3) {
        if (index == protocol::passive_skill::reinforceVitality) {
            return false;
        }
        if (specialty & 8) {
            if (characterClass == 0) {
                return index != 14 && index != 18 && index != 35;
            }
            if (characterClass == 1) {
                return index != 61;
            }
        }
        return true;
    }
    switch (characterClass) {
    case 0:
        return index != 15 && (resultingRank != 1 || (index != 4 && index != 6 && index != 14));
    case 1:
        return index != 5 && (index < 17 || index > 21);
    case 2:
        return index != 7 && index != 15;
    default:
        return true;
    }
}

} // namespace mainsvrt
