#pragma once

#include "mainsvrt/peers/ClientSessionMessages.h"

namespace mainsvrt {
namespace protocol {

constexpr std::uint8_t loadShortcutMode = 0;

using ShortcutLoadFrame = std::array<std::uint8_t, 12>;
using ShortcutSaveFrame = std::array<std::uint8_t, 8 + ShortcutKeys{}.size()>;
using ShortcutReplyFrame = std::array<std::uint8_t, 4 + ShortcutKeys{}.size()>;

bool DecodeShortcutKeys(std::uint8_t row, const std::uint8_t* data, std::size_t size, ShortcutKeys& keys);
ShortcutLoadFrame EncodeShortcutLoad(std::uint32_t persistentId, std::uint32_t worldId);
ShortcutSaveFrame EncodeShortcutSave(std::uint8_t mode, std::uint32_t persistentId, const ShortcutKeys& keys);
bool DecodeShortcutReply(const std::uint8_t* data, std::size_t size, DbShortcutReply& reply);
std::uint16_t EncodeShortcutReply(const DbShortcutReply& reply, ShortcutReplyFrame& frame);

} // namespace protocol
} // namespace mainsvrt
