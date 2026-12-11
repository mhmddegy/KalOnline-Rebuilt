#pragma once

#include <cstddef>
#include <cstdint>

namespace authsvrt { namespace protocol {

enum class BillingOpcode : std::uint32_t {
    GameEnd = 2,
    Startup4 = 4,
    Login = 8,
    Startup12 = 12
};

#pragma pack(push, 1)
struct BILLINGPACKET {
    std::uint32_t opcode;
    std::uint32_t result;
    char gameServer[32];
    char session[32];
    char userCountryCode[4];
    char userNumber[20];
    char userId[40];
    char userIp[24];
    char userGender;
    char userStatus[3];
    char userPayType[4];
    std::uint32_t userAge;
    std::uint32_t gameNo;
    char billPayType[2];
    char billMethod[2];
    char billExpire[12];
    std::uint32_t billRemain;
};
#pragma pack(pop)

static_assert(sizeof(BILLINGPACKET) == 196, "BILLINGPACKET size");
static_assert(offsetof(BILLINGPACKET, session) == 0x28, "Billing session offset");
static_assert(offsetof(BILLINGPACKET, userId) == 0x60, "Billing account offset");
static_assert(offsetof(BILLINGPACKET, gameNo) == 0xAC, "Billing game number offset");

BILLINGPACKET BillingStartupFrame(BillingOpcode opcode, std::uint32_t gameNo);
bool BuildBillingLoginFrame(BILLINGPACKET& frame, const char* session, const char* countryCode,
                            std::int32_t uid, const char* account, const char* ip, std::uint32_t gameNo);
bool BuildBillingGameEndFrame(BILLINGPACKET& frame, const char* session, const char* countryCode,
                             const char* account, const char* ip, std::uint32_t gameNo);

} } // namespace authsvrt::protocol
