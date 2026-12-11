#include "mainsvrt/protocol/ItemDrop.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {

bool DecodeItemDrop(std::uint8_t row, const std::uint8_t* data, std::size_t size, ItemDropRequest& request)
{
    if (!data || size < 2 * sizeof(std::uint32_t)) {
        return false;
    }
    request.itemId = CClientHandshake::DecodeDword(row, data);
    request.count = static_cast<std::int32_t>(CClientHandshake::DecodeDword(row, data + 4));
    return true;
}

std::array<std::uint8_t, 8> EncodeItemDropRemoval(std::uint32_t itemId)
{
    std::array<std::uint8_t, 8> frame{8, 0, main_to_client::itemRemoved};
    WriteU32(frame.data() + 3, itemId);
    frame[7] = main_to_client::item_drop::reason;
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
