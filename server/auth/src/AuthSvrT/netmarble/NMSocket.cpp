#include "authsvrt/netmarble/NMSocket.h"
#include "authsvrt/auth/ProtocolSocket.h"
#include "authsvrt/net/IOBuffer.h"
#include "authsvrt/net/PeerConnector.h"
#include "authsvrt/protocol/PacketCodec.h"
#include "authsvrt/system/Log.h"

#include <cstring>
#include <memory>
#include <mutex>

namespace authsvrt { namespace netmarble {

namespace {

struct ReleasePeer {
    void operator()(CNMSocket* peer) const
    {
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
        shutdown_lifetime_fixture::Record("netmarble-status-release");
#endif
        peer->Release();
    }
};
using PeerReference = std::unique_ptr<CNMSocket, ReleasePeer>;

std::mutex g_peerLock;
// CStatus reads the native static socket during initialization and after close.
PeerReference g_peer;
using config::CAuthConfig;

void PublishNetmarblePeer(CNMSocket& peer)
{
    peer.AddRef();
    PeerReference previous(&peer);
    std::lock_guard<std::mutex> guard(g_peerLock);
    g_peer.swap(previous);
}

net::CIOSocket* CreateNetmarblePeer(SOCKET socket, net::CPeerConnector& connector)
{
    auto* peer = new CNMSocket(socket, CAuthConfig::s_nNMGameCode, CAuthConfig::s_nNMServerCode, &connector);
    // IDA 0x412C9F resets the static socket's count before association at 0x412CF6.
    PublishNetmarblePeer(*peer);
    return peer;
}

constexpr char kPeerName[] = "<NETMARBLE> Auth Server";
net::CPeerConnector g_connector(kPeerName, 10000, CreateNetmarblePeer);

} // namespace

CNMSocket::CNMSocket(SOCKET socket, std::uint32_t gameCode, std::uint32_t serverCode,
                     net::CPeerConnector* connector)
    : CIOSocket(socket), gameCode_(gameCode), serverCode_(serverCode), connector_(connector)
{
}

#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
CNMSocket::~CNMSocket()
{
    shutdown_lifetime_fixture::Record("netmarble-socket-destructor");
}
#endif

bool CNMSocket::Start()
{
    return (CAuthConfig::s_nSystem & 0x08U) == 0 ||
        g_connector.Start(CAuthConfig::s_strNMAuthSvr.c_str(), CAuthConfig::s_nNMAuthPort);
}

void CNMSocket::Stop()
{
    if ((CAuthConfig::s_nSystem & 0x08U) != 0) g_connector.Stop();
}

LONG CNMSocket::PendingOutput()
{
    std::lock_guard<std::mutex> guard(g_peerLock);
    return g_peer ? g_peer->PendingWrite() : 0;
}

bool CNMSocket::SendFrame(const protocol::NMPACKET& frame)
{
    if (!SocketOpen()) return false;
    auto* buffer = net::CIOBuffer::Alloc();
    std::memcpy(buffer->Data(), &frame, sizeof(frame));
    buffer->SetSize(sizeof(frame));
    // The Netmarble writer at 0x413190 appends each block intact.
    Write(buffer, WriteTail::Append, "CNMSocket::Write %x(%x) err=%d");
    return true;
}

bool CNMSocket::RequestLogin(const protocol::NMPACKET& frame)
{
    CNMSocket* peer;
    {
        std::lock_guard<std::mutex> guard(g_peerLock);
        peer = g_peer.get();
        // IDA 0x412E71 checks the socket handle even while OnCreate is submitting the handshake.
        if (peer == nullptr || !peer->SocketOpen()) return false;
        peer->AddRef();
    }
    const bool submitted = peer->SendFrame(frame);
    peer->Release();
    return submitted;
}

void CNMSocket::OnCreate()
{
    CIOSocket::OnCreate();
    if (connector_ != nullptr) {
        system::LOG_NORMAL("Connected to %s. (IP:%s, Port:%d)", kPeerName,
                           CAuthConfig::s_strNMAuthSvr.c_str(), CAuthConfig::s_nNMAuthPort);
    } else if (SocketOpen()) {
        PublishNetmarblePeer(*this);
    }
    SendFrame(protocol::NetmarbleHandshake(gameCode_, serverCode_));
}

void CNMSocket::OnClose()
{
    if (connector_ != nullptr) connector_->Disconnected(*this);
}

void CNMSocket::ProcessPeerFrame(const protocol::NMPACKET& frame)
{
    protocol::NMUserInfo info;
    std::memcpy(&info, frame.data, sizeof(info));
    const auto release = [](auth::CSocket* socket) { socket->Release(); };
    std::unique_ptr<auth::CSocket, decltype(release)> connection(
        auth::CServer::FindSocket(static_cast<LONG>(info.socketId)), release);
    auto* game = dynamic_cast<auth::CGameSocket*>(connection.get());
    if (game == nullptr) return;

    protocol::PacketReader reader(info.userNumber, sizeof(info.userNumber));
    std::uint32_t clientId, ip, port;
    if (!reader.Dword(clientId) || !reader.Dword(ip) || !reader.Dword(port)) return;

    std::uint8_t result = 0;
    switch (frame.opcode) {
    case 1054: {
        if (std::memchr(info.account, 0, sizeof(info.account)) == nullptr ||
            std::memchr(info.birth, 0, sizeof(info.birth)) == nullptr) return;
        in_addr address{};
        address.s_addr = ip;
        game->OnNetmarbleSuccess(clientId, info.account, info.birth, address, port,
                                (config::CAuthConfig::s_nSystem & 0x80U) != 0);
        return;
    }
    case 1601: result = 2; break;
    case 1603: result = 9; break;
    case 1604: result = 3; break;
    default:
        // IDA 0x4130BA logs the signed opcode and replies with result 0.
        system::LOG_ERR("invalid packet type at CNMSocket::Process Type(%d)",
                        static_cast<std::int32_t>(frame.opcode));
        break;
    }
    game->SendLoginReply(clientId, 0, result, 0, 0, 0);
}

} } // namespace authsvrt::netmarble
