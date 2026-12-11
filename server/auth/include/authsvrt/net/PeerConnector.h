#pragma once

#include "authsvrt/net/IOSocket.h"

#include <mutex>

namespace authsvrt { namespace net {

class CPeerConnector final : public CIOObject {
public:
    using SocketFactory = CIOSocket* (*)(SOCKET, CPeerConnector&);

    CPeerConnector(const char* peerName, DWORD retryDelay, SocketFactory factory);
    bool Start(const char* host, int port);
    void Stop();
    void Disconnected(CIOSocket& socket);

private:
    bool Connect();
    void OnTimer(int generation) override;

    // Initialize and Close can synchronously invoke Disconnected.
    std::recursive_mutex lock_;
    sockaddr_in endpoint_{};
    CIOSocket* peer_ = nullptr;
    const char* const peerName_;
    const DWORD retryDelay_;
    const SocketFactory factory_;
    unsigned int generation_ = 0;
    bool stopped_ = true;
};

} } // namespace authsvrt::net
