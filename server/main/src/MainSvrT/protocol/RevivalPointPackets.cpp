#include "mainsvrt/protocol/RevivalPointPackets.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt { namespace protocol {

bool DecodeRevivalPointSelection(std::uint8_t row, const std::uint8_t* data,
                                 std::size_t size, std::uint8_t& index)
{
    if (!data || size < 5) return false;
    index = CClientHandshake::DecodeByte(row, data[0]);
    return true;
}

std::array<std::uint8_t, 8> EncodeRevivalPointSave(std::uint32_t characterId, std::uint8_t index)
{
    std::array<std::uint8_t, 8> packet{{8, 0, main_to_db::saveRevivalPoint}};
    WriteU32(packet.data() + 3, characterId);
    packet[7] = index;
    return packet;
}

}} // namespace mainsvrt::protocol
