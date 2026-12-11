#include <winsock2.h>

#include "authsvrt/protocol/BillingPacket.h"

#include <cstdio>
#include <cstring>

namespace authsvrt { namespace protocol {
namespace {

bool BuildBillingSessionFrame(BILLINGPACKET& frame, BillingOpcode opcode, const char* session,
                              const char* countryCode, const char* account, const char* ip, std::uint32_t gameNo)
{
    const auto accountLength = std::strlen(account);
    const auto ipLength = std::strlen(ip);
    if (accountLength >= sizeof(frame.userId) || ipLength >= sizeof(frame.userIp)) return false;

    frame = {};
    frame.opcode = htonl(static_cast<std::uint32_t>(opcode));
    std::strncpy(frame.session, session, sizeof(frame.session));
    std::strncpy(frame.userCountryCode, countryCode, sizeof(frame.userCountryCode));
    std::memcpy(frame.userId, account, accountLength);
    std::memcpy(frame.userIp, ip, ipLength);
    frame.gameNo = htonl(gameNo);
    return true;
}

} // namespace

BILLINGPACKET BillingStartupFrame(BillingOpcode opcode, std::uint32_t gameNo)
{
    BILLINGPACKET frame{};
    frame.opcode = htonl(static_cast<std::uint32_t>(opcode));
    std::memcpy(frame.gameServer, "kal", sizeof("kal"));
    frame.gameNo = htonl(gameNo);
    return frame;
}

bool BuildBillingLoginFrame(BILLINGPACKET& frame, const char* session, const char* countryCode,
                            std::int32_t uid, const char* account, const char* ip, std::uint32_t gameNo)
{
    if (!BuildBillingSessionFrame(frame, BillingOpcode::Login, session, countryCode, account, ip, gameNo)) {
        return false;
    }
    std::snprintf(frame.userNumber, sizeof(frame.userNumber), "%d", uid);
    return true;
}

bool BuildBillingGameEndFrame(BILLINGPACKET& frame, const char* session, const char* countryCode,
                             const char* account, const char* ip, std::uint32_t gameNo)
{
    return BuildBillingSessionFrame(frame, BillingOpcode::GameEnd, session, countryCode, account, ip, gameNo);
}

} } // namespace authsvrt::protocol
