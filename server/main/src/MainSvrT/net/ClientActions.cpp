#include "ClientConnection.h"
#include "mainsvrt/protocol/ClientActionPackets.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {

bool CClientListener::HandleActionRelay(Connection& client, std::uint8_t opcode, std::uint8_t row,
                                       const std::uint8_t* data, std::size_t size)
{
    std::array<std::uint8_t, 8> packet;
    if (opcode == protocol::client_to_main::announceActorAction) {
        std::uint8_t action = 0;
        if (!protocol::DecodeActorAnnouncement(row, data, size, action)) return true;
        packet = protocol::EncodeActorAnnouncement(client.worldCharacterId, action);
    } else {
        protocol::ClaimedAction action{};
        if (!protocol::DecodeClaimedAction(row, data, size, action)) return true;
        packet = protocol::EncodeClaimedAction(action);
    }
    const auto& position = client.loadedCharacter->properties;
    return BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), position.x, position.y);
}

} // namespace mainsvrt
