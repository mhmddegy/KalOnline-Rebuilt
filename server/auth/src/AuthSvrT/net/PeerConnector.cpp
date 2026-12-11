#include "authsvrt/net/PeerConnector.h"
#include "authsvrt/system/Log.h"

#include <memory>
#include <new>

namespace authsvrt { namespace net {

CPeerConnector::CPeerConnector(const char* peerName, DWORD retryDelay, SocketFactory factory)
    : peerName_(peerName), retryDelay_(retryDelay), factory_(factory)
{
}

bool CPeerConnector::Start(const char* host, int port)
{
    std::lock_guard<std::recursive_mutex> guard(lock_);
    if (!stopped_) return peer_ != nullptr;
    if (peer_ != nullptr) return false;

    endpoint_.sin_family = AF_INET;
    // Preserve the original Winsock IPv4 parser, including legacy numeric address forms.
#pragma warning(suppress: 4996)
    endpoint_.sin_addr.s_addr = inet_addr(host);
    endpoint_.sin_port = htons(static_cast<u_short>(port));
    stopped_ = false;
    if (Connect()) return true;
    stopped_ = true;
    return false;
}

bool CPeerConnector::Connect()
{
    const SOCKET socket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (socket == INVALID_SOCKET) {
        system::LOG_ERR("Can't connect to %s", peerName_);
        return false;
    }
    sockaddr_in local{};
    local.sin_family = AF_INET;
    bind(socket, reinterpret_cast<const sockaddr*>(&local), sizeof(local));
    if (connect(socket, reinterpret_cast<const sockaddr*>(&endpoint_), sizeof(endpoint_)) == SOCKET_ERROR) {
        system::LOG_ERR("Can't connect to %s", peerName_);
        closesocket(socket);
        return false;
    }

    CIOSocket* connection;
    try {
        connection = factory_(socket, *this);
    } catch (const std::bad_alloc&) {
        closesocket(socket);
        return false;
    }
    const auto release = [](CIOSocket* peer) { peer->Release(); };
    std::unique_ptr<CIOSocket, decltype(release)> initializing(connection, release);
    connection->AddRef();
    peer_ = connection;
    connection->Initialize();
    return true;
}

void CPeerConnector::Stop()
{
    std::lock_guard<std::recursive_mutex> guard(lock_);
    stopped_ = true;
    ++generation_;
    if (peer_ != nullptr) peer_->CloseSocket(CIOSocket::CloseMode::Direct);
}

void CPeerConnector::Disconnected(CIOSocket& socket)
{
    std::lock_guard<std::recursive_mutex> guard(lock_);
    if (peer_ != &socket) return;
    peer_ = nullptr;
    socket.Release();
    if (!stopped_) {
        system::LOG_ERR("Connection closed from %s", peerName_);
        AddTimer(retryDelay_, static_cast<int>(generation_));
    }
}

void CPeerConnector::OnTimer(int generation)
{
    std::lock_guard<std::recursive_mutex> guard(lock_);
    if (stopped_ || static_cast<unsigned int>(generation) != generation_ || peer_ != nullptr) return;
    if (!Connect()) AddTimer(retryDelay_, generation);
}

} } // namespace authsvrt::net
