#pragma once

#include "dbsvrt/compat/Types.h"
#include "dbsvrt/net/IOObject.h"
#include "dbsvrt/protocol/Packet.h"

#include <cstddef>
#include <memory>
#include <mutex>
#include <vector>

namespace dbsvrt { namespace net {

class CIOBuffer;
class CSocket;

class CSyncPacket : public CIOObject {
public:
    CSyncPacket();

    static void Queue(CSocket* socket, CIOBuffer* buffer, const protocol::DBPACKET* packet);
    static void QueueStorageTransfer(CSocket* socket, CIOBuffer* buffer, const protocol::DBPACKET* packet,
                                     const protocol::DBPACKET* companion);
    static void QueueCommand(CSocket* socket, CIOBuffer* buffer, const protocol::DBPACKET* packet);

protected:
    void OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped) override;
    void OnFree() override;

private:
    struct StorageTransfer;

    struct Element {
        CSocket* socket;
        CIOBuffer* buffer;
        const protocol::DBPACKET* packet;
        u8 bytes[4];
        std::shared_ptr<StorageTransfer> storageTransfer;
    };

    explicit CSyncPacket(std::size_t index);

    static void Queue(CSocket* socket, CIOBuffer* buffer, const protocol::DBPACKET* packet, std::size_t key);
    void Push(const Element& element);
    void ReservePush();
    const Element& Front() const;
    Element Pop();
    bool Empty() const;
    static void LogPacket(CSocket* socket, int type, int size, const char* buffer);

    std::size_t index_;
    std::vector<Element> elements_;
    std::size_t front_;
    std::size_t back_;
    std::mutex lock_;
    volatile LONG queued_;
};

class CCmdPacket : public CIOObject {
public:
    static CCmdPacket* Alloc();
    static void Free(CCmdPacket* packet);

    void Initialize(CSocket* socket, CIOBuffer* buffer);

protected:
    void OnIOCallback(BOOL success, DWORD transferred, OVERLAPPED* overlapped) override;
    void OnFree() override;

private:
    CCmdPacket();

    CSocket* socket_;
    CIOBuffer* buffer_;
    CCmdPacket* next_;
};

} } // namespace dbsvrt::net
