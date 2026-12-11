#include "dbsvrt/net/IOSocket.h"

#include "dbsvrt/net/IOServer.h"
#include "dbsvrt/system/IOException.h"

#include <algorithm>
#include <cstring>

namespace dbsvrt { namespace net {

CIOSocket::CIOSocket()
    : socket_(INVALID_SOCKET)
    , overlappedRead_()
    , overlappedWrite_()
    , readBuffer_(CIOBuffer::Alloc())
    , firstWriteBuffer_(nullptr)
    , lastWriteBuffer_(nullptr)
    , pendingWrite_(0)
    , owner_(nullptr)
    , closeNotified_(false)
{
}

CIOSocket::~CIOSocket()
{
    Close();
    if (readBuffer_ != nullptr) {
        readBuffer_->Release();
        readBuffer_ = nullptr;
    }
    FreeWriteQueue();
}

bool CIOSocket::Attach(SOCKET socket)
{
    Close();
    socket_ = socket;
    if (socket_ != INVALID_SOCKET) {
        AddRef();
        closeNotified_ = false;
    }
    return socket_ != INVALID_SOCKET;
}

void CIOSocket::SetOwner(CIOServer* owner)
{
    owner_ = owner;
}

void CIOSocket::Initialize()
{
    if (socket_ == INVALID_SOCKET) return;

    if (!CIOObject::BindCompletionHandle(reinterpret_cast<HANDLE>(socket_), this)) {
        Close();
        return;
    }

    int bufferSize = 0;
    setsockopt(socket_, SOL_SOCKET, SO_SNDBUF, reinterpret_cast<const char*>(&bufferSize), sizeof(bufferSize));
    setsockopt(socket_, SOL_SOCKET, SO_RCVBUF, reinterpret_cast<const char*>(&bufferSize), sizeof(bufferSize));
    OnCreate();
}

void CIOSocket::Close()
{
    CloseSocket();
}

void CIOSocket::CloseSocket()
{
    const SOCKET closing = ExchangeSocket(INVALID_SOCKET);
    if (closing != INVALID_SOCKET) {
        OnClose();
        if (owner_ != nullptr && !closeNotified_) {
            closeNotified_ = true;
            owner_->OnSocketClosed(this);
        }

        linger opt = {};
        opt.l_onoff = 1;
        opt.l_linger = 0;
        setsockopt(closing, SOL_SOCKET, SO_LINGER, reinterpret_cast<const char*>(&opt), sizeof(opt));
        closesocket(closing);
        Release();
    }
}

void CIOSocket::Read(std::size_t bytesLeft)
{
    if (readBuffer_ == nullptr) {
        readBuffer_ = CIOBuffer::Alloc();
    }

    const std::size_t currentSize = readBuffer_->Size();
    if (bytesLeft > currentSize) {
        bytesLeft = currentSize;
    }

    readBuffer_->Resize(currentSize - bytesLeft);
    if (readBuffer_->refCount_ != 1) {
        CIOBuffer* next = CIOBuffer::Alloc();
        if (bytesLeft != 0) {
            std::memcpy(next->Data(), readBuffer_->Data() + readBuffer_->Size(), bytesLeft);
        }
        readBuffer_->Release();
        readBuffer_ = next;
    } else if (bytesLeft != 0) {
        std::memmove(readBuffer_->Data(), readBuffer_->Data() + readBuffer_->Size(), bytesLeft);
    }
    readBuffer_->Resize(bytesLeft);

    const SOCKET socket = CurrentSocket();
    if (socket == INVALID_SOCKET) return;

    WSABUF buffer = {};
    buffer.len = static_cast<ULONG>(CIOBuffer::kCapacity - readBuffer_->Size());
    buffer.buf = readBuffer_->Data() + readBuffer_->Size();

    DWORD received = 0;
    DWORD flags = 0;
    AddRef();
    const int result = WSARecv(socket, &buffer, 1, &received, &flags, &overlappedRead_, nullptr);
    if (result == SOCKET_ERROR) {
        const int error = WSAGetLastError();
        if (error != WSA_IO_PENDING) {
            if (!IsSuppressedSocketError(error)) {
                LogErr("CIOSocket::Read %x(%x) err = %d", static_cast<unsigned>(socket), reinterpret_cast<unsigned>(this), error);
            }
            CloseSocket();
            Release();
        }
    }
}

bool CIOSocket::Write(const void* data, std::size_t size)
{
    const char* current = static_cast<const char*>(data);
    std::size_t remaining = size;
    while (remaining != 0) {
        const std::size_t chunk = remaining < CIOBuffer::kCapacity ? remaining : CIOBuffer::kCapacity;
        CIOBuffer* buffer = CIOBuffer::Alloc();
        std::memcpy(buffer->Data(), current, chunk);
        buffer->Resize(chunk);
        if (!Write(buffer)) return false;
        current += chunk;
        remaining -= chunk;
    }

    return true;
}

bool CIOSocket::Write(CIOBuffer* buffer)
{
    if (buffer == nullptr) return false;

    const std::size_t size = buffer->Size();
    if (size == 0) {
        buffer->Free();
        return true;
    }

    if (size > CIOBuffer::kCapacity) {
        buffer->Free();
        return false;
    }

    {
        std::lock_guard<std::mutex> guard(writeMutex_);
        pendingWrite_ += size;
        if (lastWriteBuffer_ != nullptr) {
            if (firstWriteBuffer_ == lastWriteBuffer_ || size + lastWriteBuffer_->Size() > CIOBuffer::kCapacity) {
                lastWriteBuffer_->next_ = buffer;
                lastWriteBuffer_ = buffer;
            } else {
                std::memcpy(lastWriteBuffer_->Data() + lastWriteBuffer_->Size(), buffer->Data(), size);
                lastWriteBuffer_->Resize(lastWriteBuffer_->Size() + size);
                buffer->Free();
            }
        } else {
            firstWriteBuffer_ = buffer;
            lastWriteBuffer_ = buffer;
            PostWriteLocked(buffer, false);
        }
    }

    return true;
}

std::size_t CIOSocket::PendingWriteSize() const
{
    std::lock_guard<std::mutex> guard(writeMutex_);
    return pendingWrite_;
}

unsigned CIOSocket::AddIOThread()
{
    return CIOObject::AddIOThread();
}

bool CIOSocket::CloseIOThread()
{
    return CIOObject::CloseIOThread();
}

void CIOSocket::FreeIOThread()
{
    CIOObject::FreeIOThread();
}

void CIOSocket::DumpStack()
{
    HANDLE threads[64] = {};
    unsigned threadIds[64] = {};
    const int count = CIOObject::GetIOThreadSnapshot(threads, threadIds, 64);
    system::CIOException::DumpStack(count, reinterpret_cast<void**>(threads), threadIds);
    system::CIOException::SendMail();
}

void CIOSocket::OnCreate()
{
    Read(0);
}

void CIOSocket::OnRead(CIOBuffer&)
{
}

void CIOSocket::OnClose()
{
}

void CIOSocket::LogErr(const char*, ...)
{
}

void CIOSocket::BeginPacketProcessing()
{
    if (owner_ != nullptr) {
        owner_->OnPacketQueued();
    }
}

void CIOSocket::EndPacketProcessing()
{
    if (owner_ != nullptr) {
        owner_->OnPacketDone();
    }
}

int CIOSocket::OwnerSize() const
{
    return owner_ != nullptr ? owner_->Size() : 0;
}

void CIOSocket::OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped)
{
    if (success) {
        if (overlapped == &overlappedWrite_) {
            WriteCallback(transferred);
            Release();
        } else if (overlapped == &overlappedRead_) {
            ReadCallback(transferred);
            Release();
        } else {
            OnTimer(static_cast<int>(transferred));
            Release(&timerRefCount_);
        }
    } else {
        if (overlapped == &overlappedRead_) {
            CloseSocket();
        }
        Release();
    }
}

void CIOSocket::ReadCallback(std::size_t bytesTransferred)
{
    if (bytesTransferred != 0) {
        readBuffer_->Resize(readBuffer_->Size() + bytesTransferred);
        OnRead(*readBuffer_);
    } else {
        Close();
    }
}

void CIOSocket::WriteCallback(std::size_t bytesTransferred)
{
    CIOBuffer* completed = nullptr;
    CIOBuffer* next = nullptr;
    {
        std::lock_guard<std::mutex> guard(writeMutex_);
        if (firstWriteBuffer_ == nullptr) return;
        if (bytesTransferred != firstWriteBuffer_->Size()) {
            LogErr("different write count %x(%x) %d != %d",
                static_cast<unsigned>(CurrentSocket()),
                reinterpret_cast<unsigned>(this),
                static_cast<int>(bytesTransferred),
                static_cast<int>(firstWriteBuffer_->Size()));
            return;
        }

        pendingWrite_ -= firstWriteBuffer_->Size();
        completed = firstWriteBuffer_;
        firstWriteBuffer_ = firstWriteBuffer_->next_;
        if (firstWriteBuffer_ == nullptr) {
            lastWriteBuffer_ = nullptr;
        } else {
            next = firstWriteBuffer_;
            PostWriteLocked(next, true);
        }
    }

    completed->Free();
}

void CIOSocket::PostWriteLocked(CIOBuffer* buffer, bool fromCallback)
{
    if (buffer == nullptr) return;

    WSABUF wsabuf = {};
    wsabuf.len = static_cast<ULONG>(buffer->Size());
    wsabuf.buf = buffer->Data();

    DWORD sent = 0;
    AddRef();
    const int result = WSASend(CurrentSocket(), &wsabuf, 1, &sent, 0, &overlappedWrite_, nullptr);
    if (result == SOCKET_ERROR) {
        const int error = WSAGetLastError();
        if (error != WSA_IO_PENDING) {
            if (!IsSuppressedSocketError(error)) {
                LogErr(fromCallback ? "CIOSocket::WriteCallback %x(%x) err=%d" : "CIOSocket::Write %x(%x) err=%d",
                    static_cast<unsigned>(CurrentSocket()),
                    reinterpret_cast<unsigned>(this),
                    error);
            }
            Release();
        }
    }
}

bool CIOSocket::IsSuppressedSocketError(int error) const
{
    return error == WSAENOTSOCK || error == WSAECONNRESET || error == WSAECONNABORTED || error == WSAESHUTDOWN;
}

SOCKET CIOSocket::ExchangeSocket(SOCKET value)
{
    std::lock_guard<std::mutex> guard(socketMutex_);
    const SOCKET previous = socket_;
    socket_ = value;
    return previous;
}

SOCKET CIOSocket::CurrentSocket() const
{
    std::lock_guard<std::mutex> guard(socketMutex_);
    return socket_;
}

void CIOSocket::FreeWriteQueue()
{
    std::lock_guard<std::mutex> guard(writeMutex_);
    while (firstWriteBuffer_ != nullptr) {
        CIOBuffer* buffer = firstWriteBuffer_;
        firstWriteBuffer_ = buffer->next_;
        buffer->Free();
    }
    lastWriteBuffer_ = nullptr;
    pendingWrite_ = 0;
}

} } // namespace dbsvrt::net
