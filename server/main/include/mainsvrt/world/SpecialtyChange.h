#pragma once
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/world/SkillReset.h"
#include <cstdint>
#include <vector>

namespace mainsvrt {
namespace specialty_change { constexpr std::uint16_t scroll=657; }
struct SpecialtyChangeSelection {
    std::uint32_t itemId=0;
    std::uint8_t specialty=0,databaseMask=0;
};
//455B37: all normal classes use the same level/old-specialty/owned657 gates.
//The class1 selector domain is4..255, rather than an intended four/five pair.
bool CanChangeSpecialty(std::int32_t level,std::uint32_t oldSpecialty,
    std::uint32_t characterClass,std::uint8_t selector) noexcept;
bool SelectSpecialtyChangeScroll(const std::vector<protocol::InventoryItem>& inventory,
    std::uint32_t& itemId) noexcept;
bool SelectSpecialtyChange(std::int32_t level,std::uint32_t oldSpecialty,
    std::uint32_t characterClass,std::uint8_t selector,
    const std::vector<protocol::InventoryItem>& inventory,SpecialtyChangeSelection& result) noexcept;
//Requires the shared4803E0 policy, not bulk480540. The returned plan sees the
//new specialty before any actual passive/dependency/automatic command executes.
SkillResetPlan PlanSpecialtyChangeSkills(SkillResetState state,std::uint8_t newSpecialty);
}
