#include "mainsvrt/world/PhysicalSkill.h"

#include <algorithm>
#include <limits>

namespace mainsvrt {
namespace {

std::int32_t SignedDword(std::uint32_t value)
{
    constexpr auto maximum = (std::numeric_limits<std::int32_t>::max)();
    return value <= maximum ? static_cast<std::int32_t>(value) :
        static_cast<std::int32_t>(static_cast<std::int64_t>(value) - (std::int64_t{1} << 32));
}

} // namespace

bool FindPhysicalSkill(std::uint8_t characterClass, std::uint8_t index, PhysicalSkill& skill)
{
    if (characterClass == 2 && index == archer_skill::negative) {
        skill = PhysicalSkill::Negative;
        return true;
    }
    if (characterClass == 2 && index == archer_skill::flameArrow) {
        skill = PhysicalSkill::FlameArrow;
        return true;
    }
    if (characterClass == 2 && index == archer_skill::stunArrow) {
        skill = PhysicalSkill::StunArrow;
        return true;
    }
    if (characterClass != 0) return false;
    switch (index) {
    case static_cast<std::uint8_t>(PhysicalSkill::Thunder): skill = PhysicalSkill::Thunder; return true;
    case static_cast<std::uint8_t>(PhysicalSkill::Transcendental): skill = PhysicalSkill::Transcendental; return true;
    case static_cast<std::uint8_t>(PhysicalSkill::UpperSlash): skill = PhysicalSkill::UpperSlash; return true;
    case knight_skill::edge: skill = PhysicalSkill::KnightEdge; return true;
    case knight_skill::fatalWound: skill = PhysicalSkill::FatalWound; return true;
    case knight_skill::upperSmash: skill = PhysicalSkill::UpperSmash; return true;
    case knight_skill::infernal: skill = PhysicalSkill::Infernal; return true;
    case knight_skill::shieldAttack: skill = PhysicalSkill::ShieldAttack; return true;
    default: return false;
    }
}

std::uint32_t FlameArrowInterval(std::int32_t firstDelay, std::int32_t secondDelay)
{
    const auto configured = static_cast<std::uint32_t>(firstDelay) + static_cast<std::uint32_t>(secondDelay);
    return configured ? configured : 1u;
}

std::uint32_t TranscendentalInterval(std::uint32_t weaponSpeed, std::uint32_t configuredDelay,
                                    std::int32_t rank)
{
    const auto reduction = SignedDword(static_cast<std::uint32_t>(rank) + 1u) / 2;
    return weaponSpeed + configuredDelay - 100u * static_cast<std::uint32_t>(reduction);
}

std::int32_t UpperSmashAttack(std::int32_t base, std::int32_t rank) noexcept
{
    const auto product=SignedDword(static_cast<std::uint32_t>(base) * (10u*static_cast<std::uint32_t>(rank)+100u));
    return SignedDword(static_cast<std::uint32_t>(base)+static_cast<std::uint32_t>(product/80));
}

KnightChangeVitalityEffect PlanKnightChangeVitality(std::int32_t maximumMp, std::int32_t currentMp, std::int32_t rank) noexcept
{
    return {SignedDword(static_cast<std::uint32_t>(maximumMp)*10u)/100,
        SignedDword(2u*static_cast<std::uint32_t>(rank)*static_cast<std::uint32_t>(currentMp))};
}

KnightSacrificeEffect PlanKnightSacrifice(std::int32_t maximumHp, std::int32_t rank) noexcept
{
    const auto r=static_cast<std::uint32_t>(rank);
    const auto cost=SignedDword(static_cast<std::uint32_t>(maximumHp)*(5u+5u*r))/100;
    const auto heal=SignedDword(static_cast<std::uint32_t>(cost)*(50u+25u*r))/100;
    return {cost,heal};
}

std::int32_t ShieldAttackPower(std::int32_t base, std::int32_t rank) noexcept
{
    const auto product = SignedDword(static_cast<std::uint32_t>(base) * (60u+10u*static_cast<std::uint32_t>(rank)));
    const auto bonus = (std::min)(product/100, 200);
    return SignedDword(static_cast<std::uint32_t>(base)+static_cast<std::uint32_t>(bonus));
}

std::int32_t InfernalAttack(std::int32_t base, std::int32_t rank, std::int32_t stacks) noexcept
{
    const auto r = static_cast<std::uint32_t>(rank), n = static_cast<std::uint32_t>(stacks);
    const auto product = SignedDword(static_cast<std::uint32_t>(base) * (20u*n + 2u*r + 8u));
    return SignedDword(static_cast<std::uint32_t>(base) + 45u + 5u*n + (25u+5u*n)*r + static_cast<std::uint32_t>(product/50));
}

std::uint32_t PhysicalSkillAttackBonus(PhysicalSkill skill, std::int32_t rank, const NormalAttackDraw& draw)
{
    if (skill == PhysicalSkill::Negative) return 0;
    if (skill == PhysicalSkill::UpperSlash || skill == PhysicalSkill::FatalWound) {
        const auto wireRank = static_cast<std::uint32_t>(rank);
        // An inclusive zero-to-rank range consumes no draw for rank zero.
        const auto variation = rank > 0 ? draw() % (wireRank + 1u) : 0u;
        const auto bonus = skill == PhysicalSkill::UpperSlash ? 60u + 20u * wireRank : 80u + 24u * wireRank;
        return bonus + variation;
    }
    if (skill == PhysicalSkill::Transcendental) return 150u + 50u * static_cast<std::uint32_t>(rank);
    if (skill == PhysicalSkill::KnightEdge) return 50u + 10u * static_cast<std::uint32_t>(rank);
    if (skill == PhysicalSkill::FlameArrow || skill == PhysicalSkill::StunArrow)
        return 12u * static_cast<std::uint32_t>(rank);
    return 8u * rank;
}

int PhysicalSkillHitBonus(PhysicalSkill skill, std::int32_t rank)
{
    if (skill == PhysicalSkill::Negative || skill == PhysicalSkill::ShieldAttack) return 0;
    if (skill == PhysicalSkill::UpperSmash || skill == PhysicalSkill::Infernal) return 10;
    if (skill == PhysicalSkill::KnightEdge) return SignedDword(9u + static_cast<std::uint32_t>(rank));
    if (skill == PhysicalSkill::FlameArrow || skill == PhysicalSkill::Transcendental || skill == PhysicalSkill::StunArrow ||
        skill == PhysicalSkill::FatalWound)
        return SignedDword(2u * static_cast<std::uint32_t>(rank));
    return skill == PhysicalSkill::UpperSlash ? SignedDword(static_cast<std::uint32_t>(rank)+static_cast<std::uint32_t>(rank/2)) : rank/2;
}

int PhysicalSkillContributionPercent(PhysicalSkill skill, std::int32_t rank)
{
    if (skill == PhysicalSkill::Negative) return SignedDword(0u - 6u * static_cast<std::uint32_t>(rank));
    if (skill == PhysicalSkill::Transcendental) return 200;
    if (skill == PhysicalSkill::KnightEdge || skill == PhysicalSkill::FatalWound) return 100;
    return skill == PhysicalSkill::UpperSlash || skill == PhysicalSkill::StunArrow ? 50 : 0;
}

std::uint32_t MonsterContribution(std::uint32_t actualLoss, int percent, int additionalPercent)
{
    // Original IMUL keeps the low DWORD, then IDIV truncates toward zero.
    const auto combined = SignedDword(static_cast<std::uint32_t>(percent) + static_cast<std::uint32_t>(additionalPercent));
    const auto adjustment = SignedDword(static_cast<std::uint32_t>((std::max)(combined, -100)) * actualLoss) / 100;
    return actualLoss + static_cast<std::uint32_t>(adjustment);
}

KnightTauntEffect PlanKnightTaunt(std::uint8_t index, int configuredMp, std::int32_t rank) noexcept
{
    const auto wireRank = static_cast<std::uint32_t>(rank);
    const auto baseMp = static_cast<std::uint32_t>(configuredMp);
    if (index == knight_skill::enrage) return {200u * wireRank + 800u, SignedDword(baseMp + 4u * wireRank)};
    return {150u * wireRank + 50u, SignedDword(baseMp + wireRank)};
}

KnightProtectEffect PlanKnightProtect(int configuredMp, std::int32_t rank) noexcept
{
    const auto wireRank = static_cast<std::uint32_t>(rank);
    return {300000u * (wireRank + 1u), SignedDword(0u - (10u * wireRank + 40u)),
        SignedDword(static_cast<std::uint32_t>(configuredMp) + 25u * wireRank)};
}

bool RollSkillControlEffect(std::int32_t casterLevel, std::int32_t targetLevel, const NormalAttackDraw& draw)
{
    constexpr unsigned chance[] = {89, 83, 74, 65, 56, 48, 32, 19, 5, 3, 0, 91, 93, 95};
    const auto difference = std::int64_t{casterLevel} - targetLevel;
    const auto index = difference > 0 ? 10 + static_cast<int>((std::min)(difference, std::int64_t{3})) :
        static_cast<int>((std::min)(-difference, std::int64_t{9}));
    return draw() % 100u + 1u <= chance[index];
}

std::uint32_t StunArrowDurationMs(std::int32_t rank) noexcept
{
    return 1000u * static_cast<std::uint32_t>(rank / 2 + 1);
}

} // namespace mainsvrt
