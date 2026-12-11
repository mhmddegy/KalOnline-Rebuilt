#include "mainsvrt/protocol/Friends.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>
#include <cstring>
#include <new>

namespace mainsvrt {
namespace protocol {
namespace {

constexpr std::size_t maxFriendNameField = maxFriendNameLength + 1;

std::uint16_t WriteNamedPacket(std::uint8_t opcode, const std::string& name, std::size_t prefixSize,
                               std::uint8_t* packet, std::size_t capacity, std::size_t suffixSize = 0)
{
    const auto size = prefixSize + name.size() + 1 + suffixSize;
    if (!packet || size > capacity || !IsValidCharacterLookupName(name.data(), name.size())) {
        return 0;
    }
    WriteU16(packet, static_cast<std::uint16_t>(size));
    packet[2] = opcode;
    std::memcpy(packet + prefixSize, name.c_str(), name.size() + 1);
    return static_cast<std::uint16_t>(size);
}

std::uint16_t WriteFriendRemovalList(const FriendRemovals& removals, std::uint8_t* packet,
                                    std::size_t capacity, std::size_t headerSize)
{
    if (!packet || !removals.count || removals.count > removals.ids.size()) {
        return 0;
    }
    const auto size = headerSize + removals.count * sizeof(std::uint32_t);
    if (size > capacity) {
        return 0;
    }
    WriteU16(packet, static_cast<std::uint16_t>(size));
    packet[headerSize - 1] = static_cast<std::uint8_t>(removals.count);
    auto* output = packet + headerSize;
    for (std::size_t index = 0; index < removals.count; ++index) {
        output = WriteU32(output, removals.ids[index]);
    }
    return static_cast<std::uint16_t>(size);
}

} // namespace

std::array<std::uint8_t, 8> EncodeFriendRosterRequest(std::uint32_t characterId)
{
    std::array<std::uint8_t, 8> frame{8, 0, main_to_db::friends};
    *WriteU32(frame.data() + 3, characterId) = main_to_db::friend_mode::roster;
    return frame;
}

bool DecodeFriendRoster(const std::uint8_t* rows, std::size_t size, std::uint8_t count,
                        std::vector<FriendRecord>& roster)
{
    constexpr std::size_t idSize = sizeof(std::uint32_t);
    if (count > maxFriendRows || (count && !rows) || size < count * (idSize + 1)) {
        return false;
    }

    std::vector<FriendRecord> decoded;
    try {
        decoded.reserve(count);
        for (std::size_t row = 0; row < count; ++row) {
            if (size <= idSize) {
                return false;
            }
            const auto* name = rows + idSize;
            const auto* end = static_cast<const std::uint8_t*>(std::memchr(name, 0, size - idSize));
            if (!end) {
                return false;
            }
            const auto length = static_cast<std::size_t>(end - name);
            decoded.push_back({ReadU32(rows), std::string(reinterpret_cast<const char*>(name),
                                                        (std::min)(length, maxFriendNameLength))});
            size -= idSize + length + 1;
            rows = end + 1;
        }
    } catch (const std::bad_alloc&) {
        return false;
    }
    if (size) {
        return false;
    }
    roster.swap(decoded);
    return true;
}

std::uint16_t EncodeFriendRoster(const std::vector<FriendRecord>& roster, std::uint8_t* packet,
                                 std::size_t capacity)
{
    if (!packet || roster.empty() || roster.size() > maxFriendRows) {
        return 0;
    }
    std::size_t size = friendReplyHeaderSize;
    for (const auto& record : roster) {
        if (record.name.size() > maxFriendNameLength || record.name.find('\0') != std::string::npos) {
            return 0;
        }
        size += sizeof(std::uint32_t) + record.name.size() + 1;
    }
    if (size > capacity) {
        return 0;
    }

    WriteU16(packet, static_cast<std::uint16_t>(size));
    packet[2] = main_to_client::friends;
    packet[3] = main_to_client::friend_mode::roster;
    packet[4] = static_cast<std::uint8_t>(roster.size());
    auto* output = packet + friendReplyHeaderSize;
    for (const auto& record : roster) {
        output = WriteU32(output, record.characterId);
        const auto nameSize = record.name.size() + 1;
        std::memcpy(output, record.name.c_str(), nameSize);
        output += nameSize;
    }
    return static_cast<std::uint16_t>(size);
}

std::uint16_t EncodeFriendPresence(const std::vector<FriendPresence>& entries, std::uint8_t* packet,
                                   std::size_t capacity)
{
    if (!packet || entries.empty() || entries.size() > maxFriendRows) {
        return 0;
    }
    const auto size = friendReplyHeaderSize + entries.size() * (sizeof(std::uint32_t) + 1);
    if (size > capacity) {
        return 0;
    }

    WriteU16(packet, static_cast<std::uint16_t>(size));
    packet[2] = main_to_client::friends;
    packet[3] = main_to_client::friend_mode::presence;
    packet[4] = static_cast<std::uint8_t>(entries.size());
    auto* output = packet + friendReplyHeaderSize;
    for (const auto& entry : entries) {
        output = WriteU32(output, entry.characterId);
        *output++ = entry.online ? 1 : 0;
    }
    return static_cast<std::uint16_t>(size);
}

bool DecodeFriendRemoval(std::uint8_t row, const std::uint8_t* data, std::size_t size, FriendRemovals& removals)
{
    if (!data || !size) {
        return false;
    }
    const auto count = CClientHandshake::DecodeByte(row, *data++);
    constexpr auto idSize = sizeof(std::uint32_t);
    if (!count || count > removals.ids.size() || size != 1 + count * idSize) {
        return false;
    }
    for (std::size_t index = 0; index < count; ++index) {
        removals.ids[index] = CClientHandshake::DecodeDword(row, data + index * idSize);
    }
    removals.count = count;
    return true;
}

std::uint16_t EncodeFriendRemovalNotice(const FriendRemovals& removals, std::uint8_t* packet, std::size_t capacity)
{
    const auto size = WriteFriendRemovalList(removals, packet, capacity, friendReplyHeaderSize);
    if (size) {
        packet[2] = main_to_client::friends;
        packet[3] = main_to_client::friend_mode::removed;
    }
    return size;
}

std::uint16_t EncodeFriendRemovalRequest(std::uint32_t owner, const FriendRemovals& removals,
                                         std::uint8_t* packet, std::size_t capacity)
{
    constexpr auto headerSize = friendReplyHeaderSize + sizeof(std::uint32_t);
    const auto size = WriteFriendRemovalList(removals, packet, capacity, headerSize);
    if (size) {
        packet[2] = main_to_db::friends;
        WriteU32(packet + 3, owner);
        packet[7] = main_to_db::friend_mode::remove;
    }
    return size;
}

bool DecodeFriendName(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::string& name)
{
    if (!data) {
        return false;
    }
    std::array<char, maxFriendNameField> decoded;
    const auto limit = (std::min)(size, decoded.size());
    for (std::size_t index = 0; index < limit; ++index) {
        decoded[index] = static_cast<char>(CClientHandshake::DecodeByte(row, data[index]));
        if (!decoded[index]) {
            if (IsValidCharacterLookupName(decoded.data(), index)) {
                try {
                    name.assign(decoded.data(), index);
                    return true;
                } catch (const std::bad_alloc&) {
                    return false;
                }
            }
            break;
        }
    }
    return false;
}

bool DecodeFriendLookup(const std::uint8_t* data, std::size_t size, FriendRecord& result)
{
    constexpr std::size_t idSize = sizeof(result.characterId);
    if (!data || size <= idSize || size > idSize + maxFriendNameField || data[size - 1] != 0) {
        return false;
    }
    const auto* name = reinterpret_cast<const char*>(data + idSize);
    const auto length = size - idSize - 1;
    if (std::memchr(name, 0, length) || !IsValidCharacterLookupName(name, length)) {
        return false;
    }
    try {
        result.name.assign(name, length);
    } catch (const std::bad_alloc&) {
        return false;
    }
    result.characterId = ReadU32(data);
    return true;
}

std::uint16_t EncodeFriendLookupRequest(std::uint32_t owner, const std::string& name,
                                         std::uint8_t* packet, std::size_t capacity)
{
    const auto size = WriteNamedPacket(main_to_db::friends, name, 8, packet, capacity);
    if (size) {
        WriteU32(packet + 3, owner);
        packet[7] = main_to_db::friend_mode::lookup;
    }
    return size;
}

std::uint16_t EncodeFriendAddRequest(std::uint32_t owner, const FriendRecord& record,
                                      std::uint8_t* packet, std::size_t capacity)
{
    const auto size = WriteNamedPacket(main_to_db::friends, record.name, 12, packet, capacity);
    if (size) {
        WriteU32(packet + 3, owner);
        packet[7] = main_to_db::friend_mode::add;
        WriteU32(packet + 8, record.characterId);
    }
    return size;
}

std::uint16_t EncodeFriendAdded(const FriendRecord& record, bool online, std::uint8_t* packet, std::size_t capacity)
{
    const auto size = WriteNamedPacket(main_to_client::friends, record.name, 8, packet, capacity, 1);
    if (size) {
        packet[3] = main_to_client::friend_mode::added;
        WriteU32(packet + 4, record.characterId);
        packet[size - 1] = online ? 1 : 0;
    }
    return size;
}

std::uint16_t EncodeFriendAddResult(std::uint8_t result, const std::string& name,
                                    std::uint8_t* packet, std::size_t capacity)
{
    const auto size = WriteNamedPacket(main_to_client::messageWithValue, name, 5, packet, capacity);
    if (size) {
        packet[3] = client_message::friends;
        packet[4] = result;
    }
    return size;
}

} // namespace protocol
} // namespace mainsvrt
