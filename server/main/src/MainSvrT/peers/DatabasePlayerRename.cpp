#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/PlayerRename.h"

namespace mainsvrt {
void CDatabasePeer::RequestPlayerRename(std::uint32_t actorId, std::uint32_t playerId,
    const std::string& oldName, const std::string& newName)
{
    const auto frame = protocol::EncodePlayerRenameRequest(actorId, playerId, oldName, newName);
    socket_.Write(frame.data(), static_cast<std::uint16_t>(frame.size()));
}
void CDatabasePeer::RequestGuildRename(std::uint32_t actorId, std::uint32_t guildId,
    const std::string& oldName, const std::string& newName)
{
    const auto frame = protocol::EncodeGuildRenameRequest(actorId, guildId, oldName, newName);
    if (!frame.empty()) socket_.Write(frame.data(), static_cast<std::uint16_t>(frame.size()));
}
} // namespace mainsvrt
