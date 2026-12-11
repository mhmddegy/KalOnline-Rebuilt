#include "mainsvrt/world/ItemDestruction.h"
#include "mainsvrt/protocol/ItemDestruction.h"

#include <algorithm>
#include <cstring>

namespace mainsvrt {
namespace {

// Original DWORD tables at 4D5F38, 4D5F90, 4D5FE8 and 4D603C.
constexpr std::int32_t weaponGradeMaterial[] = {5,6,6,7,7,8,8,9,10,11,13,15,18,21,24,24,24,24,24,24,24};
constexpr std::int32_t weaponUpgradeMaterial[] = {0,0,0,1,1,2,2,3,4,5,6,10,18,29,74,100,100,100,100,100,100};
constexpr std::int32_t shieldGradeMaterial[] = {0,0,0,0,2,2,2,2,3,3,3,3,4,4,4,4,4,4,4,4,4};
constexpr std::int32_t defenseUpgradeMaterial[] = {0,0,0,1,3,5,8,14,29,50,100};
// Original base chances, material increments and material costs at 4D5E40/90/E8.
constexpr std::uint32_t enhancementBaseChance[] = {50,46,42,38,34,30,26,22,18,14,10,8,6,4,2,1,1,1,1,1};
constexpr std::uint32_t enhancementMaterialChance[] = {50,40,30,20,15,10,8,6,4,3,2,1,1,1,1,1,1,1,1,1};
constexpr std::uint32_t enhancementMaterialCost[] = {1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,3,3,4,5,6};
constexpr std::int32_t minimumGrade = 40;

std::int32_t AddSignedDword(std::int32_t left, std::int32_t right) noexcept
{
    const auto bits = static_cast<std::uint32_t>(left) + static_cast<std::uint32_t>(right);
    std::int32_t result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}

bool CanOperateOnEquipment(const protocol::InventoryItem& item) noexcept
{
    return item.SupportsGenericItemOperations() && !item.invalidated && !item.awaitingClaimReadback &&
        !(item.info & protocol::item_info::equipped);
}

std::uint8_t WeaponEnhancementLimit(const protocol::InventoryItem& item,
    const CItemDefinitions::Definition& definition) noexcept
{
    return definition.weapon.subtype == WeaponSubtype::Wand ? item.weapon.extraMagic : item.weapon.extraAttack;
}

} // namespace

ItemDestructionDecision EvaluateItemDestruction(const protocol::InventoryItem& item,
                                                const CItemDefinitions::Definition& definition) noexcept
{
    if (definition.pay) return ItemDestructionDecision::Paid;
    const bool weapon = definition.kind == InventoryItemKind::Weapon;
    const bool armor = definition.kind == InventoryItemKind::Armor;
    if ((!weapon && !armor && definition.kind != InventoryItemKind::General && definition.kind != InventoryItemKind::Currency) ||
        (weapon && !item.weapon.present) || (armor && !item.armor.present)) return ItemDestructionDecision::Unsupported;
    return (weapon || armor) && (item.info & protocol::item_info::equipped)
        ? ItemDestructionDecision::Equipped : ItemDestructionDecision::Allowed;
}

EquipmentSalvagePlan PlanEquipmentSalvage(const protocol::InventoryItem& item,
    const CItemDefinitions::Definition& definition, std::int32_t prefixLevel) noexcept
{
    using namespace protocol::main_to_db::equipment_salvage;
    if (!CanOperateOnEquipment(item)) return {};

    if (definition.kind == InventoryItemKind::Ornament && item.ornament && item.index != 596) {
        return {true, 1, destructionReason};
    }
    const auto grade = AddSignedDword(definition.enforceMix.baseLevel, prefixLevel);
    if (grade < minimumGrade) return {};
    const auto gradeIndex = (std::min)(grade - minimumGrade, 20);
    if (definition.kind == InventoryItemKind::Weapon && item.weapon.present) {
        const auto upgrade = WeaponEnhancementLimit(item, definition);
        return {true, weaponGradeMaterial[gradeIndex] + weaponUpgradeMaterial[(std::min)(static_cast<int>(upgrade), 20)],
            destructionReason};
    }
    if (definition.kind == InventoryItemKind::Armor && item.armor.present) {
        const auto upgrade = defenseUpgradeMaterial[(std::min)(static_cast<int>(item.armor.extraDefense), 10)];
        if (definition.armor.slot == ArmorSlot::Shield) {
            if (grade < 44) return {};
            return {true, upgrade + shieldGradeMaterial[gradeIndex], armorRewardReason};
        }
        return {true, upgrade + AddSignedDword(definition.sell, 1000) / 10000, armorRewardReason};
    }
    return {};
}

WeaponEnhancementPlan PlanWeaponEnhancement(const protocol::InventoryItem& item,
    const CItemDefinitions::Definition& definition, std::int32_t prefixLevel, protocol::EquipmentOperationMode mode) noexcept
{
    if (!CanOperateOnEquipment(item) || !item.weapon.present || definition.kind != InventoryItemKind::Weapon ||
        AddSignedDword(definition.enforceMix.baseLevel, prefixLevel) < minimumGrade) return {};

    const auto level = item.weapon.upgradeLevel;
    const auto index = (std::min)(static_cast<unsigned>(level), 19u);
    const auto chance = enhancementBaseChance[index] + item.weapon.upgradeRate * enhancementMaterialChance[index];
    if (mode == protocol::EquipmentOperationMode::AddMaterial && chance < 100) {
        return {equipmentSalvageMaterial, enhancementMaterialCost[index], chance};
    }
    if (mode == protocol::EquipmentOperationMode::Enhance && level < WeaponEnhancementLimit(item, definition)) {
        constexpr std::uint16_t money = 31;
        return {money, 1500u * (level + 1u), chance};
    }
    return {};
}

WeaponEnhancementOutcome RollWeaponEnhancement(std::uint32_t chance, const std::function<std::uint32_t()>& draw)
{
    if (draw() % 100u + 1u <= chance) return WeaponEnhancementOutcome::Success;
    const auto failure = draw() % 100u + 1u;
    if (failure <= 60) return WeaponEnhancementOutcome::PaidFailure;
    if (failure <= 90) return WeaponEnhancementOutcome::Downgrade;
    return WeaponEnhancementOutcome::Destroy;
}
} // namespace mainsvrt
