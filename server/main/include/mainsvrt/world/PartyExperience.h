#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {

struct PartyExperienceMember {
    int level = 0;
    bool eligible = false;
    std::uint64_t magicState = 0;
};

struct PartyExperienceDistribution {
    std::array<std::int32_t, 6> shares{};
    std::array<std::int32_t, 6> awards{};
    std::int32_t total = 0; // Sum before Event/magic/System bonuses, for monster ownership.
};

struct MonsterExperienceOwner {
    enum class Kind { None, Player, Party };
    Kind kind = Kind::None;
    std::uint64_t id = 0;
};

bool IsInPartyMonsterRange(std::uint32_t playerX, std::uint32_t playerY,
                           std::uint32_t monsterX, std::uint32_t monsterY) noexcept;
std::int32_t MonsterExperienceShare(int configuredExperience, std::uint32_t contribution,
                                   std::uint32_t totalDamage) noexcept;
std::int32_t AdjustPartyMonsterExperience(std::int32_t share, int monsterLevel, int maximumLevel) noexcept;
PartyExperienceDistribution DistributePartyExperience(std::int32_t adjustedShare, int maximumLevel,
    const PartyExperienceMember* members, std::size_t count, bool doubleFromEvent) noexcept;

} // namespace mainsvrt
