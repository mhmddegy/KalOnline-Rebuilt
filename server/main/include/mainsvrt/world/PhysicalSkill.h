#pragma once

#include "mainsvrt/world/NormalAttack.h"

#include <cstdint>

namespace mainsvrt {

namespace knight_skill {
constexpr std::uint8_t mock = 4;
constexpr std::uint8_t enrage = 8;
constexpr std::uint8_t edge = 9;
constexpr std::uint8_t fatalWound = 13;
constexpr std::uint8_t shieldSmash = 15;
constexpr std::uint8_t upperSmash = 16;
constexpr std::uint8_t infernal = 17;
constexpr std::uint8_t reinforceDefense = 18;
constexpr std::uint8_t chantProtect = 19;
constexpr std::uint8_t chantHealing = 23;
constexpr std::uint8_t berserk = 24;
constexpr std::uint8_t sacrifice = 26;
constexpr std::uint8_t chantLightning = 27;
constexpr std::uint8_t chantIce = 28;
constexpr std::uint8_t chantFire = 29;
constexpr std::uint8_t chantAccuracy = 31;
constexpr std::uint8_t chantBattle = 32;
constexpr std::uint8_t changeVitality = 33;
constexpr std::uint8_t shieldResilience = 34;
constexpr std::uint8_t dash = 21;
constexpr std::uint8_t shieldAttack = 22;
constexpr std::uint8_t protect = 14;
constexpr bool IsTaunt(std::uint8_t index) noexcept { return index == mock || index == enrage; }
}

namespace archer_skill {
constexpr std::uint8_t shot = 3;
constexpr std::uint8_t negative = 4;
constexpr std::uint8_t flameArrow = 6;
constexpr std::uint8_t poisonArrow = 13;
constexpr std::uint8_t fatalChance = 7;
constexpr std::uint8_t stunArrow = 9;
}

enum class PhysicalSkill : std::uint8_t {
    Thunder = 3,
    Negative = archer_skill::negative,
    Transcendental = 5,
    FlameArrow = archer_skill::flameArrow,
    UpperSlash = 7,
    StunArrow = archer_skill::stunArrow,
    KnightEdge, // The knight wire index9 is resolved separately from the archer's.
    FatalWound = knight_skill::fatalWound,
    UpperSmash = knight_skill::upperSmash,
    Infernal = knight_skill::infernal,
    ShieldAttack = knight_skill::shieldAttack,
};

bool FindPhysicalSkill(std::uint8_t characterClass, std::uint8_t index, PhysicalSkill& skill);
std::uint32_t FlameArrowInterval(std::int32_t firstDelay, std::int32_t secondDelay);
std::uint32_t TranscendentalInterval(std::uint32_t weaponSpeed, std::uint32_t configuredDelay,
                                    std::int32_t rank);
std::int32_t UpperSmashAttack(std::int32_t base, std::int32_t rank) noexcept;
struct KnightChangeVitalityEffect { std::int32_t threshold; std::int32_t heal; };
KnightChangeVitalityEffect PlanKnightChangeVitality(std::int32_t maximumMp, std::int32_t currentMp, std::int32_t rank) noexcept;
struct KnightSacrificeEffect { std::int32_t cost; std::int32_t heal; };
KnightSacrificeEffect PlanKnightSacrifice(std::int32_t maximumHp, std::int32_t rank) noexcept;
std::int32_t ShieldAttackPower(std::int32_t base, std::int32_t rank) noexcept;
std::int32_t InfernalAttack(std::int32_t base, std::int32_t rank, std::int32_t stacks) noexcept;
std::uint32_t PhysicalSkillAttackBonus(PhysicalSkill skill, std::int32_t rank, const NormalAttackDraw& draw);
int PhysicalSkillHitBonus(PhysicalSkill skill, std::int32_t rank);
int PhysicalSkillContributionPercent(PhysicalSkill skill, std::int32_t rank = 0);
std::uint32_t MonsterContribution(std::uint32_t actualLoss, int percent, int additionalPercent = 0);
struct KnightTauntEffect {
    std::uint32_t threat;
    std::int32_t mpCost;
};
KnightTauntEffect PlanKnightTaunt(std::uint8_t index, int configuredMp, std::int32_t rank) noexcept;
struct KnightProtectEffect {
    std::uint32_t durationMs;
    std::int32_t threatPercent;
    std::int32_t mpCost;
};
KnightProtectEffect PlanKnightProtect(int configuredMp, std::int32_t rank) noexcept;
bool RollSkillControlEffect(std::int32_t casterLevel, std::int32_t targetLevel, const NormalAttackDraw& draw);
std::uint32_t StunArrowDurationMs(std::int32_t rank) noexcept;
struct ArcherShotStats {
    std::int32_t rank;
    std::int32_t dexterity;
};
bool ResolvePhysicalSkillAttack(const NormalAttackInput& input, PhysicalSkill skill, std::int32_t rank,
                                const NormalAttackDraw& draw, NormalAttackResult& result,
                                const ArcherShotStats* learnedShot = nullptr, std::int32_t infernalStacks = 0);
bool ResolvePlayerStunArrow(const NormalAttackInput& input, std::int32_t rank,
                            const NormalAttackDraw& draw, NormalAttackResult& result,
                            const ArcherShotStats* learnedShot);
bool ResolvePlayerUpperSmash(const NormalAttackInput& input, std::int32_t rank,
                             const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolvePlayerShieldAttack(const NormalAttackInput& input, std::int32_t rank,
                               const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolvePlayerInfernal(const NormalAttackInput& input, std::int32_t rank, std::int32_t stacks,
                           const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolvePlayerFatalWound(const NormalAttackInput& input, std::int32_t rank,
                            const NormalAttackDraw& draw, NormalAttackResult& result);

} // namespace mainsvrt
