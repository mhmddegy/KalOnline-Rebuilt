#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt {

namespace protocol {

namespace login_result {
constexpr std::uint8_t error = 0;
constexpr std::uint8_t accepted = 1;
constexpr std::uint8_t invalidAccount = 2;
constexpr std::uint8_t invalidPassword = 3;
constexpr std::uint8_t tryLater = 9;
}

namespace logout_reason {
constexpr std::uint8_t connectionClosed = 0;
constexpr std::uint8_t invalidMailAttachment = 1;
constexpr std::uint8_t invalidFriendRoster = 1;
constexpr std::uint8_t authKick = 3;
constexpr std::uint8_t clockDifference = 4;
constexpr std::uint8_t loginAbandoned = 7;
}

namespace character_load_result {
constexpr std::uint8_t loaded = 1;
constexpr std::uint8_t guildMismatch = 2;
}

} // namespace protocol

struct ClientEndpoint {
    std::uint32_t address;
    std::uint16_t port;
};

struct AuthLoginResult {
    std::uint32_t sessionId;
    std::uint32_t accountId;
    std::uint8_t answer;
    std::uint8_t authType;
    std::uint32_t expiration;
    std::uint32_t customerId;
};

struct AuthLogout {
    std::uint32_t sessionId;
    std::uint32_t accountId;
    ClientEndpoint endpoint;
    std::uint8_t authType;
    std::uint32_t customerId;
    std::uint32_t loginTime;
    std::uint32_t logoutTime;
    std::uint8_t reason;
};

struct AuthRelogin {
    std::uint32_t sessionId;
    std::uint32_t accountId;
    ClientEndpoint endpoint;
    std::uint8_t authType;
    std::uint32_t expiration;
};

struct DbCharacterRoster {
    std::uint32_t sessionId;
    std::uint8_t count;
    bool deleted;
    const std::uint8_t* records;
    std::size_t size;
};

struct DbCharacterLoadResult {
    std::uint32_t sessionId;
    std::uint8_t outcome;
    // The DB peer retains the bytes while invoking the result callback.
    const std::uint8_t* body;
    std::size_t size;
};

struct SavedDestination {
    std::string name;
    std::uint8_t map;
    std::uint32_t x;
    std::uint32_t y;
    std::uint32_t z;
};

struct DbSavedDestinations {
    std::uint32_t requestId;
    std::vector<SavedDestination> entries;
};

struct DbSavedDestinationCreateResult {
    std::uint32_t characterId;
    bool saved;
    // The NUL-terminated name is borrowed from the DB frame during dispatch.
    const char* name;
    std::size_t nameSize;
};

using ShortcutKeys = std::array<std::uint8_t, 40>;

struct DbShortcutReply {
    std::uint32_t characterId;
    bool available;
    ShortcutKeys keys;
};

struct DbFriendRoster {
    std::uint32_t characterId;
    std::uint8_t count;
    // The row view is valid during the DB dispatch callback.
    const std::uint8_t* rows;
    std::size_t size;
};

struct DbFriendLookup {
    std::uint32_t characterId;
    const std::uint8_t* payload;
    std::size_t size;
};

struct DbMailboxReply {
    std::uint32_t characterId;
    std::uint32_t lastItemId;
    std::uint8_t mode;
    // The payload view is valid during the DB dispatch callback.
    const std::uint8_t* payload;
    std::size_t size;
};

} // namespace mainsvrt
