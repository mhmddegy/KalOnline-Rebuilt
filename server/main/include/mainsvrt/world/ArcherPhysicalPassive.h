#pragma once
#include <cstdint>

namespace mainsvrt {
struct CharacterProfile;
namespace archer_skill {
constexpr std::uint8_t physicalPassive = 2;
constexpr std::uint8_t concentration = 5;
}
struct ArcherPhysicalPassiveBonus {
    int minimumAttack = 0;
    int maximumAttack = 0;
};
// Original481630 uses the final registered class2/index2 slot, including present rank0.
ArcherPhysicalPassiveBonus LearnedArcherPhysicalBonus(const CharacterProfile& profile);
} // namespace mainsvrt
