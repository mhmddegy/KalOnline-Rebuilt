#pragma once

#include "authsvrt/net/IOSocket.h"
#include "authsvrt/protocol/NetmarblePacket.h"

namespace authsvrt { namespace auth { struct PacketJobs; } }
namespace authsvrt { namespace net { class CPeerConnector; } }

namespace authsvrt { namespace netmarble {

class CNMSocket : public net::CIOSocket {
public:
    CNMSocket(SOCKET socket, std::uint32_t gameCode, std::uint32_t serverCode,
              net::CPeerConnector* connector = nullptr);
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
    ~CNMSocket() override;
#endif
    static bool Start();
    static void Stop();
    static LONG PendingOutput();
    bool SendFrame(const protocol::NMPACKET& frame);
    static bool RequestLogin(const protocol::NMPACKET& frame);

protected:
    void OnRead() override;

private:
    friend struct auth::PacketJobs;
    static void ProcessPeerFrame(const protocol::NMPACKET& frame);
    void OnCreate() override;
    void OnClose() override;

    std::uint32_t gameCode_;
    std::uint32_t serverCode_;
    net::CPeerConnector* connector_;
};

} } // namespace authsvrt::netmarble
