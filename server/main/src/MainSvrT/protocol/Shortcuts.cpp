#include "mainsvrt/protocol/Shortcuts.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>

namespace mainsvrt {
namespace protocol {

bool DecodeShortcutKeys(std::uint8_t row, const std::uint8_t* data, std::size_t size, ShortcutKeys& keys)
{
    if (size < keys.size()) {
        return false;
    }
    std::transform(data, data + keys.size(), keys.begin(), [row](std::uint8_t byte) {
        return CClientHandshake::DecodeByte(row, byte);
    });
    return true;
}

ShortcutLoadFrame EncodeShortcutLoad(std::uint32_t persistentId, std::uint32_t worldId)
{
    ShortcutLoadFrame frame{12, 0, main_to_db::shortcut, loadShortcutMode};
    WriteU32(frame.data() + 4, persistentId);
    WriteU32(frame.data() + 8, worldId);
    return frame;
}

ShortcutSaveFrame EncodeShortcutSave(std::uint8_t mode, std::uint32_t persistentId, const ShortcutKeys& keys)
{
    ShortcutSaveFrame frame{48, 0, main_to_db::shortcut, mode};
    WriteU32(frame.data() + 4, persistentId);
    std::copy(keys.begin(), keys.end(), frame.begin() + 8);
    return frame;
}

bool DecodeShortcutReply(const std::uint8_t* data, std::size_t size, DbShortcutReply& reply)
{
    constexpr std::size_t prefixSize = 8;
    if (size < prefixSize) {
        return false;
    }
    const bool available = data[7] != 0;
    if (size != prefixSize + (available ? reply.keys.size() : 0)) {
        return false;
    }
    reply.characterId = ReadU32(data + 3);
    reply.available = available;
    if (available) {
        std::copy_n(data + prefixSize, reply.keys.size(), reply.keys.begin());
    }
    return true;
}

std::uint16_t EncodeShortcutReply(const DbShortcutReply& reply, ShortcutReplyFrame& frame)
{
    constexpr std::uint16_t prefixSize = 4;
    const auto size = static_cast<std::uint16_t>(reply.available ? frame.size() : prefixSize);
    WriteU16(frame.data(), size);
    frame[2] = main_to_client::shortcut;
    frame[3] = reply.available ? 1 : 0;
    if (reply.available) {
        std::copy(reply.keys.begin(), reply.keys.end(), frame.begin() + prefixSize);
    }
    return size;
}

} // namespace protocol
} // namespace mainsvrt
