#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {

class CServerRandom;
struct CMainConfig;

class CClientHandshake {
public:
    struct Greeting {
        std::array<std::uint8_t, 27> bytes;
        std::int32_t challenge;
        std::uint8_t row;
    };
    enum class CloseReason : std::uint8_t {
        WorldEntryDeclined = 0,
        InvalidMailAttachment = 1,
        InvalidMerchantPrice = 1,
        InvalidFriendRoster = 1,
        AuthKick = 3,
        ClockDifference = 4,
        Capacity = 6,
        CharacterRestored = 9,
        Version = 10
    };
    using CloseReply = std::array<std::uint8_t, 4>;
    using Keepalive = std::array<std::uint8_t, 3>;

    static std::uint8_t EncodeByte(std::uint8_t row, std::uint8_t value);
    static std::uint8_t DecodeByte(std::uint8_t row, std::uint8_t value);
    static std::uint32_t DecodeDword(std::uint8_t row, const std::uint8_t* bytes);
    static CloseReply MakeCloseReply(std::uint8_t row, CloseReason reason);
    static Keepalive MakeKeepalive(std::uint8_t row);
    static Greeting MakeGreeting(const CMainConfig& config, std::uint32_t serverStarted, CServerRandom& random);
};

} // namespace mainsvrt
