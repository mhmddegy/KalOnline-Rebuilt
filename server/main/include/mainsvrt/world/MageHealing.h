#pragma once

#include <cstdint>
#include <functional>

namespace mainsvrt {

enum class MageHealingSkill : std::uint8_t { Self = 8, Targeted = 10, Plus = 22, Party = 28, Quick = 29, Restoration = 35, Instance = 55, PartyPlus = 57, PartyInstance = 58 };

constexpr bool IsMageHealingSkill(std::uint8_t index) noexcept
{
    return index==static_cast<std::uint8_t>(MageHealingSkill::Self) ||
        index==static_cast<std::uint8_t>(MageHealingSkill::Targeted) ||
        index==static_cast<std::uint8_t>(MageHealingSkill::Plus) ||
        index==static_cast<std::uint8_t>(MageHealingSkill::Party) ||
        index==static_cast<std::uint8_t>(MageHealingSkill::Quick) ||
        index==static_cast<std::uint8_t>(MageHealingSkill::Restoration) ||
        index==static_cast<std::uint8_t>(MageHealingSkill::Instance) ||
        index==static_cast<std::uint8_t>(MageHealingSkill::PartyPlus) ||
        index==static_cast<std::uint8_t>(MageHealingSkill::PartyInstance);
}

struct MageHealingInput {
    std::uint32_t now,deadline,interval,rank;
    std::int32_t level,wisdom;
    std::uint32_t targetMaximumHp=0;
};

struct MageHealingEffect {
    std::uint32_t nextDeadline=0,amount=0;
};

std::int32_t MageHealingMpCost(MageHealingSkill skill,std::int32_t configured,std::uint32_t rank) noexcept;
bool ResolveMageHealing(MageHealingSkill skill,const MageHealingInput& input,
    const std::function<std::uint32_t()>& draw,MageHealingEffect& effect);
bool InMagePartyHealingRange(std::uint32_t casterX,std::uint32_t casterY,
    std::uint32_t targetX,std::uint32_t targetY) noexcept;

} // namespace mainsvrt
