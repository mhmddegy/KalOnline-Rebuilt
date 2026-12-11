#pragma once

#include "dbsvrt/compat/Types.h"
#include "dbsvrt/net/IOBuffer.h"
#include "dbsvrt/net/IOObject.h"

#include <mutex>

namespace dbsvrt { namespace net {

class CIOSocket : public CIOObject {
public:
    CIOSocket();
    virtual ~CIOSocket();

    bool Attach(SOCKET socket);
    void SetOwner(class CIOServer* owner);
    void Initialize();
    void Close();
    void Read(std::size_t bytesLeft);
    bool Write(const void* data, std::size_t size);
    bool Write(CIOBuffer* buffer);

    SOCKET NativeSocket() const { return socket_; }
    std::size_t PendingWriteSize() const;

    static unsigned AddIOThread();
    static bool CloseIOThread();
    static void FreeIOThread();
    static void DumpStack();

protected:
    virtual void OnCreate();
    virtual void OnRead(CIOBuffer& buffer);
    virtual void OnClose();
    virtual void LogErr(const char* format, ...);
    void BeginPacketProcessing();
    void EndPacketProcessing();
    int OwnerSize() const;
    void OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped) override;

private:
    void CloseSocket();
    void ReadCallback(std::size_t bytesTransferred);
    void WriteCallback(std::size_t bytesTransferred);
    void PostWriteLocked(CIOBuffer* buffer, bool fromCallback);
    bool IsSuppressedSocketError(int error) const;
    SOCKET ExchangeSocket(SOCKET value);
    SOCKET CurrentSocket() const;
    void FreeWriteQueue();

    SOCKET socket_;
    OVERLAPPED overlappedRead_;
    OVERLAPPED overlappedWrite_;
    CIOBuffer* readBuffer_;
    CIOBuffer* firstWriteBuffer_;
    CIOBuffer* lastWriteBuffer_;
    std::size_t pendingWrite_;
    class CIOServer* owner_;
    bool closeNotified_;
    mutable std::mutex socketMutex_;
    mutable std::mutex writeMutex_;
};

} } // namespace dbsvrt::net
