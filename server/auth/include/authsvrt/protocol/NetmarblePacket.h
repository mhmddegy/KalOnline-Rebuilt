#pragma once

#include <cstddef>
#include <cstdint>

namespace authsvrt { namespace protocol {

#pragma pack(push, 1)
struct NMPACKET {
    std::uint32_t opcode;
    std::uint32_t payloadSize;
    std::uint8_t data[248];
};

struct NMUserInfo {
    std::uint32_t socketId;
    char account[16];
    char password[10];
    std::int16_t sex;
    std::int16_t character[26];
    std::uint32_t currentUsers;
    char description[62];
    std::uint8_t userNumber[32];
    char idState;
    char birth[7];
    std::uint8_t padding[2];
};
#pragma pack(pop)

static_assert(sizeof(NMPACKET) == 256 && offsetof(NMPACKET, data) == 8, "NMPACKET layout");
static_assert(sizeof(NMUserInfo) == 192 && offsetof(NMUserInfo, userNumber) == 0x96, "USERINFO layout");

NMPACKET NetmarbleHandshake(std::uint32_t gameCode, std::uint32_t serverCode);
bool NetmarbleLoginFrame(NMPACKET& packet, std::uint32_t socketId, std::uint32_t currentUsers,
                        std::uint32_t clientId, std::uint32_t address, std::uint32_t port,
                        const char* account, const char* password);

} } // namespace authsvrt::protocol
