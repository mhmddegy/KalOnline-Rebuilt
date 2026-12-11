#pragma once

#include <cstdint>

namespace mainsvrt {

struct CharacterProfile;

namespace knight_skill {
constexpr std::uint8_t physicalPassive = 2;
}

struct KnightPhysicalPassiveBonus {
    int hit = 0;
    int attack = 0;
};

// Original4814F0 applies the final registered slot, including a present rank0.
KnightPhysicalPassiveBonus LearnedKnightPhysicalBonus(const CharacterProfile& profile);

} // namespace mainsvrt
