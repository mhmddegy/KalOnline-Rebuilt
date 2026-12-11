#include "authsvrt/billing/BillingSocket.h"
#include "authsvrt/auth/ProtocolSocket.h"
#include "authsvrt/net/IOBuffer.h"
#include "authsvrt/net/PeerConnector.h"
#include "authsvrt/system/Log.h"

#include <cstring>
#include <memory>
#include <mutex>
#include <ws2tcpip.h>

namespace authsvrt { namespace billing {
namespace {

std::mutex g_peerLock;
CBillingSocket* g_peer = nullptr;
using config::CAuthConfig;

net::CIOSocket* CreateBillingPeer(SOCKET socket, net::CPeerConnector& connector)
{
    return new CBillingSocket(socket, CAuthConfig::s_strBillingCCode, CAuthConfig::s_nBillingGameNo, &connector);
}

constexpr char kPeerName[] = "<Billing> Server";
net::CPeerConnector g_connector(kPeerName, 5000, CreateBillingPeer);

} // namespace

CBillingSocket::CBillingSocket(SOCKET socket, const std::string& countryCode, std::uint32_t gameNo,
                               net::CPeerConnector* connector)
    : CIOSocket(socket), countryCode_(countryCode), gameNo_(gameNo), connector_(connector)
{
}

#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
CBillingSocket::~CBillingSocket()
{
    shutdown_lifetime_fixture::Record("billing-socket-destructor");
}
#endif

bool CBillingSocket::Start()
{
    return (CAuthConfig::s_nSystem & 0x88U) != 0x88U ||
        g_connector.Start(CAuthConfig::s_strBillingSvr.c_str(), CAuthConfig::s_nBillingPort);
}

void CBillingSocket::Stop()
{
    if ((CAuthConfig::s_nSystem & 0x88U) == 0x88U) g_connector.Stop();
}

void CBillingSocket::SendFrame(const protocol::BILLINGPACKET& frame)
{
    auto* buffer = net::CIOBuffer::Alloc();
    std::memcpy(buffer->Data(), &frame, sizeof(frame));
    buffer->SetSize(sizeof(frame));
    // The Billing writer at 0x4047E0 appends each block intact.
    Write(buffer, WriteTail::Append, "CBillingSocket::Write %x(%x) err=%d");
}

bool CBillingSocket::SendLogin(const char* session, std::int32_t uid, const char* account, in_addr address)
{
    if (!SocketOpen()) return false;

    char ip[INET_ADDRSTRLEN];
    protocol::BILLINGPACKET frame;
    if (InetNtopA(AF_INET, &address, ip, sizeof(ip)) == nullptr ||
        !protocol::BuildBillingLoginFrame(frame, session, countryCode_.c_str(), uid, account, ip, gameNo_)) {
        return false;
    }
    SendFrame(frame);
    return true;
}

void CBillingSocket::GameEnd(const char* session, const char* account, in_addr address)
{
    const auto release = [](CBillingSocket* socket) { socket->Release(); };
    std::unique_ptr<CBillingSocket, decltype(release)> peer(AcquirePeer(), release);
    if (peer == nullptr) return;

    char ip[INET_ADDRSTRLEN];
    protocol::BILLINGPACKET frame;
    if (InetNtopA(AF_INET, &address, ip, sizeof(ip)) != nullptr &&
        protocol::BuildBillingGameEndFrame(frame, session, peer->countryCode_.c_str(), account, ip, peer->gameNo_)) {
        peer->SendFrame(frame);
    }
}

void CBillingSocket::OnCreate()
{
    CIOSocket::OnCreate();
    if (connector_ != nullptr) {
        system::LOG_NORMAL("Connected to %s. (IP:%s, Port:%d)", kPeerName,
                           CAuthConfig::s_strBillingSvr.c_str(), CAuthConfig::s_nBillingPort);
    }
    using protocol::BillingOpcode;
    SendFrame(protocol::BillingStartupFrame(BillingOpcode::Startup12, gameNo_));
    SendFrame(protocol::BillingStartupFrame(BillingOpcode::Startup4, gameNo_));
    std::lock_guard<std::mutex> guard(g_peerLock);
    if (SocketOpen()) g_peer = this;
}

void CBillingSocket::OnClose()
{
    {
        std::lock_guard<std::mutex> guard(g_peerLock);
        if (g_peer == this) g_peer = nullptr;
    }
    if (connector_ != nullptr) connector_->Disconnected(*this);
}

CBillingSocket* CBillingSocket::AcquirePeer()
{
    std::lock_guard<std::mutex> guard(g_peerLock);
    if (g_peer == nullptr || !g_peer->SocketOpen()) return nullptr;
    g_peer->AddRef();
    return g_peer;
}

bool CBillingSocket::RequestLogin(const char* account, const CBillingLogin::Pending& login)
{
    char session[33];
    const auto result = CBillingLogin::Queue(account, login, session);
    if (result == CBillingLogin::QueueResult::Duplicate) return true;
    if (result == CBillingLogin::QueueResult::SessionError) return false;
    SendLogin(session, login.uid, account, login.address);
    return true;
}

void CBillingSocket::OnLoginReply(const protocol::BILLINGPACKET& frame, std::int32_t result)
{
    if (std::memchr(frame.userId, 0, sizeof(frame.userId)) == nullptr) return;
    CBillingLogin::Pending login{};
    if (!CBillingLogin::Take(frame.userId, login)) return;
    if (result != 0) return;

    const auto release = [](auth::CSocket* socket) { socket->Release(); };
    std::unique_ptr<auth::CSocket, decltype(release)> connection(auth::CServer::FindSocket(login.socketId), release);
    auto* game = dynamic_cast<auth::CGameSocket*>(connection.get());
    if (game != nullptr) {
        game->CompleteBillingLogin(login.clientId, login.uid, login.address, login.port, login.type, frame);
    }
}

void CBillingSocket::ProcessPeerFrame(const protocol::BILLINGPACKET& frame)
{
    const auto opcode = static_cast<std::int32_t>(ntohl(frame.opcode));
    switch (opcode) {
    case 3:
    case 5:
    case 6:
        return;
    case static_cast<std::int32_t>(protocol::BillingOpcode::Login):
        OnLoginReply(frame, static_cast<std::int32_t>(ntohl(frame.result)));
        return;
    default:
        // IDA 0x4044CB passes the host-order opcode to LOG_ERR.
        system::LOG_ERR("invalid packet type at CBillingSocket::Process Type(%d)", opcode);
        return;
    }
}

} } // namespace authsvrt::billing
