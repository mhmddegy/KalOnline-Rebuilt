#include "mainsvrt/protocol/PartyPackets.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>

namespace mainsvrt {
namespace protocol {
namespace {

std::uint8_t* WritePartyMember(std::uint8_t* cursor, const PartyMember& member)
{
    const auto& profile = *member.profile;
    const auto& properties = profile.properties;

    cursor = WriteU32(cursor, member.id);
    cursor = std::copy(profile.name.begin(), profile.name.end(), cursor);
    *cursor++ = 0;
    *cursor++ = profile.characterClass;
    *cursor++ = properties.level;
    cursor = WriteU16(cursor, static_cast<std::uint16_t>(properties.currentHp));
    return WriteU16(cursor, static_cast<std::uint16_t>(profile.MaximumHp()));
}

} // namespace

bool DecodePartyAnswer(std::uint8_t row, const std::uint8_t* data, std::size_t size, PartyAnswer& answer)
{
    if (size < 1 + sizeof(std::uint32_t)) {
        return false;
    }
    answer = {CClientHandshake::DecodeByte(row, *data) != 0, CClientHandshake::DecodeDword(row, data + 1)};
    return true;
}

std::array<std::uint8_t, 4> EncodePartyMessage(std::uint8_t code)
{
    return {4, 0, main_to_client::message, code};
}

std::array<std::uint8_t, 7> EncodePartyInvitation(std::uint32_t inviterId)
{
    std::array<std::uint8_t, 7> packet{7, 0, main_to_client::partyInvitation};
    WriteU32(packet.data() + 3, inviterId);
    return packet;
}

std::array<std::uint8_t, 8> EncodePartyMemberLeft(std::uint32_t memberId)
{
    std::array<std::uint8_t, 8> packet{8, 0, main_to_client::messageWithValue, main_to_client::party_message::left};
    WriteU32(packet.data() + 4, memberId);
    return packet;
}

std::array<std::uint8_t, 8> EncodePartyMemberRemoved(std::uint32_t memberId)
{
    std::array<std::uint8_t, 8> packet{8, 0, main_to_client::messageWithValue, main_to_client::party_message::removed};
    WriteU32(packet.data() + 4, memberId);
    return packet;
}

std::array<std::uint8_t, 12> EncodePartyMemberLevel(std::uint32_t worldId, std::uint32_t level)
{
    std::array<std::uint8_t, 12> packet{{12, 0, main_to_client::updateParty}};
    WriteU32(packet.data() + 3, worldId);
    packet[7] = main_to_client::party::memberProperty::level;
    WriteU32(packet.data() + 8, level);
    return packet;
}

std::uint16_t EncodePartyNameNotice(std::uint8_t result, const std::string& name, PartyMemberNotice& packet)
{
    if (name.size() > CharacterProfile::maxNameLength) {
        return 0;
    }
    const auto size = static_cast<std::uint16_t>(5 + name.size());
    auto* cursor = WriteU16(packet.data(), size);
    *cursor++ = main_to_client::messageWithValue;
    *cursor++ = result;
    *std::copy(name.begin(), name.end(), cursor) = 0;
    return size;
}

std::uint16_t EncodePartyMemberJoined(const PartyMember& member, PartyMemberNotice& packet)
{
    packet[2] = main_to_client::messageWithValue;
    packet[3] = main_to_client::party_message::joined;
    const auto* cursor = WritePartyMember(packet.data() + 4, member);
    const auto size = static_cast<std::uint16_t>(cursor - packet.data());
    WriteU16(packet.data(), size);
    return size;
}

std::uint16_t EncodePartyRoster(const PartyMember* members, std::size_t count, PartyRosterFrame& packet)
{
    if (count > maxPartyMembers) {
        return 0;
    }
    packet[2] = main_to_client::partyRoster;
    packet[3] = static_cast<std::uint8_t>(count);
    auto* cursor = packet.data() + 4;
    for (std::size_t i = 0; i < count; ++i) {
        cursor = WritePartyMember(cursor, members[i]);
    }
    const auto size = static_cast<std::uint16_t>(cursor - packet.data());
    WriteU16(packet.data(), size);
    return size;
}

std::uint16_t EncodePartyPositions(const PartyMember* members, std::size_t count, PartyPositionsFrame& packet)
{
    if (count > maxPartyMembers) {
        return 0;
    }
    packet[2] = main_to_client::partyPositions;
    packet[3] = static_cast<std::uint8_t>(count);
    auto* cursor = packet.data() + 4;
    for (std::size_t i = 0; i < count; ++i) {
        cursor = WriteU32(cursor, members[i].id);
        cursor = WriteU32(cursor, members[i].profile->properties.x);
        cursor = WriteU32(cursor, members[i].profile->properties.y);
    }
    const auto size = static_cast<std::uint16_t>(cursor - packet.data());
    WriteU16(packet.data(), size);
    return size;
}

} // namespace protocol
} // namespace mainsvrt
