#pragma once

#include <cstdint>

namespace mainsvrt {

// EXP is a wire-bit container; the original compares its QWORD as signed.
bool ExperienceAtLeast(std::uint64_t balance, std::uint64_t threshold) noexcept;
// Returns the applied loss bits. Negative balances floor to0, so negating the
// returned bits gives the original positive recovery delta in that case.
std::uint64_t ConsumeExperience(std::uint64_t& balance, std::uint64_t requestedLoss) noexcept;
std::uint64_t ExperienceForNextLevel(int currentLevel);
int MonsterLevelCategory(int monsterLevel, int playerLevel);
bool ShouldAwardMonsterRage(int monsterLevel, int playerLevel);
int MonsterExperienceAdjustmentPercent(int monsterLevel, int playerLevel) noexcept;
// Original solo monster settlement applies event and extended-state percentages together.
std::uint64_t ApplySoloMonsterExperienceBonuses(std::uint32_t adjusted, bool eventDouble,
                                                 std::uint64_t extendedMagicState) noexcept;
std::uint64_t CalculateMonsterExperience(int baseExperience, int monsterLevel, int playerLevel,
                                         std::uint32_t contribution, std::uint32_t totalDamage,
                                         bool doubleFromEvent, bool doubleFromSystem);

} // namespace mainsvrt
