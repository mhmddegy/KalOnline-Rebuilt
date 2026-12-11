#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/QuestInteraction.h"

namespace mainsvrt {
void CDatabasePeer::PersistQuestPoint(std::uint32_t owner, std::uint8_t property, std::uint16_t value)
{
    const auto packet = protocol::EncodeQuestPointWrite(owner, property, value);
    socket_.Write(packet.data(), static_cast<int>(packet.size()));
}
void CDatabasePeer::PersistQuestFlag(std::uint32_t owner, std::uint16_t quest, std::uint8_t flag,
                                     std::uint8_t cleared, bool insert)
{
    const auto packet = protocol::EncodeQuestFlagWrite(owner, quest, flag, cleared, insert);
    socket_.Write(packet.data(), static_cast<int>(packet.size()));
}
} // namespace mainsvrt
