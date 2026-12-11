#pragma once

#include <cstdint>

namespace mainsvrt {
namespace character_state {
constexpr std::uint32_t knockedOut = 0x2;
constexpr std::uint32_t resting = 0x4;
constexpr std::uint32_t revivalPending = 0x8;
constexpr std::uint32_t privateShop = 0x10;
constexpr std::uint32_t fishTrap = 0x20;
constexpr std::uint32_t cooking = 0x40;
constexpr std::uint32_t pairedPvp = 0x80;
constexpr std::uint32_t questControl = 0x100;
constexpr std::uint32_t playerKilling = 0x100;
constexpr std::uint32_t transformed = 0x200;
constexpr std::uint32_t skillBlocked = transformed;
constexpr std::uint32_t clientStateFlag = 0x800;
constexpr std::uint32_t portal = 0x1000;
constexpr std::uint32_t entryProtection = 0x2000;
constexpr std::uint32_t cannotAttack = 0x23;
constexpr std::uint32_t movementCorrection = 0x26;
}

// The parser ORs whole DWORD arguments before either evaluator narrows its fields.
inline std::uint32_t PackQuestGeneralState(std::int32_t bit, std::int32_t enabled) noexcept
{
    return (static_cast<std::uint32_t>(bit) << 16) | static_cast<std::uint32_t>(enabled);
}
inline std::uint32_t QuestGeneralStateMask(std::uint32_t packed) noexcept
{
    return std::uint32_t{1} << ((packed >> 16) & 31u);
}
inline bool QuestGeneralStateEnabled(std::uint32_t packed) noexcept
{
    return static_cast<std::uint16_t>(packed) != 0;
}
inline std::uint32_t FishTrapInterval(std::uint64_t extendedMagicState) noexcept
{
    return extendedMagicState & 9u ? 300000u : 600000u;
}
inline std::uint16_t FishTrapPrototype(std::uint32_t roll) noexcept
{
    return roll <= 5 ? 241 : (roll <= 15 ? 444 : (roll <= 40 ? 240 : (roll <= 360 ? 239 : 237)));
}
} // namespace mainsvrt
