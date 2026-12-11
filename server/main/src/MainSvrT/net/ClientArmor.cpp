#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {

bool CClientListener::UpdateArmorEquipment(Connection& client, protocol::InventoryItem& item,
                                          const ArmorDefinition& definition, bool putOn)
{
    auto& profile = *client.loadedCharacter;
    auto& armor = profile.armor;
    const auto slot = ArmorSlotIndex(definition.slot);
    armor.itemIds[slot] = putOn ? item.id : 0;
    armor.indices[slot] = putOn ? item.index : 0;
    if (putOn) {
        item.info |= protocol::item_info::equipped;
    } else {
        item.info &= ~protocol::item_info::equipped;
    }
    bool queued = ApplyItemModifierMap(client, definition.attributeModifiers, putOn);
    const auto notify = [&](std::uint8_t property, int value) {
        const auto packet = protocol::EncodePropertyWord(property, static_cast<std::uint16_t>(value));
        const bool written = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
        queued = queued && written;
    };
    const auto adjust = [putOn, &profile](int& attribute, int change) {
        attribute += putOn ? change : -change;
        profile.RefreshModifierSources();
    };
    const auto dodge = [&](int change) {
        adjust(armor.dodge, change);
        notify(protocol::character_property::dodge, profile.PhysicalAttack().dodge);
    };
    const auto defense = [&](int change) {
        adjust(armor.defense[0], change);
        adjust(armor.defense[1], change);
        notify(protocol::character_property::defense, profile.PhysicalDefense(0));
    };

    // Main iterates definition specialties in Symbol order, then persisted effects.
    if (definition.hasDodge) {
        dodge(definition.dodge);
    }
    if (definition.hasDefense) {
        defense(definition.defense);
    }
    if (definition.hasAbsorption) {
        adjust(armor.absorption, definition.absorption);
        notify(protocol::character_property::absorption, profile.PhysicalAbsorption());
    }
    queued = ApplyItemModifierMap(client, definition.resistanceModifiers, putOn) && queued;
    //Original order is definition, prefix, persisted X modifiers in both directions.
    queued = ApplyPrefixModifiers(client, item, putOn) && queued;
    if (item.armor.extraDefense) {
        defense(item.armor.extraDefense);
    }
    if (item.armor.extraDodge) {
        dodge(item.armor.extraDodge);
    }
    return queued;
}

bool CClientListener::HandleArmorEquipment(Connection& client, protocol::InventoryItem& item, bool putOn)
{
    auto& profile = *client.loadedCharacter;
    const auto definition = itemDefinitions_.Find(item.index, config_.country).armor;
    const auto slot = ArmorSlotIndex(definition.slot);
    const auto worn = (item.info & protocol::item_info::equipped) != 0;
    const auto notify = [&](std::uint8_t code) {
        const std::uint8_t packet[] = {4, 0, protocol::main_to_client::message, code};
        return QueueOutput(client, packet, sizeof packet, true);
    };
    if (putOn) {
        if ((definition.classLimit >= 0 && definition.classLimit != profile.characterClass) ||
            definition.minimumLevel > profile.properties.level) {
            return notify(protocol::main_to_client::equipment_message::requirementsNotMet);
        }
        if (worn) {
            return true;
        }
        if (profile.armor.itemIds[slot]) {
            return notify(protocol::main_to_client::equipment_message::slotOccupied);
        }
        if (definition.slot == ArmorSlot::Shield && profile.weapon.twoHandedItemId) {
            return true;
        }
    } else if (!worn || !profile.armor.itemIds[slot]) {
        return true;
    }
    const bool propertiesQueued = UpdateArmorEquipment(client, item, definition, putOn);
    const auto packet = protocol::EncodeEquipmentChange(client.worldCharacterId, item.id, item.index, putOn);
    const auto& position = profile.properties;
    const bool sightQueued = BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), position.x, position.y);
    const bool persisted = putOn ? database_.PutOnItem(item.id) : database_.PutOffItem(item.id);
    return propertiesQueued && sightQueued && persisted;
}

} // namespace mainsvrt
