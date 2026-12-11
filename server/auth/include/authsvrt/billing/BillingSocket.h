#pragma once

#include "authsvrt/billing/BillingLogin.h"
#include "authsvrt/net/IOSocket.h"
#include "authsvrt/protocol/BillingPacket.h"

#include <string>

namespace authsvrt { namespace auth { class CGameSocket; struct PacketJobs; } }
namespace authsvrt { namespace net { class CPeerConnector; } }

namespace authsvrt { namespace billing {

class CBillingSocket : public net::CIOSocket {
public:
    CBillingSocket(SOCKET socket, const std::string& countryCode, std::uint32_t gameNo,
                   net::CPeerConnector* connector = nullptr);
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
    ~CBillingSocket() override;
#endif
    static bool Start();
    static void Stop();
    bool SendLogin(const char* session, std::int32_t uid, const char* account, in_addr address);
    static void GameEnd(const char* session, const char* account, in_addr address);

protected:
    void OnRead() override;

private:
    friend class auth::CGameSocket;
    friend struct auth::PacketJobs;
    static CBillingSocket* AcquirePeer();
    bool RequestLogin(const char* account, const CBillingLogin::Pending& login);
    void OnCreate() override;
    void OnClose() override;
    static void ProcessPeerFrame(const protocol::BILLINGPACKET& frame);
    static void OnLoginReply(const protocol::BILLINGPACKET& frame, std::int32_t result);
    void SendFrame(const protocol::BILLINGPACKET& frame);

    std::string countryCode_;
    std::uint32_t gameNo_;
    net::CPeerConnector* connector_;
};

} } // namespace authsvrt::billing
