#include "mainsvrt/net/StartupPeer.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <cstring>
#include <limits>
#include <new>
#include <utility>

namespace mainsvrt {
namespace {

constexpr unsigned maxWriteBuffer = 8000;

} // namespace

bool CPeerObserver::OnPeerFrame(const std::vector<std::uint8_t>&)
{
    return true;
}

CStartupPeer::CStartupPeer()
    : ready_(CreateEventA(nullptr, TRUE, TRUE, nullptr)),
      closed_(CreateEventA(nullptr, TRUE, TRUE, nullptr))
{
}

CStartupPeer::~CStartupPeer()
{
    Close();
    if (ready_) CloseHandle(ready_);
    if (closed_) CloseHandle(closed_);
}

CStartupPeer::Result CStartupPeer::Connect(const char* host, int port, HANDLE stop)
{
    Close();
    if (WaitForSingleObject(stop, 0) == WAIT_OBJECT_0) {
        return Result::Stopped;
    }
    const SOCKET connectedSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (connectedSocket == INVALID_SOCKET) {
        return Result::ConnectFailed;
    }

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    bind(connectedSocket, reinterpret_cast<const sockaddr*>(&address), sizeof address);
    address.sin_addr.s_addr = inet_addr(host);
    if (address.sin_addr.s_addr == INADDR_NONE) {
        const hostent* entry = gethostbyname(host);
        if (!entry || entry->h_length != static_cast<int>(sizeof address.sin_addr) || !entry->h_addr_list[0]) {
            closesocket(connectedSocket);
            return Result::ResolveFailed;
        }
        std::memcpy(&address.sin_addr, entry->h_addr_list[0], sizeof address.sin_addr);
    }
    address.sin_port = htons(static_cast<u_short>(port));

    WSAEVENT connected = WSACreateEvent();
    if (connected == WSA_INVALID_EVENT) {
        closesocket(connectedSocket);
        return Result::ConnectFailed;
    }
    Result result = Result::ConnectFailed;
    if (WSAEventSelect(connectedSocket, connected, FD_CONNECT) == 0) {
        if (connect(connectedSocket, reinterpret_cast<const sockaddr*>(&address), sizeof address) == 0) {
            result = Result::Connected;
        } else if (WSAGetLastError() == WSAEWOULDBLOCK) {
            const HANDLE events[] = {stop, connected};
            const DWORD ready = WaitForMultipleObjects(2, events, FALSE, INFINITE);
            if (ready == WAIT_OBJECT_0) {
                result = Result::Stopped;
            } else if (ready == WAIT_OBJECT_0 + 1) {
                WSANETWORKEVENTS networkEvents = {};
                if (WSAEnumNetworkEvents(connectedSocket, connected, &networkEvents) == 0
                    && (networkEvents.lNetworkEvents & FD_CONNECT)
                    && networkEvents.iErrorCode[FD_CONNECT_BIT] == 0) {
                    result = Result::Connected;
                }
            }
        }
    }
    WSAEventSelect(connectedSocket, nullptr, 0);
    WSACloseEvent(connected);
    if (result == Result::Connected) {
        u_long nonblocking = 0;
        ioctlsocket(connectedSocket, FIONBIO, &nonblocking);
        const std::lock_guard<std::mutex> lock(mutex_);
        socket_ = connectedSocket;
        closing_ = false;
        if (ready_) ResetEvent(ready_);
        if (closed_) ResetEvent(closed_);
    } else {
        closesocket(connectedSocket);
    }
    return result;
}

bool CStartupPeer::UseCompletionPort(const CIOCompletionPort& port)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!ready_ || !closed_ || !port.Associate(reinterpret_cast<HANDLE>(socket_), *this)) {
        Disconnect(true);
        return false;
    }
    const int bufferSize = 0;
    const auto* value = reinterpret_cast<const char*>(&bufferSize);
    setsockopt(socket_, SOL_SOCKET, SO_RCVBUF, value, sizeof bufferSize);
    setsockopt(socket_, SOL_SOCKET, SO_SNDBUF, value, sizeof bufferSize);
    port_ = &port;
    Receive();
    return socket_ != INVALID_SOCKET;
}

