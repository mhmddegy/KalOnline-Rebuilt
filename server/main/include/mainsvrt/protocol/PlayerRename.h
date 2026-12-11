#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt { namespace protocol {
namespace main_to_client { namespace playerRename {
constexpr std::uint8_t category = 100;
enum class Result : std::uint8_t { InvalidName = 1, Refused = 2, Succeeded = 3, Cooldown = 9, MissingScroll = 10 };
constexpr std::uint8_t addExtendedState = 74;
constexpr std::uint8_t removeExtendedState = 75;
} }
namespace main_to_client { namespace guildRename {
enum class Result : std::uint8_t {
    NotOwner = 4, InvalidName = 5, Refused = 6, Succeeded = 7, Changed = 8, Cooldown = 9, MissingScroll = 11
};
} }

struct PlayerRenameReply {
    std::uint32_t actorId = 0;
    std::uint8_t result = 0;
    std::string name;
};
struct GuildRenameReply {
    std::uint32_t actorId = 0;
    std::uint8_t result = 0;
    std::string name;
};
//455A9C/497250: a terminator must occur within15 bytes; no terminator means
//an empty parsed token, not a silently truncated14-character request.
bool DecodePlayerRenameRequest(std::uint8_t cipherRow, const std::uint8_t* payload,
    std::size_t size, std::string& name);
std::vector<std::uint8_t> EncodePlayerRenameRequest(std::uint32_t actorId,
    std::uint32_t playerId, const std::string& oldName, const std::string& newName);
bool DecodePlayerRenameReply(const std::uint8_t* frame, std::size_t size, PlayerRenameReply& reply);
std::vector<std::uint8_t> EncodePlayerRenameNotice(main_to_client::playerRename::Result result,
    const std::string& name = {});
std::vector<std::uint8_t> EncodeGuildRenameRequest(std::uint32_t actorId,
    std::uint32_t guildId, const std::string& oldName, const std::string& newName);
bool DecodeGuildRenameReply(const std::uint8_t* frame, std::size_t size, GuildRenameReply& reply);
std::vector<std::uint8_t> EncodeGuildRenameNotice(main_to_client::guildRename::Result result,
    const std::string& name = {});
std::array<std::uint8_t, 16> EncodePlayerRenameCooldownAdd(std::uint32_t remainingSeconds);
std::array<std::uint8_t, 12> EncodePlayerRenameCooldownRemove();
std::array<std::uint8_t, 13> EncodePlayerRenameCooldownSave(std::uint32_t playerId,
    std::uint32_t expiry, bool remove);
} } // namespace mainsvrt::protocol
