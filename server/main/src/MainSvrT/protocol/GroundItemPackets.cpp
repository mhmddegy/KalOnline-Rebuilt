#include "mainsvrt/protocol/GroundItemPackets.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {

bool DecodeGroundItemPickup(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                             GroundItemPickupRequest& request)
{
    if (!data || size < 3 * sizeof(std::uint32_t)) {
        return false;
    }
    request.sceneId = CClientHandshake::DecodeDword(row, data);
    request.tileX = CClientHandshake::DecodeDword(row, data + 4);
    request.tileY = CClientHandshake::DecodeDword(row, data + 8);
    return true;
}

std::array<std::uint8_t, 21> EncodeGroundItemCreated(std::uint16_t index, std::uint32_t sceneId,
    std::uint32_t x, std::uint32_t y, std::uint32_t count)
{
    std::array<std::uint8_t, 21> frame{21, 0, main_to_client::groundItemCreated};
    auto* output = WriteU16(frame.data() + 3, index);
    output = WriteU32(output, sceneId);
    output = WriteU32(output, x);
    output = WriteU32(output, y);
    WriteU32(output, count);
    return frame;
}

std::array<std::uint8_t, 7> EncodeGroundItemRemoved(std::uint32_t sceneId)
{
    std::array<std::uint8_t, 7> frame{7, 0, main_to_client::groundItemRemoved};
    WriteU32(frame.data() + 3, sceneId);
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