bool CStartupPeer::ReadFrame(std::vector<std::uint8_t>& frame, HANDLE stop)
{
    const HANDLE events[] = {stop, ready_};
    while (WaitForMultipleObjects(2, events, FALSE, INFINITE) == WAIT_OBJECT_0 + 1) {
        const std::lock_guard<std::mutex> lock(mutex_);
        if (!frames_.empty()) {
            frame = std::move(frames_.front());
            frames_.pop_front();
            if (frames_.empty() && socket_ != INVALID_SOCKET) {
                ResetEvent(ready_);
                Receive();
                if (disconnected_ && observer_) {
                    PostDispatch();
                }
            }
            return true;
        }
        if (socket_ == INVALID_SOCKET) {
            return false;
        }
    }
    return false;
}

void CStartupPeer::RejectFrame()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    frames_.clear();
    Disconnect(true);
    if (observer_ && disconnected_) {
        PostDispatch();
    }
}

void CStartupPeer::Observe(CPeerObserver& observer, Delivery delivery)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    observer_ = &observer;
    delivery_ = delivery;
    const bool hasFrames = delivery_ == Delivery::FramesAndDisconnect && !frames_.empty();
    if (disconnected_ || hasFrames) {
        PostDispatch();
    }
}

bool CStartupPeer::Write(const std::uint8_t* bytes, int size)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (closing_) {
        return false;
    }
    const bool queued = QueueOutput(bytes, size);
    if (disconnected_ && observer_) {
        PostDispatch();
    }
    return queued;
}

bool CStartupPeer::QueueOutput(const std::uint8_t* bytes, int size)
{
    if (socket_ == INVALID_SOCKET || !port_ || size < 0 || static_cast<unsigned>(size) > maxWriteBuffer) {
        return false;
    }
    if (size == 0) {
        return true;
    }
    const auto length = static_cast<unsigned>(size);
    if (length > (std::numeric_limits<unsigned>::max)() - pendingOutput_.load()) {
        return false;
    }
    try {
        if (output_.size() > 1 && output_.back().size() + length <= maxWriteBuffer) {
            output_.back().insert(output_.back().end(), bytes, bytes + length);
        } else {
            output_.emplace_back(bytes, bytes + length);
        }
    } catch (const std::bad_alloc&) {
        return false;
    }
    pendingOutput_.fetch_add(length);
    if (!writing_) {
        StartWrite();
    }
    return socket_ != INVALID_SOCKET;
}

void CStartupPeer::StartWrite()
{
    write_ = {};
    auto& head = output_.front();
    WSABUF pending = {};
    pending.buf = reinterpret_cast<char*>(head.data() + sentOutput_);
    pending.len = static_cast<ULONG>(head.size()) - sentOutput_;
    writing_ = WSASend(socket_, &pending, 1, nullptr, 0, &write_, nullptr) == 0
        || WSAGetLastError() == WSA_IO_PENDING;
    if (!writing_) {
        Disconnect(true);
    }
}

void CStartupPeer::CompleteWrite(bool success, DWORD transferred)
{
    writing_ = false;
    if (socket_ == INVALID_SOCKET) {
        DiscardOutput();
        return;
    }
    const auto size = static_cast<DWORD>(output_.front().size());
    if (!success || !transferred || transferred > size - sentOutput_) {
        Disconnect(true);
        return;
    }
    sentOutput_ += transferred;
    if (sentOutput_ == size) {
        pendingOutput_.fetch_sub(size);
        output_.pop_front();
        sentOutput_ = 0;
    }
    if (!output_.empty()) {
        StartWrite();
    }
}

void CStartupPeer::DiscardOutput()
{
    if (writing_) {
        while (output_.size() > 1) {
            output_.pop_back();
        }
        pendingOutput_.store(static_cast<unsigned>(output_.front().size()));
    } else {
        output_.clear();
        sentOutput_ = 0;
        pendingOutput_.store(0);
    }
}

void CStartupPeer::RequestClose(std::uint8_t opcode, HANDLE stop)
{
    const std::uint8_t request[] = {3, 0, opcode};
    bool sent = false;
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        closing_ = true;
        sent = QueueOutput(request, sizeof request);
        if (sent) {
            frames_.clear();
            Receive();
        }
    }
    if (sent) {
        const HANDLE events[] = {stop, closed_};
        WaitForMultipleObjects(2, events, FALSE, INFINITE);
    }
    Close();
}

