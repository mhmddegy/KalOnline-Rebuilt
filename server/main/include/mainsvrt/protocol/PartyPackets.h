#pragma once

#include "mainsvrt/world/CharacterProfile.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace mainsvrt {
namespace protocol {

namespace main_to_client {
namespace party {
namespace memberProperty {
constexpr std::uint8_t level = 26;
}
}
namespace party_message {
constexpr std::uint8_t leaderOnly = 27;
constexpr std::uint8_t invited = 28;
constexpr std::uint8_t joined = 29;
constexpr std::uint8_t full = 30;
constexpr std::uint8_t alreadyGrouped = 31;
constexpr std::uint8_t left = 32;
constexpr std::uint8_t removed = 33;
constexpr std::uint8_t declined = 34;
constexpr std::uint8_t newLeader = 35;
constexpr std::uint8_t dissolved = 36;
constexpr std::uint8_t unavailable = 37;
}
}

constexpr std::size_t maxPartyMembers = 6;
constexpr std::size_t maxPartyMemberRowSize = 11 + CharacterProfile::maxNameLength;

struct PartyMember {
    std::uint32_t id;
    const CharacterProfile* profile;
};

struct PartyAnswer {
    bool accepted;
    std::uint32_t inviterId;
};

using PartyRosterFrame = std::array<std::uint8_t, 4 + maxPartyMembers * maxPartyMemberRowSize>;
using PartyMemberNotice = std::array<std::uint8_t, 4 + maxPartyMemberRowSize>;
using PartyPositionsFrame = std::array<std::uint8_t, 4 + maxPartyMembers * 12>;

bool DecodePartyAnswer(std::uint8_t row, const std::uint8_t* data, std::size_t size, PartyAnswer& answer);
std::array<std::uint8_t, 4> EncodePartyMessage(std::uint8_t code);
std::array<std::uint8_t, 7> EncodePartyInvitation(std::uint32_t inviterId);
std::array<std::uint8_t, 8> EncodePartyMemberLeft(std::uint32_t memberId);
std::array<std::uint8_t, 8> EncodePartyMemberRemoved(std::uint32_t memberId);
std::uint16_t EncodePartyNameNotice(std::uint8_t result, const std::string& name, PartyMemberNotice& packet);
std::uint16_t EncodePartyMemberJoined(const PartyMember& member, PartyMemberNotice& packet);
std::uint16_t EncodePartyRoster(const PartyMember* members, std::size_t size, PartyRosterFrame& packet);
std::uint16_t EncodePartyPositions(const PartyMember* members, std::size_t size, PartyPositionsFrame& packet);
std::array<std::uint8_t, 12> EncodePartyMemberLevel(std::uint32_t worldId, std::uint32_t level);

} // namespace protocol
} // namespace mainsvrt
