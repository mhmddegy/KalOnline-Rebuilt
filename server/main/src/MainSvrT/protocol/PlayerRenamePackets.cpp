#include "mainsvrt/protocol/PlayerRename.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/world/PlayerRename.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace mainsvrt { namespace protocol {
namespace {
std::uint8_t* String(std::uint8_t* output, const std::string& text)
{
    output = std::copy(text.begin(), text.end(), output);
    *output++ = 0;
    return output;
}
std::vector<std::uint8_t> EncodeRenameRequest(std::uint8_t opcode, std::uint32_t actorId,
    std::uint32_t persistentId, const std::string& oldName, const std::string& newName)
{
    const auto size = 13 + oldName.size() + newName.size();
    if (size > (std::numeric_limits<std::uint16_t>::max)()) return {};
    std::vector<std::uint8_t> frame(size);
    auto* output = WriteU16(frame.data(), static_cast<std::uint16_t>(size));
    *output++ = opcode;
    output = WriteU32(output, actorId);
    output = WriteU32(output, persistentId);
    String(String(output, oldName), newName);
    return frame;
}
std::vector<std::uint8_t> EncodeRenameNotice(std::uint8_t result, bool includeName, const std::string& name)
{
    const auto size = 5 + (includeName ? name.size() + 1 : 0);
    if (size > (std::numeric_limits<std::uint16_t>::max)()) return {};
    std::vector<std::uint8_t> frame(size);
    auto* output = WriteU16(frame.data(), static_cast<std::uint16_t>(size));
    *output++ = main_to_client::messageWithValue;
    *output++ = main_to_client::playerRename::category;
    *output++ = result;
    if (includeName) String(output, name);
    return frame;
}
}
bool DecodePlayerRenameRequest(std::uint8_t cipherRow, const std::uint8_t* payload,
    std::size_t size, std::string& name)
{
    name.clear();
    if (!payload && size) return false;
    const auto count = (std::min)(size, player_rename::maximumNameBytes + 1);
    for (std::size_t i = 0; i < count; ++i) {
        const auto value = CClientHandshake::DecodeByte(cipherRow, payload[i]);
        if (!value) return true;
        name.push_back(static_cast<char>(value));
    }
    name.clear();
    return true;
}
std::vector<std::uint8_t> EncodePlayerRenameRequest(std::uint32_t actorId,
    std::uint32_t playerId, const std::string& oldName, const std::string& newName)
{
    return EncodeRenameRequest(main_to_db::requestPlayerRename, actorId, playerId, oldName, newName);
}
bool DecodePlayerRenameReply(const std::uint8_t* frame, std::size_t size, PlayerRenameReply& reply)
{
    if (!frame || size < 9 || static_cast<std::size_t>(ReadU16(frame)) != size || frame[2] != db_to_main::playerRename) return false;
    const auto* end = std::find(frame + 8, frame + size, std::uint8_t{0});
    if (end == frame + size) return false;
    PlayerRenameReply decoded;
    decoded.actorId = ReadU32(frame + 3);decoded.result = frame[7];
    decoded.name.assign(reinterpret_cast<const char*>(frame + 8), static_cast<std::size_t>(end - frame - 8));
    reply = std::move(decoded);
    return true;
}
std::vector<std::uint8_t> EncodePlayerRenameNotice(main_to_client::playerRename::Result result,
    const std::string& name)
{
    using Result = main_to_client::playerRename::Result;
    const bool includeName = result == Result::InvalidName || result == Result::Refused || result == Result::Succeeded;
    return EncodeRenameNotice(static_cast<std::uint8_t>(result), includeName, name);
}
std::vector<std::uint8_t> EncodeGuildRenameRequest(std::uint32_t actorId,
    std::uint32_t guildId, const std::string& oldName, const std::string& newName)
{
    return EncodeRenameRequest(main_to_db::requestGuildRename, actorId, guildId, oldName, newName);
}
bool DecodeGuildRenameReply(const std::uint8_t* frame, std::size_t size, GuildRenameReply& reply)
{
    if (!frame || size < 9 || ReadU16(frame) != size || frame[2] != db_to_main::guildRename) return false;
    const auto* name = frame + 8;
    const auto* end = std::find(name, frame + size, std::uint8_t{0});
    if (end == frame + size || (frame[7] && name == end) ||
        static_cast<std::size_t>(end - name) > player_rename::maximumNameBytes) return false;
    reply = {ReadU32(frame + 3), frame[7], std::string(reinterpret_cast<const char*>(name), static_cast<std::size_t>(end - name))};
    return true;
}
std::vector<std::uint8_t> EncodeGuildRenameNotice(main_to_client::guildRename::Result result,
    const std::string& name)
{
    using Result = main_to_client::guildRename::Result;
    const bool includeName = result == Result::InvalidName || result == Result::Refused ||
        result == Result::Succeeded || result == Result::Changed;
    return EncodeRenameNotice(static_cast<std::uint8_t>(result), includeName, name);
}
std::array<std::uint8_t, 16> EncodePlayerRenameCooldownAdd(std::uint32_t remainingSeconds)
{
    std::array<std::uint8_t, 16> frame{};auto* output = WriteU16(frame.data(), 16);
    *output++ = main_to_client::messageWithValue;*output++ = main_to_client::playerRename::addExtendedState;
    output = WriteU64(output, player_rename::extendedCooldownMask);WriteU32(output, remainingSeconds);
    return frame;
}
std::array<std::uint8_t, 12> EncodePlayerRenameCooldownRemove()
{
    std::array<std::uint8_t, 12> frame{};auto* output = WriteU16(frame.data(), 12);
    *output++ = main_to_client::messageWithValue;*output++ = main_to_client::playerRename::removeExtendedState;
    WriteU64(output, player_rename::extendedCooldownMask);return frame;
}
std::array<std::uint8_t, 13> EncodePlayerRenameCooldownSave(std::uint32_t playerId,
    std::uint32_t expiry, bool remove)
{
    std::array<std::uint8_t, 13> frame{};auto* output = WriteU16(frame.data(), 13);
    *output++ = main_to_db::saveBuffRemain;output = WriteU32(output, playerId);
    *output++ = player_rename::cooldownEffect;output = WriteU32(output, expiry);*output = remove ? 1 : 0;
    return frame;
}
} } // namespace mainsvrt::protocol
