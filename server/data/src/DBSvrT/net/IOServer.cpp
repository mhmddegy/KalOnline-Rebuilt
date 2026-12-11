#include "dbsvrt/net/IOServer.h"

#include "dbsvrt/net/IOSocket.h"

#include <utility>

namespace dbsvrt { namespace net {

CIOServer::CIOServer()
    : listenSocket_(INVALID_SOCKET), acceptEvent_(WSA_INVALID_EVENT), running_(false), activeSockets_(0), pendingPackets_(0), winsockStarted_(false)
{
}

CIOServer::~CIOServer()
{
    Stop();
    Shutdown();
}

bool CIOServer::Start(u16 port)
{
    WSADATA data = {};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
    winsockStarted_ = true;

    listenSocket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket_ == INVALID_SOCKET) {
        LogError("socket error %d", WSAGetLastError());
        Close();
        CleanupWinsock();
        return false;
    }

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);

    if (bind(listenSocket_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR) {
        LogError("bind error %d", WSAGetLastError());
        Close();
        CleanupWinsock();
        return false;
    }
    if (listen(listenSocket_, 5) == SOCKET_ERROR) {
        LogError("listen error %d", WSAGetLastError());
        Close();
        CleanupWinsock();
        return false;
    }

    acceptEvent_ = WSACreateEvent();
    WSAEventSelect(listenSocket_, acceptEvent_, FD_ACCEPT);

    running_ = true;
    if (!RegisterWait(acceptEvent_)) {
        running_ = false;
        LogError("RegisterWait error on port %d", port);
        Close();
        CleanupWinsock();
        return false;
    }
    return true;
}

void CIOServer::Stop()
{
    running_ = false;
    if (listenSocket_ != INVALID_SOCKET) {
        const SOCKET closing = listenSocket_;
        listenSocket_ = INVALID_SOCKET;
        closesocket(closing);
    }
    if (acceptEvent_ != WSA_INVALID_EVENT) {
        WSASetEvent(acceptEvent_);
    }

    Close();
}

void CIOServer::Shutdown()
{
    std::lock_guard<std::mutex> guard(socketsMutex_);
    for (std::vector<std::unique_ptr<CIOSocket>>::iterator it = sockets_.begin(); it != sockets_.end(); ++it) {
        if (*it) {
            (*it)->Close();
        }
    }
    sockets_.clear();
    CleanupWinsock();
}

int CIOServer::Size() const
{
    return activeSockets_.load();
}

int CIOServer::PendingWrite() const
{
    int pending = 0;
    std::lock_guard<std::mutex> guard(socketsMutex_);
    for (std::vector<std::unique_ptr<CIOSocket>>::const_iterator it = sockets_.begin(); it != sockets_.end(); ++it) {
        if (*it) {
            pending += static_cast<int>((*it)->PendingWriteSize());
        }
    }
    return pending;
}

int CIOServer::PendingPacket() const
{
    return pendingPackets_.load();
}

void CIOServer::OnSocketClosed(CIOSocket*)
{
    const int previous = activeSockets_.fetch_sub(1);
    if (previous <= 0) {
        activeSockets_ = 0;
    }
}

void CIOServer::OnPacketQueued()
{
    pendingPackets_.fetch_add(1);
}

void CIOServer::OnPacketDone()
{
    const int previous = pendingPackets_.fetch_sub(1);
    if (previous <= 0) {
        pendingPackets_ = 0;
    }
}

void CIOServer::CleanupWinsock()
{
    if (winsockStarted_) {
        WSACleanup();
        winsockStarted_ = false;
    }
}

void CIOServer::Close()
{
    if (listenSocket_ != INVALID_SOCKET) {
        closesocket(listenSocket_);
        listenSocket_ = INVALID_SOCKET;
    }
    if (acceptEvent_ != WSA_INVALID_EVENT) {
        WSACloseEvent(acceptEvent_);
        acceptEvent_ = WSA_INVALID_EVENT;
    }
}

std::unique_ptr<CIOSocket> CIOServer::CreateSocket(SOCKET socket, const sockaddr_in&)
{
    std::unique_ptr<CIOSocket> client(new CIOSocket());
    client->Attach(socket);
    return client;
}

void CIOServer::LogError(const char*, int)
{
}

void CIOServer::AcceptReady()
{
    sockaddr_in clientAddress = {};
    int addressLength = sizeof(clientAddress);
    const SOCKET client = accept(listenSocket_, reinterpret_cast<sockaddr*>(&clientAddress), &addressLength);
    if (client == INVALID_SOCKET) {
        if (WSAGetLastError() != WSAEWOULDBLOCK && listenSocket_ != INVALID_SOCKET) {
            LogError("accept error: %d", WSAGetLastError());
        }
        return;
    }

    std::unique_ptr<CIOSocket> socket = CreateSocket(client, clientAddress);
    if (socket) {
        socket->SetOwner(this);
        CIOSocket* rawSocket = socket.get();
        {
            std::lock_guard<std::mutex> guard(socketsMutex_);
            activeSockets_.fetch_add(1);
            sockets_.push_back(std::move(socket));
        }
        rawSocket->Initialize();
    } else {
        closesocket(client);
    }
}

void CIOServer::OnWaitCallback()
{
    if (!running_ || acceptEvent_ == WSA_INVALID_EVENT) return;
    WSAResetEvent(acceptEvent_);
    PostObject(0);
}

void CIOServer::OnIOCallback(BOOL, DWORD, OVERLAPPED*)
{
    if (running_) {
        AcceptReady();
    }
}

} } // namespace dbsvrt::net
