#include "mainsvrt/world/ItemPrefixChange.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemProtection.h"

#include <cstring>

namespace mainsvrt {
namespace {
std::int32_t AddDword(std::int32_t left, std::int32_t right) noexcept
{
    const std::uint32_t bits = static_cast<std::uint32_t>(left) + static_cast<std::uint32_t>(right);
    std::int32_t result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}
} // namespace

ItemPrefixChangeResult BeginItemPrefixChange(protocol::InventoryItem& target,
    const CItemDefinitions::Definition& definition, std::int32_t oldPrefixLevel,
    std::int32_t& livePrefixId, const ItemPrefixChangeRules& rules,
    const ItemPrefixChangeLookup& lookup, const ItemPrefixChangeDraw& draw,
    const ItemPrefixChangeCompensation& compensation)
{
    ItemPrefixChangeResult result;
    result.selectedPrefixId = livePrefixId;
    std::uint8_t* endurance = nullptr;
    if (target.weapon.present && definition.kind == InventoryItemKind::Weapon) {
        if (rules.selector > 0) return result;
        endurance = &target.weapon.currentEndurance;
        result.rewardFamily = ItemPrefixChangeRewardFamily::Weapon;
    } else if (target.armor.present && definition.kind == InventoryItemKind::Armor) {
        if (rules.selector >= 0 && rules.selector != 1) return result;
        endurance = &target.armor.currentEndurance;
        result.rewardFamily = ItemPrefixChangeRewardFamily::Defense;
    } else if (target.ornament && definition.kind == InventoryItemKind::Ornament) {
        if (rules.selector >= 0 && rules.selector != 2) return result;
    } else return result;
    if (target.info & protocol::item_info::equipped) return result;

    //406E10(1,100): even100% consumes one unsigned shared-stream draw.
    const auto roll = static_cast<std::int32_t>(1u + draw() % 100u);
    //42CD20 never tests/clears Info64 and writes a literal zero mask.
    result.priorProtectionMask = target.ornament ? 0 : static_cast<std::uint8_t>(target.info &
        protocol::main_to_client::itemProtection::infoFlag);
    result.endurance = endurance ? *endurance : 0;
    for (const auto& choice : rules.choices) {
        if (roll <= choice.threshold) {
            result.selectedPrefixId = choice.prefixId;
            break;
        }
    }
    if (result.selectedPrefixId != livePrefixId) {
        // Selection precedes lookup. Missing choices refund after consuming RNG.
        if (!lookup(result.selectedPrefixId)) return result;
        livePrefixId = result.selectedPrefixId;
        result.outcome = ItemPrefixChangeOutcome::Changed;
    } else if (target.ornament) {
        result.outcome = ItemPrefixChangeOutcome::SameOrnamentPrefix;
    } else if (result.priorProtectionMask) {
        result.outcome = ItemPrefixChangeOutcome::ProtectedFailure;
    } else {
        result.endurance = AddDword(result.endurance, -5);
        if (result.endurance > 0) {
            *endurance = static_cast<std::uint8_t>(result.endurance);
            result.outcome = ItemPrefixChangeOutcome::EnduranceLoss;
        } else {
            *endurance = 0;
            result.outcome = ItemPrefixChangeOutcome::Destroyed;
            const auto grade = AddDword(definition.protection.grade, oldPrefixLevel);
            if (grade >= 40) {
                const auto quantity = compensation(target, definition, grade);
                result.compensationQuantity = quantity > 0 ? quantity : 0;
            }
        }
    }
    return result;
}
} // namespace mainsvrt
