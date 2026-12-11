#pragma once

#include "mainsvrt/protocol/CharacterNames.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt {
namespace protocol {

namespace client_to_main {
namespace friend_mode {
constexpr std::uint8_t add = 0;
constexpr std::uint8_t remove = 1;
constexpr std::uint8_t presence = 4;
}
}

namespace main_to_db {
namespace friend_mode {
constexpr std::uint8_t add = 0;
constexpr std::uint8_t remove = 1;
constexpr std::uint8_t lookup = 2;
constexpr std::uint8_t roster = 3;
}
}

namespace db_to_main {
namespace friend_mode {
constexpr std::uint8_t lookup = 2;
constexpr std::uint8_t roster = 3;
}
}

namespace main_to_client {
namespace friend_mode {
constexpr std::uint8_t added = 0;
constexpr std::uint8_t removed = 1;
constexpr std::uint8_t roster = 2;
constexpr std::uint8_t presence = 3;
}
namespace friend_add_notice {
constexpr std::uint8_t full = 0;
constexpr std::uint8_t duplicate = 1;
constexpr std::uint8_t missing = 2;
}
}

constexpr std::size_t maxFriendRows = 30;
constexpr std::size_t maxFriendNameLength = maxCharacterLookupNameLength;
constexpr std::size_t friendReplyHeaderSize = 5;
constexpr std::size_t maxFriendRosterPacketSize =
    friendReplyHeaderSize + maxFriendRows * (sizeof(std::uint32_t) + maxFriendNameLength + 1);
constexpr std::size_t maxFriendPresencePacketSize =
    friendReplyHeaderSize + maxFriendRows * (sizeof(std::uint32_t) + 1);
constexpr std::size_t maxFriendRemovalNoticeSize = friendReplyHeaderSize + maxFriendRows * sizeof(std::uint32_t);
constexpr std::size_t maxFriendRemovalRequestSize = maxFriendRemovalNoticeSize + sizeof(std::uint32_t);
constexpr std::size_t maxFriendAddPacketSize = 12 + maxFriendNameLength + 1;

struct FriendRecord {
    std::uint32_t characterId;
    std::string name;
};

struct FriendPresence {
    std::uint32_t characterId;
    bool online;
};

struct FriendRemovals {
    std::array<std::uint32_t, maxFriendRows> ids;
    std::size_t count;
};

std::array<std::uint8_t, 8> EncodeFriendRosterRequest(std::uint32_t characterId);

bool DecodeFriendRoster(const std::uint8_t* rows, std::size_t size, std::uint8_t count,
                        std::vector<FriendRecord>& roster);
std::uint16_t EncodeFriendRoster(const std::vector<FriendRecord>& roster, std::uint8_t* packet,
                                 std::size_t capacity);
std::uint16_t EncodeFriendPresence(const std::vector<FriendPresence>& entries, std::uint8_t* packet,
                                   std::size_t capacity);
bool DecodeFriendRemoval(std::uint8_t row, const std::uint8_t* data, std::size_t size, FriendRemovals& removals);
std::uint16_t EncodeFriendRemovalNotice(const FriendRemovals& removals, std::uint8_t* packet, std::size_t capacity);
std::uint16_t EncodeFriendRemovalRequest(std::uint32_t owner, const FriendRemovals& removals,
                                         std::uint8_t* packet, std::size_t capacity);
bool DecodeFriendName(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::string& name);
bool DecodeFriendLookup(const std::uint8_t* data, std::size_t size, FriendRecord& result);
std::uint16_t EncodeFriendLookupRequest(std::uint32_t owner, const std::string& name,
                                         std::uint8_t* packet, std::size_t capacity);
std::uint16_t EncodeFriendAddRequest(std::uint32_t owner, const FriendRecord& record,
                                      std::uint8_t* packet, std::size_t capacity);
std::uint16_t EncodeFriendAdded(const FriendRecord& record, bool online, std::uint8_t* packet, std::size_t capacity);
std::uint16_t EncodeFriendAddResult(std::uint8_t result, const std::string& name,
                                    std::uint8_t* packet, std::size_t capacity);

} // namespace protocol
} // namespace mainsvrt
