#pragma once

#include "authsvrt/net/IOSocket.h"

namespace authsvrt { namespace net {

class CIOServer : public CIOObject {
public:
    CIOServer();
    ~CIOServer() override;

    bool Start(int port);
    // Keep the listener object and its event alive until the runtime has joined its workers.
    void Stop();
#ifdef AUTHSVRT_ODBC_FIXTURE
    using BeforeInitializeFixture = void (*)(CIOServer&, CIOSocket&, void*);
    static void SetBeforeInitializeFixture(BeforeInitializeFixture observer, void* context);
#endif

protected:
    SOCKET ListeningSocket() const { return static_cast<SOCKET>(m_socket); }
    virtual CIOSocket* CreateSocket(SOCKET socket, const sockaddr_in& address) = 0;

private:
    void Close();
    void OnWaitCallback() override;
    void OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped) override;

    volatile LONG m_socket;
    WSAEVENT m_acceptEvent;
};

static_assert(sizeof(CIOServer) == 0x18, "CIOServer must retain its original Win32 layout");

} } // namespace authsvrt::net
