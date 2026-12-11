#include "mainsvrt/protocol/MovementPackets.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/CharacterProfile.h"

namespace mainsvrt {
namespace protocol {

bool DecodeMovementDelta(std::uint8_t row, const std::uint8_t* data, std::size_t size, MovementDelta& delta)
{
    if (size < 3) {
        return false;
    }
    delta = {static_cast<std::int8_t>(CClientHandshake::DecodeByte(row, data[0])),
             static_cast<std::int8_t>(CClientHandshake::DecodeByte(row, data[1])),
             static_cast<std::int8_t>(CClientHandshake::DecodeByte(row, data[2]))};
    return true;
}

std::array<std::uint8_t, 10> EncodePlayerMovement(std::uint32_t id, const MovementDelta& delta, bool endpoint)
{
    std::array<std::uint8_t, 10> packet;
    auto* cursor = WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    *cursor++ = endpoint ? main_to_client::playerFinishedMove : main_to_client::playerMoved;
    cursor = WriteU32(cursor, id);
    *cursor++ = static_cast<std::uint8_t>(delta.x);
    *cursor++ = static_cast<std::uint8_t>(delta.y);
    *cursor = static_cast<std::uint8_t>(delta.z);
    return packet;
}

std::array<std::uint8_t, 21> EncodePositionCorrection(std::uint32_t id, const CharacterProperties& position)
{
    std::array<std::uint8_t, 21> packet;
    auto* cursor = WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    *cursor++ = main_to_client::correctPosition;
    cursor = WriteU32(cursor, id);
    cursor = WriteU32(cursor, position.x);
    cursor = WriteU32(cursor, position.y);
    cursor = WriteU32(cursor, position.z);
    WriteU16(cursor, position.direction);
    return packet;
}

} // namespace protocol
} // namespace mainsvrt
