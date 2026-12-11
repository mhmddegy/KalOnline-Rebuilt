#include "authsvrt/net/IOSocket.h"
#include "authsvrt/net/IOBuffer.h"
#include "authsvrt/system/IOException.h"
#include "authsvrt/system/Log.h"

#include <cstring>
#include <intrin.h>

namespace authsvrt { namespace net {

namespace socket_receive_api {
#ifdef AUTHSVRT_SOCKET_RECEIVE_FIXTURE
int WSARecv(SOCKET socket, LPWSABUF buffers, DWORD count, LPDWORD received, LPDWORD flags,
            LPWSAOVERLAPPED overlapped, LPWSAOVERLAPPED_COMPLETION_ROUTINE completion);
#else
using ::WSARecv;
#endif
}

#ifdef AUTHSVRT_SOCKET_WRITE_FIXTURE
namespace socket_write_fixture {
void ObserveSendFailure(SOCKET socket, const WSABUF& data, DWORD error);
}
#endif
#ifdef AUTHSVRT_BEFORE_SEND_FIXTURE
namespace socket_write_fixture {
void ObserveBeforeSend();
}
#endif

CIOSocket::CIOSocket(SOCKET socket) : m_socket(static_cast<LONG>(socket)),
    m_lockEip{}, m_readOverlap{}, m_writeOverlap{}, m_readBuffer(nullptr),
    m_writeHead(nullptr), m_writeTail(nullptr), m_pendingWrite(0)
{
    InitializeCriticalSection(&m_lock);
    if (socket != INVALID_SOCKET) AddRef();
    try {
        m_readBuffer = CIOBuffer::Alloc();
    } catch (...) {
        DeleteCriticalSection(&m_lock);
        throw;
    }
}

CIOSocket::~CIOSocket()
{
    m_readBuffer->Release();
    while (m_writeHead != nullptr) {
        CIOBuffer* buffer = m_writeHead;
        m_writeHead = buffer->m_next;
        buffer->Free();
    }
    if (m_lockEip[0] != 0) system::EBREAK();
    DeleteCriticalSection(&m_lock);
}

void CIOSocket::Initialize()
{
    const SOCKET socket = static_cast<SOCKET>(m_socket);
    if (!Associate(socket)) {
        Close();
        return;
    }

    const int zero = 0;
    const char* value = reinterpret_cast<const char*>(&zero);
    setsockopt(socket, SOL_SOCKET, SO_RCVBUF, value, sizeof(zero));
    setsockopt(socket, SOL_SOCKET, SO_SNDBUF, value, sizeof(zero));
    OnCreate();
}

void CIOSocket::Close()
{
    CloseSocket(CloseMode::Abortive);
}

void CIOSocket::GracefulClose()
{
    CloseSocket(CloseMode::Graceful);
}

void CIOSocket::CloseSocket(CloseMode mode)
{
    const SOCKET socket = static_cast<SOCKET>(InterlockedExchange(&m_socket, static_cast<LONG>(INVALID_SOCKET)));
    if (socket == INVALID_SOCKET) return;

    if (mode == CloseMode::Direct) {
        // Billing and Netmarble Stop close the handle with its existing socket options.
        closesocket(socket);
        OnClose();
        Release();
        return;
    }

    OnClose();
    const bool graceful = mode == CloseMode::Graceful;
    if (graceful) shutdown(socket, SD_BOTH);
    const linger option = {1, static_cast<u_short>(graceful ? 5 : 0)};
    setsockopt(socket, SOL_SOCKET, SO_LINGER, reinterpret_cast<const char*>(&option), sizeof(option));
    closesocket(socket);
    Release();
}

void CIOSocket::OnCreate()
{
    Read(0);
}

void CIOSocket::OnClose()
{
}

void CIOSocket::Read(DWORD bytesLeft)
{
    CIOBuffer* buffer = m_readBuffer;
    buffer->m_size -= bytesLeft;
    const char* unread = buffer->m_buffer + buffer->m_size;
    if (buffer->m_refCount == 1) {
        std::memmove(buffer->m_buffer, unread, bytesLeft);
    } else {
        CIOBuffer* next = CIOBuffer::Alloc();
        std::memcpy(next->m_buffer, unread, bytesLeft);
        buffer->Release();
        buffer = m_readBuffer = next;
    }
    buffer->m_size = bytesLeft;

    AddRef();
    WSABUF data{static_cast<ULONG>(CIOBuffer::kCapacity - bytesLeft), buffer->m_buffer + bytesLeft};
    DWORD received = 0;
    DWORD flags = 0;
    const SOCKET socket = static_cast<SOCKET>(m_socket);
    if (socket_receive_api::WSARecv(socket, &data, 1, &received, &flags, &m_readOverlap, nullptr) == 0) return;

    const DWORD error = GetLastError();
    if (error == ERROR_IO_PENDING) return;
    if (error != WSAENOTSOCK && error != WSAECONNRESET && error != WSAECONNABORTED) {
        // IDA 0x40EDAE logs the current socket handle and object before closing.
        system::LOG_ERR("CIOSocket::Read %x(%x) err = %d", static_cast<unsigned>(m_socket),
                        reinterpret_cast<unsigned>(this), static_cast<int>(error));
    }
    Close();
    Release();
}

void CIOSocket::ReadCallback(DWORD transferred)
{
    if (transferred == 0) {
        Close();
        return;
    }
    m_readBuffer->m_size += transferred;
    OnRead();
}

// The owner slots follow the saved x86 stack frames.
#pragma optimize("y", off)
__declspec(noinline) void CIOSocket::EnterWriteLock()
{
    if (!TryEnterCriticalSection(&m_lock)) EnterCriticalSection(&m_lock);
    if (m_lockEip[0] != 0) {
        system::ELOG("CIOCriticalSection::Enter EIP(%p %p)\n",
                     reinterpret_cast<void*>(m_lockEip[0]), reinterpret_cast<void*>(m_lockEip[1]));
        system::EBREAK();
    }
    system::RecordCallSites(m_lockEip, _AddressOfReturnAddress());
}
#pragma optimize("", on)

void CIOSocket::LeaveWriteLock()
{
    if (m_lockEip[0] == 0) system::EBREAK();
    m_lockEip[1] = 0;
    m_lockEip[0] = 0;
    LeaveCriticalSection(&m_lock);
}

LONG CIOSocket::PendingWrite() const
{
    return m_pendingWrite;
}

void CIOSocket::Write(const char* data, DWORD size)
{
    while (size != 0) {
        CIOBuffer* buffer = CIOBuffer::Alloc();
        const DWORD copied = size > CIOBuffer::kCapacity ? CIOBuffer::kCapacity : size;
        std::memcpy(buffer->m_buffer, data, copied);
        buffer->m_size = copied;
        Write(buffer);
        data += copied;
        size -= copied;
    }
}

void CIOSocket::Write(CIOBuffer* buffer)
{
    Write(buffer, WriteTail::Merge, "CIOSocket::Write %x(%x) err=%d");
}

void CIOSocket::Write(CIOBuffer* buffer, WriteTail tail, const char* diagnostic)
{
    const DWORD size = buffer->m_size;
    if (size == 0 || size > CIOBuffer::kCapacity) {
        if (size != 0) system::EBREAK();
        buffer->Free();
        return;
    }

    EnterWriteLock();
    m_pendingWrite = static_cast<LONG>(static_cast<DWORD>(m_pendingWrite) + size);
    if (m_writeTail == nullptr) {
        m_writeHead = m_writeTail = buffer;
        LeaveWriteLock();
        SubmitWrite(buffer, diagnostic);
        return;
    }

    if (tail == WriteTail::Merge && m_writeHead != m_writeTail && m_writeTail->m_size + size <= CIOBuffer::kCapacity) {
        std::memcpy(m_writeTail->m_buffer + m_writeTail->m_size, buffer->m_buffer, size);
        m_writeTail->m_size += size;
        LeaveWriteLock();
        buffer->Free();
        return;
    }

    m_writeTail->m_next = buffer;
    m_writeTail = buffer;
    LeaveWriteLock();
}

void CIOSocket::SubmitWrite(CIOBuffer* buffer, const char* diagnostic)
{
    AddRef();
    WSABUF data{buffer->m_size, buffer->m_buffer};
    DWORD sent = 0;
    const SOCKET socket = static_cast<SOCKET>(m_socket);
#ifdef AUTHSVRT_BEFORE_SEND_FIXTURE
    socket_write_fixture::ObserveBeforeSend();
#endif
    if (WSASend(socket, &data, 1, &sent, 0, &m_writeOverlap, nullptr) == 0) return;

    const DWORD error = GetLastError();
#ifdef AUTHSVRT_SOCKET_WRITE_FIXTURE
    socket_write_fixture::ObserveSendFailure(socket, data, error);
#endif
    if (error == ERROR_IO_PENDING) return;
    if (error != WSAENOTSOCK && error != WSAECONNRESET && error != WSAECONNABORTED) {
        system::LOG_ERR(diagnostic, static_cast<unsigned>(m_socket), reinterpret_cast<unsigned>(this),
                        static_cast<int>(error));
    }
    Release();
}

void CIOSocket::WriteCallback(DWORD transferred)
{
    EnterWriteLock();
    CIOBuffer* completed = m_writeHead;
    if (transferred != completed->m_size) {
        // Native leaves the queue intact on a successful short completion.
        system::LOG_ERR("different write count %x(%x) %d != %d", static_cast<unsigned>(m_socket),
                        reinterpret_cast<unsigned>(this), static_cast<int>(transferred),
                        static_cast<int>(completed->m_size));
        LeaveWriteLock();
        return;
    }

    m_pendingWrite = static_cast<LONG>(static_cast<DWORD>(m_pendingWrite) - completed->m_size);
    CIOBuffer* next = m_writeHead = completed->m_next;
    if (next == nullptr) m_writeTail = nullptr;
    LeaveWriteLock();

    if (next != nullptr) SubmitWrite(next, "CIOSocket::WriteCallback %x(%x) err=%d");
    completed->Free();
}

void CIOSocket::OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped)
{
    if (!success) {
        if (overlapped == &m_readOverlap) Close();
        Release();
    } else if (overlapped == &m_readOverlap) {
        ReadCallback(transferred);
        Release();
    } else if (overlapped == &m_writeOverlap) {
        WriteCallback(transferred);
        Release();
    } else {
        OnTimer(static_cast<int>(transferred));
        Release(&m_nTimerRef);
    }
}

} } // namespace authsvrt::net
