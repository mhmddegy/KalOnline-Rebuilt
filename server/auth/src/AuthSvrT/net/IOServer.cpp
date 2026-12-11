#include "authsvrt/net/IOServer.h"
#include "authsvrt/system/Log.h"

#include <mutex>
#include <new>

namespace authsvrt { namespace net {

namespace listener_api {
#ifdef AUTHSVRT_LISTENER_FIXTURE
int listen(SOCKET socket, int backlog);
WSAEVENT WSACreateEvent();
int WSAEventSelect(SOCKET socket, WSAEVENT event, long networkEvents);
#else
using ::listen;
using ::WSACreateEvent;
using ::WSAEventSelect;
#endif
}

namespace {

// Stop must exclude accept and initialization before the accepted-socket registry is drained.
std::mutex g_acceptLock;
#ifdef AUTHSVRT_ODBC_FIXTURE
CIOServer::BeforeInitializeFixture g_beforeInitialize = nullptr;
void* g_acceptContext = nullptr;
#endif

} // namespace

CIOServer::CIOServer()
    : m_socket(static_cast<LONG>(INVALID_SOCKET)), m_acceptEvent(WSA_INVALID_EVENT)
{
}

CIOServer::~CIOServer()
{
    Close();
}

bool CIOServer::Start(int port)
{
    if (ListeningSocket() != INVALID_SOCKET || m_acceptEvent != WSA_INVALID_EVENT) return false;

    const SOCKET listener = socket(AF_INET, SOCK_STREAM, 0);
    if (listener == INVALID_SOCKET) {
        system::LOG_ERR("socket error %d", WSAGetLastError());
        return false;
    }
    m_socket = static_cast<LONG>(listener);

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<u_short>(port));
    if (bind(listener, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) != 0) {
        system::LOG_ERR("bind error %d", WSAGetLastError());
        Close();
        return false;
    }
    if (listener_api::listen(listener, 5) != 0) {
        system::LOG_ERR("listen error %d", WSAGetLastError());
        Close();
        return false;
    }

    m_acceptEvent = listener_api::WSACreateEvent();
    // IDA 0x40F33D–0x40F370 branches only on the wait registration result.
    listener_api::WSAEventSelect(listener, m_acceptEvent, FD_ACCEPT);
    if (!RegisterWait(m_acceptEvent)) {
        system::LOG_ERR("RegisterWait error on port %d", port);
        Close();
        return false;
    }
    return true;
}

void CIOServer::Stop()
{
    std::lock_guard<std::mutex> guard(g_acceptLock);
    const auto listener = static_cast<SOCKET>(
        InterlockedExchange(&m_socket, static_cast<LONG>(INVALID_SOCKET)));
    if (listener != INVALID_SOCKET) closesocket(listener);
}

#ifdef AUTHSVRT_ODBC_FIXTURE
void CIOServer::SetBeforeInitializeFixture(BeforeInitializeFixture observer, void* context)
{
    std::lock_guard<std::mutex> guard(g_acceptLock);
    g_beforeInitialize = observer;
    g_acceptContext = context;
}
#endif

void CIOServer::Close()
{
    Stop();
    if (m_acceptEvent != WSA_INVALID_EVENT) {
        WSACloseEvent(m_acceptEvent);
        m_acceptEvent = WSA_INVALID_EVENT;
    }
}

void CIOServer::OnWaitCallback()
{
    WSAResetEvent(m_acceptEvent);
    PostObject(0);
}

void CIOServer::OnIOCallback(BOOL, DWORD, OVERLAPPED*)
{
    std::lock_guard<std::mutex> guard(g_acceptLock);
    const SOCKET listener = ListeningSocket();
    if (listener == INVALID_SOCKET) return;

    sockaddr_in address{};
    int length = sizeof(address);
    const SOCKET accepted = accept(listener, reinterpret_cast<sockaddr*>(&address), &length);
    if (accepted == INVALID_SOCKET) {
        const int error = WSAGetLastError();
        if (error != WSAEWOULDBLOCK && ListeningSocket() != INVALID_SOCKET) {
            system::LOG_ERR("accept error: %d", error);
        }
        return;
    }

    CIOSocket* connection;
    try {
        connection = CreateSocket(accepted, address);
    } catch (const std::bad_alloc&) {
        closesocket(accepted);
        return;
    }
    if (connection == nullptr) {
        closesocket(accepted);
        return;
    }
#ifdef AUTHSVRT_ODBC_FIXTURE
    if (g_beforeInitialize) g_beforeInitialize(*this, *connection, g_acceptContext);
#endif
    connection->Initialize();
    connection->Release();
}

} } // namespace authsvrt::net
