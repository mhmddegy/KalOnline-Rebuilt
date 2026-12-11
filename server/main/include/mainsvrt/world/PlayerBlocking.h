#pragma once

#include <cstdint>
#include <functional>

namespace mainsvrt {

struct CharacterProfile;
enum class BlockingAttacker { Monster, Player, Other };
struct PlayerBlockingInput {
    int statistic;
    int characterClass;
    int defenderLevel;
    int attackerLevel;
    std::uint32_t specialty;
    bool shield;
    bool twoHanded;
    bool skill20Present;
    BlockingAttacker attacker;
    int attackType;
};

// Original +0x108 passive contributions, qualified by class and effective last slot.
int LearnedBlockingContribution(const CharacterProfile& profile);
bool MeetsKnightBlockingUpgradeLevel(int level, int currentRank);
bool MeetsArcherBlockingUpgradeLevel(int level, int currentRank);
// Zero statistic and ineligible actors consume no random values.
bool ResolvePlayerBlocking(const PlayerBlockingInput& input, const std::function<std::uint32_t()>& random);
PlayerBlockingInput MonsterBlockingInput(const CharacterProfile& profile, int attackerLevel, int attackType);

} // namespace mainsvrt
