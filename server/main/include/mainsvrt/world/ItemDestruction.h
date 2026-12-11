#pragma once

#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <functional>

namespace mainsvrt {
namespace protocol { enum class EquipmentOperationMode : std::uint8_t; }
enum class ItemDestructionDecision { Allowed, Paid, Equipped, Unsupported };
ItemDestructionDecision EvaluateItemDestruction(const protocol::InventoryItem& item,
                                                const CItemDefinitions::Definition& definition) noexcept;

constexpr std::uint16_t equipmentSalvageMaterial = 517;

struct EquipmentSalvagePlan {
    bool destroy = false;
    std::int32_t rewardCount = 0;
    std::uint8_t rewardReason = 0;
};

EquipmentSalvagePlan PlanEquipmentSalvage(const protocol::InventoryItem& item,
    const CItemDefinitions::Definition& definition, std::int32_t prefixLevel) noexcept;

struct WeaponEnhancementPlan {
    std::uint16_t fundingIndex = 0;
    std::uint32_t fundingAmount = 0;
    std::uint32_t chance = 0;
};

enum class WeaponEnhancementOutcome { Success, PaidFailure, Downgrade, Destroy };

WeaponEnhancementPlan PlanWeaponEnhancement(const protocol::InventoryItem& item,
    const CItemDefinitions::Definition& definition, std::int32_t prefixLevel, protocol::EquipmentOperationMode mode) noexcept;
WeaponEnhancementOutcome RollWeaponEnhancement(std::uint32_t chance, const std::function<std::uint32_t()>& draw);
} // namespace mainsvrt
