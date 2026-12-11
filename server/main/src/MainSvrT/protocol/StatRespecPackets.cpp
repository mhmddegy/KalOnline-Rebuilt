#include "mainsvrt/protocol/StatRespec.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
namespace mainsvrt {namespace protocol {
std::array<std::uint8_t,6> EncodeStatRespecPoints(std::int32_t points)
{
    return EncodePropertyWord(character_property::unspentPoints,static_cast<std::uint16_t>(points));
}
std::array<std::uint8_t,57> EncodeStatRespecSnapshot(const CharacterProfile& profile)
{
    return EncodeCharacterPropertySnapshot(profile);
}
std::array<std::uint8_t,4> EncodeStatRespecCompleted()
{
    return {{4,0,main_to_client::message,main_to_client::stat_respec::completed}};
}
}}