void CStartupPeer::OnCompletion(bool success, DWORD transferred, OVERLAPPED* overlapped) noexcept
{
    std::unique_lock<std::mutex> lock(mutex_);
    if (overlapped == &read_) {
        reading_ = false;
        if (socket_ != INVALID_SOCKET) {
            if (!success || !transferred) {
                Disconnect(true);
            } else if (closing_) {
                buffered_ = 0;
            } else {
                try {
                    CollectFrames(transferred);
                } catch (const std::bad_alloc&) {
                    Disconnect(true);
                }
            }
            Receive();
        }
    } else if (overlapped == &write_) {
        CompleteWrite(success, transferred);
    } else if (!overlapped) {
        dispatchPosted_ = false;
    }
    Dispatch(lock);
    idle_.notify_all();
}

void CStartupPeer::PostDispatch()
{
    if (!dispatchPosted_ && port_) {
        dispatchPosted_ = port_->Post(*this, 0);
    }
}

void CStartupPeer::Dispatch(std::unique_lock<std::mutex>& lock)
{
    if (!observer_ || dispatching_ || closing_) {
        return;
    }
    dispatching_ = true;
    while (observer_ && !closing_) {
        auto& observer = *observer_;
        if (delivery_ == Delivery::FramesAndDisconnect && !frames_.empty()) {
            auto frame = std::move(frames_.front());
            frames_.pop_front();
            lock.unlock();
            const bool accepted = observer.OnPeerFrame(frame);
            lock.lock();
            if (!accepted) {
                frames_.clear();
                Disconnect(true);
            }
            continue;
        }
        Receive();
        if (!disconnected_ || reading_ || writing_) {
            break;
        }
        disconnected_ = false;
        lock.unlock();
        observer.OnPeerDisconnected();
        lock.lock();
    }
    dispatching_ = false;
}

void CStartupPeer::CollectFrames(DWORD transferred)
{
    buffered_ += transferred;
    std::size_t offset = 0;
    while (buffered_ - offset >= 2) {
        const auto* first = buffer_.data() + offset;
        const std::size_t size = protocol::ReadU16(first);
        if (size < 3 || size > buffer_.size()) {
            Disconnect(true);
            return;
        }
        if (size > buffered_ - offset) {
            break;
        }
        frames_.emplace_back(first, first + size);
        offset += size;
    }
    if (offset) {
        buffered_ -= offset;
        std::memmove(buffer_.data(), buffer_.data() + offset, buffered_);
        SetEvent(ready_);
    }
}

void CStartupPeer::Receive()
{
    if (socket_ == INVALID_SOCKET || reading_ || !frames_.empty()) {
        return;
    }
    read_ = {};
    WSABUF pending = {};
    pending.buf = reinterpret_cast<char*>(buffer_.data() + buffered_);
    pending.len = static_cast<ULONG>(buffer_.size() - buffered_);
    DWORD flags = 0;
    reading_ = WSARecv(socket_, &pending, 1, nullptr, &flags, &read_, nullptr) == 0
        || WSAGetLastError() == WSA_IO_PENDING;
    if (!reading_) {
        Disconnect(true);
    }
}

void CStartupPeer::Close(bool reset)
{
    std::unique_lock<std::mutex> lock(mutex_);
    closing_ = true;
    observer_ = nullptr;
    disconnected_ = false;
    frames_.clear();
    Disconnect(reset);
    idle_.wait(lock, [this] { return !reading_ && !writing_ && !dispatchPosted_ && !dispatching_; });
    buffered_ = 0;
    port_ = nullptr;
}

void CStartupPeer::Disconnect(bool reset)
{
    if (socket_ != INVALID_SOCKET) {
        if (reset) {
            const linger setting{1, 0};
            setsockopt(socket_, SOL_SOCKET, SO_LINGER, reinterpret_cast<const char*>(&setting), sizeof setting);
        }
        closesocket(socket_);
        socket_ = INVALID_SOCKET;
        DiscardOutput();
        disconnected_ = !closing_;
        if (ready_) SetEvent(ready_);
        if (closed_) SetEvent(closed_);
    }
}

} // namespace mainsvrt
