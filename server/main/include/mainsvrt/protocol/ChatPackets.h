#pragma once

#include "mainsvrt/protocol/CharacterNames.h"
#include "mainsvrt/world/CharacterProfile.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace mainsvrt {
namespace protocol {

constexpr std::size_t maxChatTextLength = 128;
constexpr std::size_t chatFrameOverhead = 3 + 2;

enum class ChatRoute { Local, Direct, Party, Guild, Alliance, AreaAnnouncement, GlobalAnnouncement, Other };
using ChatRecipient = std::array<char, maxCharacterLookupNameLength + 1>;

struct ChatMessage {
    std::array<std::uint8_t, maxChatTextLength> bytes;
    std::size_t size;
};

struct ChatFrame {
    std::array<std::uint8_t, chatFrameOverhead + CharacterProfile::maxNameLength + maxChatTextLength> bytes;
    std::uint16_t size;
};

ChatRoute DecodeChat(std::uint8_t row, const std::uint8_t* data, std::size_t size, ChatMessage& message);
bool DecodeDirectChatRecipient(const ChatMessage& message, ChatRecipient& recipient);
ChatFrame EncodeChat(const std::string& name, const ChatMessage& message);

} // namespace protocol
} // namespace mainsvrt
