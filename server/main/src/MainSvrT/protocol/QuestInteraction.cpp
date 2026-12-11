#include "mainsvrt/protocol/QuestInteraction.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {
std::array<std::uint8_t, 4> EncodeQuestStateControl()
{
    return {{4, 0, main_to_client::questStateControl, main_to_client::quest_state::blockedControl}};
}
std::array<std::uint8_t, 10> EncodeQuestPointWrite(std::uint32_t owner, std::uint8_t property, std::uint16_t value)
{
    std::array<std::uint8_t, 10> packet{{10, 0, main_to_db::updateCharacterProperty}};
    WriteU32(packet.data() + 3, owner);
    packet[7] = property;
    WriteU16(packet.data() + 8, value);
    return packet;
}
bool DecodeQuestRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& key)
{
    if (!data || size < sizeof key) {
        return false;
    }
    key = CClientHandshake::DecodeDword(row, data);
    return true;
}
std::array<std::uint8_t, 7> EncodeQuestFlagNotice(std::uint16_t quest, std::uint8_t flag, std::uint8_t cleared)
{
    std::array<std::uint8_t, 7> packet{{7, 0, main_to_client::questFlag}};
    WriteU16(packet.data() + 3, quest);
    packet[5] = flag;
    packet[6] = cleared;
    return packet;
}
std::array<std::uint8_t, 11> EncodeQuestFlagWrite(std::uint32_t owner, std::uint16_t quest, std::uint8_t flag,
                                                std::uint8_t cleared, bool insert)
{
    std::array<std::uint8_t, 11> packet{{11, 0, insert ? main_to_db::insertQuestFlag : main_to_db::updateQuestFlag}};
    WriteU32(packet.data() + 3, owner);
    WriteU16(packet.data() + 7, quest);
    packet[9] = flag;
    packet[10] = cleared;
    return packet;
}
} // namespace protocol
} // namespace mainsvrt
