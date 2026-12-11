#include "mainsvrt/protocol/ItemTargetOperation.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt { namespace protocol {
bool DecodeItemTargetRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, ItemTargetRequest& request)
{
    if (!data || size < 2 * sizeof(std::uint32_t)) return false;
    request = {CClientHandshake::DecodeDword(row, data), CClientHandshake::DecodeDword(row, data + 4)};
    return true;
}

std::array<std::uint8_t, 8> EncodeItemEnduranceNotice(std::uint32_t itemId, std::uint8_t endurance)
{
    std::array<std::uint8_t, 8> frame{{8, 0, main_to_client::itemEndurance}};
    WriteU32(frame.data() + 3, itemId);
    frame[7] = endurance;
    return frame;
}

std::array<std::uint8_t, 12> EncodeItemEnduranceWrite(std::uint32_t itemId, std::uint32_t ownerId, std::uint8_t endurance)
{
    std::array<std::uint8_t, 12> frame{{12, 0, main_to_db::updateItemEndurance}};
    WriteU32(frame.data() + 3, itemId);
    WriteU32(frame.data() + 7, ownerId);
    frame[11] = endurance;
    return frame;
}
} } // namespace mainsvrt::protocol
