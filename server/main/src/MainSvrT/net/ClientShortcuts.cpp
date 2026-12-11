#include "ClientConnection.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/Shortcuts.h"

namespace mainsvrt {

void CClientListener::HandleShortcutRequest(const Connection& client, std::uint8_t row,
                                            const std::uint8_t* data, std::size_t size)
{
    const auto mode = CClientHandshake::DecodeByte(row, data[0]);
    if (mode == protocol::loadShortcutMode) {
        if (client.worldCharacterId) {
            database_.RequestShortcut(client.characterId, client.worldCharacterId);
        }
        return;
    }

    ShortcutKeys keys;
    if (protocol::DecodeShortcutKeys(row, data + 1, size - 1, keys)) {
        database_.SaveShortcut(client.characterId, mode, keys);
    }
}

void CClientListener::OnDbShortcutReply(const DbShortcutReply& reply)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindWorldCharacter(reply.characterId);
    if (!owner) {
        return;
    }

    protocol::ShortcutReplyFrame frame;
    const auto size = protocol::EncodeShortcutReply(reply, frame);
    if (!QueueOutput(*owner, frame.data(), size, true)) {
        Retire(*owner);
    }
}

} // namespace mainsvrt
