#pragma once

#include "dbsvrt/compat/Types.h"
#include "dbsvrt/net/IOObject.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace dbsvrt { namespace net {

class CIOSocket;

class CIOServer : public CIOObject {
public:
    CIOServer();
    virtual ~CIOServer();

    bool Start(u16 port);
    void Stop();
    void Shutdown();
    int Size() const;
    int PendingWrite() const;
    int PendingPacket() const;
    bool IsRunning() const { return running_; }
    void OnSocketClosed(CIOSocket* socket);
    void OnPacketQueued();
    void OnPacketDone();

protected:
    virtual std::unique_ptr<CIOSocket> CreateSocket(SOCKET socket, const sockaddr_in& address);
    virtual void LogError(const char* format, int value);

private:
    void Close();
    void CleanupWinsock();
    void AcceptReady();
    void OnWaitCallback() override;
    void OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped) override;

    SOCKET listenSocket_;
    WSAEVENT acceptEvent_;
    std::atomic<bool> running_;
    std::atomic<int> activeSockets_;
    std::atomic<int> pendingPackets_;
    bool winsockStarted_;
    mutable std::mutex socketsMutex_;
    std::vector<std::unique_ptr<CIOSocket>> sockets_;
};

} } // namespace dbsvrt::net
