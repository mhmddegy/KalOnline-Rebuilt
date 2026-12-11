#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <utility>

namespace mainsvrt {

class CSkillDefinitions {
public:
    struct Definition {
        int minimumLevel = 0;
        std::uint32_t specialtyMask = 0;
        int prerequisiteIndex = 0;
        int prerequisiteRank = 0;
        int maximumRank = 0;
        int mpCost = 0;
        std::array<int, 3> delay{};
        std::int32_t redistribute = 0; // Original skill+20; distinct from MP+24.
        std::int32_t rageCost = 0;
        std::int32_t transformationSpecies = 0; // Value1: cocoon species, monster summon index, or shield absorption.
        std::int32_t lastTime = 0;
        std::uint32_t packedValue2 = 0; // Original value2 packs successive low bytes.
    };

    enum class Registration { Accepted, MissingPrototype, InvalidClass, InvalidMonsterIndex };
    enum class Progression { Unsupported, Generic, ReinforceVitality, RankOneAtLevel64, RankOneAtLevel65, KnightBlocking, ArcherBlocking, FatalPassive, Resting, KnightLevel53And62, KnightLevel56And62And70, ArcherLevel35To50 };

    Registration Register(int characterClass, int index, const Definition& definition);
    const Definition* Find(int characterClass, int index) const;
    static Progression ProgressionFor(int characterClass, int index, bool upgrade);
    static bool MeetsFatalPassiveUpgradeLevel(int level, int currentRank);
    static bool SpendsPoint(int characterClass, int index, std::uint32_t specialty, int resultingRank);

private:
    std::map<std::pair<int, int>, Definition> entries_;
};

} // namespace mainsvrt
