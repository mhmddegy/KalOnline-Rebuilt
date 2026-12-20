#pragma once

#include "mainsvrt/world/ItemModifiers.h"
#include "mainsvrt/world/NormalAttack.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {

constexpr bool IsCocoonTier(std::uint8_t tier) noexcept { return tier >= 1 && tier <= 3; }
constexpr bool IsCocoonSpecies(int species) noexcept { return species >= 0 && species <= 8; }
constexpr std::uint8_t CocoonAppearance(std::uint8_t species, std::uint8_t tier) noexcept
{
    return static_cast<std::uint8_t>((species << 4) | tier);
}
bool ResolveCocoonLightningBlast(const NormalAttackInput& input, std::int32_t baseIntelligence,
                                 std::int32_t lightningResistance, const NormalAttackDraw& draw,
                                 NormalAttackResult& result);
bool ResolveCocoonTempest(const NormalAttackInput& input, std::int32_t baseIntelligence,
                          std::int32_t iceResistance, const NormalAttackDraw& draw, NormalAttackResult& result);

bool CocoonGradeAllowsTier(std::uint8_t grade, std::uint8_t tier) noexcept;
bool HasCocoonRage(std::uint32_t rage, std::uint8_t tier) noexcept;
bool TryDebitCocoonSkillRage(std::uint32_t rage, std::int32_t cost, std::uint32_t& remaining) noexcept;

std::array<ItemModifier, 3> CocoonWearModifiers(std::uint8_t grade, std::uint8_t species = 0) noexcept;
struct CocoonFormModifiers {
    std::array<ItemModifier, 4> modifiers;
    std::size_t count;
};
CocoonFormModifiers CocoonActivationModifiers(std::uint8_t tier, std::uint8_t species = 0) noexcept;

enum class CocoonGrowthSource { Recovery, MonsterDefeat };
struct CocoonGrowthVisit {
    std::uint32_t recoveryVisits;
    std::uint32_t experience;
    std::uint8_t grade;
    bool publish = false;
};
CocoonGrowthVisit PlanCocoonGrowth(std::uint32_t recoveryVisits, std::uint32_t experience, std::uint8_t grade,
                                  std::int32_t ownerLevel, CocoonGrowthSource source) noexcept;

struct CocoonRageVisit {
    enum class Action { Quiet, Drain, Exit };
    Action action = Action::Quiet;
    std::uint32_t rage = 0;
    std::uint32_t nextDeadline = 0;
};
CocoonRageVisit PlanCocoonRageVisit(std::uint8_t tier, std::uint32_t rage, std::uint32_t deadline,
                                  std::uint32_t now) noexcept;

} // namespace mainsvrt
