#include "mainsvrt/protocol/PartyLoot.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <algorithm>

namespace mainsvrt {
namespace protocol {
std::vector<std::uint8_t> EncodePartyLootAwarded(const std::string& name, std::uint16_t index)
{
    std::vector<std::uint8_t> packet(7 + name.size());
    WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    packet[2] = main_to_client::messageWithValue;
    packet[3] = main_to_client::partyLoot::awarded::item;
    auto* cursor = std::copy(name.begin(), name.end(), packet.data() + 4);
    *cursor++ = 0;
    WriteU16(cursor, index);
    return packet;
}
} // namespace protocol
} // namespace mainsvrt
