#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <limits>

namespace mainsvrt {
namespace {

int ExtraWeaponDamage(int modifier)
{
    return modifier * (2 * modifier + 7) / 9;
}

bool MeetsWearRequirements(const CharacterProfile& profile, const CItemDefinitions::Weapon& definition)
{
    return (definition.classLimit < 0 || definition.classLimit == profile.characterClass) &&
        definition.minimumLevel <= profile.properties.level;
}

} // namespace

bool CClientListener::UpdateWeaponEquipment(Connection& client, protocol::InventoryItem& item,
                                            const CItemDefinitions::Weapon& definition, bool putOn)
{
    auto& profile = *client.loadedCharacter;
    auto& equipped = profile.weapon;
    if (definition.subtype == WeaponSubtype::Sword2h) {
        equipped.twoHandedItemId = putOn ? item.id : 0;
    }
    equipped.itemId = putOn ? item.id : 0;
    equipped.index = putOn ? item.index : 0;
    equipped.range = putOn ? definition.range : 0;
    if (putOn) {
        item.info |= protocol::item_info::equipped;
    } else {
        item.info &= ~protocol::item_info::equipped;
    }

    bool queued = ApplyItemModifierMap(client, definition.attributeModifiers, putOn);
    const auto notify = [&](const auto& packet) {
        const auto sent = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
        queued = sent && queued;
    };
    const auto adjust = [putOn, &profile](int& attribute, int change) {
        attribute = putOn ? attribute + change : attribute - change;
        profile.RefreshModifierSources();
    };
    const auto hit = [&](int change) {
        adjust(equipped.hit, change);
        notify(protocol::EncodePropertyWord(protocol::character_property::hit,
                                             static_cast<std::uint16_t>(profile.PhysicalAttack().hit)));
    };
    const auto physicalAttack = [&](int minimum, int maximum) {
        adjust(equipped.minimumAttack, minimum);
        adjust(equipped.maximumAttack, maximum);
        const auto totals = profile.PhysicalAttack();
        notify(protocol::EncodePropertyWords(protocol::character_property::physicalAttack,
            static_cast<std::uint16_t>(totals.minimumAttack), static_cast<std::uint16_t>(totals.maximumAttack)));
    };
    const auto magicAttack = [&](int minimum, int maximum) {
        adjust(equipped.minimumMagic, minimum);
        adjust(equipped.maximumMagic, maximum);
        const auto totals = profile.MagicAttack();
        notify(protocol::EncodePropertyWords(protocol::character_property::magicAttack,
            static_cast<std::uint16_t>(totals.minimumMagic), static_cast<std::uint16_t>(totals.maximumMagic)));
    };

    // Definitions apply in Symbol order. Persisted effects are applied or removed afterward.
    if (definition.hasHit) {
        hit(definition.hit);
    }
    if (definition.hasAttack) {
        physicalAttack(definition.minimumAttack, definition.maximumAttack);
    }
    if (definition.hasMagic) {
        magicAttack(definition.minimumMagic, definition.maximumMagic);
    }
    if (definition.hasAttackSpeed) {
        adjust(equipped.attackSpeed, definition.attackSpeed);
        const auto speed = static_cast<std::uint16_t>(profile.AttackSpeed());
        notify(protocol::EncodePropertyWord(protocol::character_property::attackSpeed, speed));
    }
    //Original order is definition, prefix, persisted X modifiers in both directions.
    queued = ApplyPrefixModifiers(client, item, putOn) && queued;
    if (item.weapon.extraAttack) {
        const auto extra = ExtraWeaponDamage(item.weapon.extraAttack);
        physicalAttack(extra, extra);
    }
    if (item.weapon.extraMagic) {
        const auto extra = ExtraWeaponDamage(item.weapon.extraMagic);
        magicAttack(extra, extra);
    }
    if (item.weapon.extraHit) {
        hit(item.weapon.extraHit);
    }
    return queued;
}

bool CClientListener::QueueLoadedEquipment(Connection& client)
{
    auto& profile = *client.loadedCharacter;
    bool cocoonSlotOccupied = false;
    for (auto& item : profile.inventory) {
        if (item.cocoon.present) {
            if (item.info & protocol::item_info::equipped) {
                if (cocoonSlotOccupied || item.cocoon.grade > profile.properties.level) {
                    item.info &= ~protocol::item_info::equipped;
                    if (!database_.PutOffItem(item.id)) return false;
                } else {
                    cocoonSlotOccupied = true;
                    if (!ApplyCocoonWear(client, item.cocoon.grade, item.cocoon.species, true, true)) return false;
                }
            }
            continue;
        }
        if (item.ornament) {
            const auto definition = itemDefinitions_.Find(item.index, config_.country).ornament;
            const auto result = ActivateLoadedOrnament(profile.ornament, item.info, definition,
                profile.characterClass, profile.properties.level);
            if (result == OrnamentEquipmentResult::Corrected && !database_.PutOffItem(item.id)) return false;
            if (result == OrnamentEquipmentResult::Activated && !ApplyOrnamentModifiers(client, item, true)) return false;
            continue;
        }
        if (item.armor.present && (item.info & protocol::item_info::equipped)) {
            const auto definition = itemDefinitions_.Find(item.index, config_.country).armor;
            const auto slot = ArmorSlotIndex(definition.slot);
            if (profile.armor.itemIds[slot] ||
                (definition.slot == ArmorSlot::Shield && profile.weapon.twoHandedItemId) ||
                (definition.classLimit >= 0 && definition.classLimit != profile.characterClass) ||
                definition.minimumLevel > profile.properties.level) {
                item.info &= ~protocol::item_info::equipped;
                if (!database_.PutOffItem(item.id)) {
                    return false;
                }
            } else if (!UpdateArmorEquipment(client, item, definition, true)) {
                return false;
            }
            continue;
        }
        if (!item.weapon.present || !(item.info & protocol::item_info::equipped)) {
            continue;
        }
        const auto definition = itemDefinitions_.Find(item.index, config_.country);
        if (profile.weapon.itemId || !MeetsWearRequirements(profile, definition.weapon) ||
            (definition.weapon.subtype == WeaponSubtype::Sword2h && profile.armor.itemIds[ArmorSlotIndex(ArmorSlot::Shield)])) {
            if (!database_.PutOffItem(item.id)) {
                return false;
            }
            item.info &= ~protocol::item_info::equipped;
            continue;
        }
        if (!UpdateWeaponEquipment(client, item, definition.weapon, true)) {
            return false;
        }
    }
    return true;
}

bool CClientListener::HandleEquipment(Connection& client, std::uint32_t itemId, bool putOn)
{
    if (client.trade) {
        return true;
    }
    if (putOn && client.privateShop.listings.count(itemId)) {
        const std::uint8_t packet[] = {4, 0, protocol::main_to_client::message,
                                      protocol::main_to_client::equipment_message::listedForSale};
        return QueueOutput(client, packet, sizeof packet, true);
    }
    const auto character = client.loadedCharacter;
    auto& profile = *character;
    const auto item = protocol::FindInventoryPosition(profile.inventory, itemId);
    if (item != profile.inventory.end() && item->id == itemId && item->cocoon.present) {
        return HandleCocoonEquipment(client, *item, putOn);
    }
    if (item != profile.inventory.end() && item->id == itemId && item->ornament) {
        return HandleOrnamentEquipment(client, *item, putOn);
    }
    if (item != profile.inventory.end() && item->id == itemId && item->armor.present) {
        return HandleArmorEquipment(client, *item, putOn);
    }
    if (item == profile.inventory.end() || item->id != itemId || !item->weapon.present) {
        return true;
    }
    const auto definition = itemDefinitions_.Find(item->index, config_.country);
    const auto hasWearBit = (item->info & protocol::item_info::equipped) != 0;
    const auto notify = [&](std::uint8_t code) {
        const std::uint8_t packet[] = {4, 0, protocol::main_to_client::message, code};
        return QueueOutput(client, packet, sizeof packet, true);
    };
    if (putOn) {
        if (!MeetsWearRequirements(profile, definition.weapon)) {
            return notify(protocol::main_to_client::equipment_message::requirementsNotMet);
        }
        if (hasWearBit) {
            return true;
        }
        if (profile.weapon.itemId) {
            return notify(protocol::main_to_client::equipment_message::slotOccupied);
        }
        if (definition.weapon.subtype == WeaponSubtype::Sword2h && profile.armor.itemIds[ArmorSlotIndex(ArmorSlot::Shield)]) {
            return true;
        }
    } else if (!hasWearBit || profile.weapon.itemId != itemId) {
        return true;
    }
    const auto optionInfo = item->info;
    const auto packet = protocol::EncodeEquipmentChange(client.worldCharacterId, itemId, item->index, putOn);
    const bool propertiesQueued = UpdateWeaponEquipment(client, *item, definition.weapon, putOn);
    if (client.loadedCharacter != character) return false;
    const bool optionsQueued = ApplyEnforcedWeaponOptions(client, optionInfo, putOn);
    if (client.loadedCharacter != character) return false;
    const auto& position = profile.properties;
    const bool sightQueued = BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()),
                                                         position.x, position.y);
    const bool persisted = putOn ? database_.PutOnItem(itemId) : database_.PutOffItem(itemId);
    return propertiesQueued && optionsQueued && sightQueued && persisted;
}

} // namespace mainsvrt
