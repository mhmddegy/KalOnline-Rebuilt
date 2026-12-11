#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/OrnamentEquipment.h"

namespace mainsvrt {

bool CClientListener::HandleOrnamentEquipment(Connection& client, protocol::InventoryItem& item, bool putOn)
{
    auto& profile = *client.loadedCharacter;
    const auto definition = itemDefinitions_.Find(item.index, config_.country).ornament;
    const auto result = putOn
        ? EquipOrnament(profile.ornament, item.info, definition, profile.characterClass, profile.properties.level)
        : UnequipOrnament(profile.ornament, item.info, definition);
    if (result == OrnamentEquipmentResult::RequirementsNotMet || result == OrnamentEquipmentResult::SlotOccupied) {
        const std::uint8_t packet[] = {4, 0, protocol::main_to_client::message,
            result == OrnamentEquipmentResult::RequirementsNotMet
                ? protocol::main_to_client::equipment_message::requirementsNotMet
                : protocol::main_to_client::equipment_message::slotOccupied};
        return QueueOutput(client, packet, sizeof packet, true);
    }
    if (result != OrnamentEquipmentResult::Equipped && result != OrnamentEquipmentResult::Unequipped) return true;
    //42C760 sends put-on privately;42C870 sends put-off through player sight.
    const bool modifiersQueued = ApplyOrnamentModifiers(client, item, putOn);
    const auto packet = protocol::EncodeEquipmentChange(client.worldCharacterId, item.id, item.index, putOn);
    const auto& position = profile.properties;
    const bool notified = putOn
        ? QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true)
        : BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), position.x, position.y);
    const bool persisted = putOn ? database_.PutOnItem(item.id) : database_.PutOffItem(item.id);
    return modifiersQueued && notified && persisted;
}

} // namespace mainsvrt
