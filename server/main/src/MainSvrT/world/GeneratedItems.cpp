#include "mainsvrt/world/GeneratedItems.h"

#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <limits>

namespace mainsvrt {
namespace {

bool FitsLiveByte(std::int32_t value)
{
    return value >= 0 && value <= (std::numeric_limits<std::uint8_t>::max)();
}

bool SupportedWeapon(WeaponSubtype subtype)
{
    switch (subtype) {
    case WeaponSubtype::Sword:
    case WeaponSubtype::Wand:
    case WeaponSubtype::Bow:
    case WeaponSubtype::Sword2h:
        return true;
    }
    return false;
}

bool SupportedArmor(ArmorSlot slot)
{
    return slot >= ArmorSlot::Shield && slot <= ArmorSlot::Boots;
}

} // namespace

GeneratedItemStatus CreateGeneratedItem(const CItemDefinitions& definitions, int country,
                                       std::int32_t currentItemVersion, const GeneratedItemRequest& request,
                                       protocol::InventoryItem& result, bool allowCarriedGeneral)
{
    if (request.index < 0 || request.index > (std::numeric_limits<std::uint16_t>::max)() ||
        request.quantity <= 0) {
        return GeneratedItemStatus::InvalidParameters;
    }
    const auto index = static_cast<std::uint16_t>(request.index);
    const auto definition = definitions.Find(index, country);
    if (definition.kind == InventoryItemKind::Missing) return GeneratedItemStatus::MissingDefinition;

    protocol::InventoryItem item{};
    item.index = index;
    if (definition.kind == InventoryItemKind::General ||
        (allowCarriedGeneral && definition.kind == InventoryItemKind::CarriedGeneral && definition.stackable) ||
        definition.kind == InventoryItemKind::Currency ||
        definition.kind == InventoryItemKind::QuestCommon) {
        // 4268E0 does not inspect its prefix operand. Even a registered zero
        // must leave this family with the constructor's null pointer.
        item.stackable = definition.stackable;
        item.carriedOnly = definition.kind == InventoryItemKind::CarriedGeneral;
        item.currency = definition.kind == InventoryItemKind::Currency;
        item.questCommon = definition.kind == InventoryItemKind::QuestCommon;
        item.quantity = definition.stackable ? static_cast<std::uint32_t>(request.quantity) : 1u;
        if (country == 2 && definition.pay) {
            const auto version = request.version < 0 ? currentItemVersion : request.version;
            if (!FitsLiveByte(version)) return GeneratedItemStatus::UnsupportedVersion;
            item.version = static_cast<std::uint8_t>(version);
        }
        result = item;
        return GeneratedItemStatus::Created;
    }

    int endurance = 0;
    switch (definition.kind) {
    case InventoryItemKind::Weapon:
        if (!SupportedWeapon(definition.weapon.subtype)) return GeneratedItemStatus::UnsupportedDefinition;
        endurance = definition.weapon.maximumEndurance;
        item.weapon.present = true;
        break;
    case InventoryItemKind::Armor:
        if (!SupportedArmor(definition.armor.slot)) return GeneratedItemStatus::UnsupportedDefinition;
        endurance = definition.armor.maximumEndurance;
        item.armor.present = true;
        break;
    case InventoryItemKind::Ornament:
    {
        OrnamentSlot slot;
        if (!TryOrnamentSlot(definition.ornament.subtype, slot)) return GeneratedItemStatus::UnsupportedDefinition;
        item.ornament = true;
        break;
    }
    default:
        // Includes unsupported mask/standard/special factory families.
        return GeneratedItemStatus::UnsupportedDefinition;
    }
    if (!FitsLiveByte(endurance)) return GeneratedItemStatus::UnsupportedEndurance;

    const auto* prefix = definitions.FindPrefix(request.prefix);
    if (prefix && prefix->attributes.size() != prefix->modifiers.size()) {
        return GeneratedItemStatus::UnsupportedPrefixEffects;
    }
    item.prefix = prefix ? request.prefix : 0;
    item.prefixResolved = prefix != nullptr;
    item.quantity = 1;
    if (item.weapon.present) {
        item.weapon.maximumEndurance = static_cast<std::uint8_t>(endurance);
        item.weapon.currentEndurance = static_cast<std::uint8_t>(endurance);
    } else if (item.armor.present) {
        item.armor.maximumEndurance = static_cast<std::uint8_t>(endurance);
        item.armor.currentEndurance = static_cast<std::uint8_t>(endurance);
    }
    // 427A50/42C480 ignore supplied quantity/version; constructor Info,
    // Version, X fields, protection and upgrades remain zero.
    result = item;
    return GeneratedItemStatus::Created;
}

} // namespace mainsvrt
