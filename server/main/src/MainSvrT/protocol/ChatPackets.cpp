#include "mainsvrt/protocol/ChatPackets.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>
#include <cstring>

namespace mainsvrt {
namespace protocol {

ChatRoute DecodeChat(std::uint8_t row, const std::uint8_t* data, std::size_t size, ChatMessage& message)
{
    message.size = 0;
    const auto scanSize = (std::min)(size, message.bytes.size() + 1);
    for (std::size_t offset = 0; offset < scanSize; ++offset) {
        const auto byte = CClientHandshake::DecodeByte(row, data[offset]);
        if (!byte) {
            message.size = offset;
            if (offset && message.bytes.front() == '@') {
                return ChatRoute::Direct;
            }
            if (offset && message.bytes.front() == '#') {
                return ChatRoute::Party;
            }
            if (offset && message.bytes.front() == '$') {
                return ChatRoute::Guild;
            }
            if (offset && message.bytes.front() == '~') {
                return ChatRoute::Alliance;
            }
            if (offset >= 3 && message.bytes.front() == '/' && message.bytes[2] == ' ') {
                if (message.bytes[1] == 'y') return ChatRoute::AreaAnnouncement;
                if (message.bytes[1] == 's') return ChatRoute::GlobalAnnouncement;
            }
            return offset && std::strchr("&*/", message.bytes.front()) ? ChatRoute::Other : ChatRoute::Local;
        }
        if (offset < message.bytes.size()) {
            message.bytes[offset] = byte;
        }
    }
    return ChatRoute::Local;
}

bool DecodeDirectChatRecipient(const ChatMessage& message, ChatRecipient& recipient)
{
    if (message.size < 2 || message.size > message.bytes.size() || message.bytes.front() != '@') {
        return false;
    }
    const auto* start = message.bytes.data() + 1;
    const auto* end = std::find(start, message.bytes.data() + message.size, ' ');
    const auto size = static_cast<std::size_t>(end - start);
    if (!IsValidCharacterLookupName(reinterpret_cast<const char*>(start), size)) {
        return false;
    }
    *std::copy(start, end, recipient.begin()) = '\0';
    return true;
}

ChatFrame EncodeChat(const std::string& name, const ChatMessage& message)
{
    ChatFrame frame{};
    if (name.size() > CharacterProfile::maxNameLength || message.size > message.bytes.size()) {
        return frame;
    }
    frame.size = static_cast<std::uint16_t>(chatFrameOverhead + name.size() + message.size);
    auto* cursor = WriteU16(frame.bytes.data(), frame.size);
    *cursor++ = main_to_client::chat;
    cursor = std::copy(name.begin(), name.end(), cursor);
    *cursor++ = 0;
    cursor = std::copy_n(message.bytes.begin(), message.size, cursor);
    *cursor = 0;
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
