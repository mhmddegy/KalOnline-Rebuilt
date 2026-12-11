#include "mainsvrt/protocol/ClientActionPackets.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {

bool DecodeActorAnnouncement(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint8_t& action)
{
    if (!size) return false;
    action = CClientHandshake::DecodeByte(row, data[0]);
    return true;
}

bool DecodeClaimedAction(std::uint8_t row, const std::uint8_t* data, std::size_t size, ClaimedAction& action)
{
    if (size < 5) return false;
    action.identity = CClientHandshake::DecodeDword(row, data);
    action.action = CClientHandshake::DecodeByte(row, data[4]);
    return true;
}

std::array<std::uint8_t, 8> EncodeActorAnnouncement(std::uint32_t actor, std::uint8_t action)
{
    std::array<std::uint8_t, 8> packet{8, 0, main_to_client::actorAction};
    *WriteU32(packet.data() + 3, actor) = action;
    return packet;
}

std::array<std::uint8_t, 8> EncodeClaimedAction(const ClaimedAction& action)
{
    std::array<std::uint8_t, 8> packet{8, 0, main_to_client::claimedAction};
    *WriteU32(packet.data() + 3, action.identity) = action.action;
    return packet;
}

} // namespace protocol
} // namespace mainsvrt
