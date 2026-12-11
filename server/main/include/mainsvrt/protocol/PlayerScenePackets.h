#pragma once

#include "mainsvrt/world/CharacterProfile.h"

#include <array>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

constexpr std::size_t guildlessPlayerCreateBaseSize = 62;

namespace main_to_client {
namespace player_state {
constexpr std::uint32_t knockedOut = 0x02;
constexpr std::uint32_t revivalPending = 0x08;
constexpr std::uint32_t entryProtection = 0x2000;
}
}

struct PlayerCreateFrame {
    std::array<std::uint8_t, guildlessPlayerCreateBaseSize + CharacterProfile::maxNameLength +
                           guild_limits::title + guild_limits::name> bytes;
    std::uint16_t size;
};

enum class PlayerCreateAudience { Self, Nearby };

PlayerCreateFrame EncodePlayerCreate(std::uint32_t id, const CharacterProfile& profile,
                                     PlayerCreateAudience audience, std::uint32_t generalState);
std::array<std::uint8_t, 11> EncodePlayerState(std::uint32_t id, std::uint32_t generalState);
std::array<std::uint8_t, 15> EncodePlayerMagicState(std::uint32_t id, std::uint64_t magicState);
std::array<std::uint8_t, 7> EncodePlayerRemoved(std::uint32_t id);

} // namespace protocol
} // namespace mainsvrt
