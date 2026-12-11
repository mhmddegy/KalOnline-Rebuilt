#include "dbsvrt/net/SyncPacket.h"

#include "dbsvrt/net/DBSocket.h"
#include "dbsvrt/net/IOBuffer.h"

#include <array>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <new>

namespace dbsvrt { namespace net {

namespace {

constexpr std::size_t kSyncPacketCount = 256;

std::array<CSyncPacket, kSyncPacketCount> g_syncPackets;
std::mutex g_cmdPacketLock;
CCmdPacket* g_cmdPacketPool = nullptr;

} // namespace

struct CSyncPacket::StorageTransfer {
    StorageTransfer(CSocket* socketValue, CIOBuffer* bufferValue, const protocol::DBPACKET* firstValue,
                    const protocol::DBPACKET* secondValue, std::size_t firstKey, std::size_t secondKey)
        : socket(socketValue), buffer(bufferValue), first(firstValue), second(secondValue),
          keys{{firstKey, secondKey}}, queueCount(firstKey == secondKey ? 1 : 2)
    {
        buffer->AddRef();
        socket->AddRef();
    }

    ~StorageTransfer() { ReleaseReferences(); }

    void ReleaseReferences()
    {
        if (!retained) return;
        retained = false;
        socket->EndPacketProcessing();
        socket->Release();
        buffer->Release();
    }

    CSocket* socket;
    CIOBuffer* buffer;
    const protocol::DBPACKET* first;
    const protocol::DBPACKET* second;
    std::array<std::size_t, 2> keys;
    const LONG queueCount;
    volatile LONG arrivals = 0;
    bool retained = true;
};

void CSyncPacket::LogPacket(CSocket* socket, int type, int size, const char* buffer)
{
    if (socket == nullptr || buffer == nullptr) return;

    socket->LogErr("LogPacket nType(%d) nSize(%d)\n", type, size);
    if (type == -1) {
        if (size > 1024) size = 1024;
    } else if (size > 64) {
        size = 64;
    }

    const char* cursor = buffer;
    while (size > 0) {
        char line[104] = {};
        char* out = line;
        int count = 0;
        while (size > 0 && count < 32) {
            const unsigned byte = static_cast<unsigned>(static_cast<u8>(*cursor++));
            const int written = std::snprintf(out, static_cast<std::size_t>(line + sizeof(line) - out), "%02x", byte);
            out += written;
            --size;
            ++count;
            if ((count & 3) == 0) {
                out += std::snprintf(out, static_cast<std::size_t>(line + sizeof(line) - out), " ");
            }
        }
        socket->LogErr("%p: %s\n", buffer, line);
        buffer = cursor;
    }
}

CSyncPacket::CSyncPacket()
    : CSyncPacket(0)
{
}

CSyncPacket::CSyncPacket(std::size_t index)
    : index_(index)
    , elements_(1)
    , front_(0)
    , back_(0)
    , lock_()
    , queued_(0)
{
}

void CSyncPacket::Queue(CSocket* socket, CIOBuffer* buffer, const protocol::DBPACKET* packet)
{
    if (socket == nullptr || buffer == nullptr || packet == nullptr) return;
    if (packet->size <= sizeof(protocol::DBPACKET)) {
        socket->EndPacketProcessing();
        return;
    }
    Queue(socket, buffer, packet, CSocket::SynchronousKey(packet));
}

void CSyncPacket::QueueStorageTransfer(CSocket* socket, CIOBuffer* buffer, const protocol::DBPACKET* packet,
                                       const protocol::DBPACKET* companion)
{
    // A pair touches both original wire queues, not only its inventory row.
    // Atomic insertion orders intersecting pairs consistently across clients.
    const auto firstKey = CSocket::SynchronousKey(packet);
    const auto secondKey = CSocket::SynchronousKey(companion);
    const auto lowKey = (std::min)(firstKey, secondKey);
    const auto highKey = (std::max)(firstKey, secondKey);
    std::shared_ptr<StorageTransfer> transfer;
    bool postLow = false;
    bool postHigh = false;
    try {
        transfer = std::make_shared<StorageTransfer>(socket, buffer, packet, companion, lowKey, highKey);
        Element element = {};
        element.socket = socket;
        element.buffer = buffer;
        element.packet = packet;
        element.storageTransfer = transfer;
        std::memcpy(element.bytes, packet, sizeof(element.bytes));

        auto& low = g_syncPackets[lowKey];
        auto& high = g_syncPackets[highKey];
        std::unique_lock<std::mutex> lowLock(low.lock_);
        std::unique_lock<std::mutex> highLock;
        if (highKey != lowKey) highLock = std::unique_lock<std::mutex>(high.lock_);
        // Reserve before either marker is visible so allocation failure cannot
        // leave one queue waiting for a marker absent from the other queue.
        low.ReservePush();
        if (highKey != lowKey) high.ReservePush();
        low.index_ = lowKey;
        low.Push(element);
        postLow = InterlockedIncrement(&low.queued_) == 1;
        if (highKey != lowKey) {
            high.index_ = highKey;
            high.Push(element);
            postHigh = InterlockedIncrement(&high.queued_) == 1;
        }
    } catch (const std::bad_alloc&) {
        if (!transfer) socket->EndPacketProcessing();
        return;
    }
    if (postLow) g_syncPackets[lowKey].PostObject(0);
    if (postHigh) g_syncPackets[highKey].PostObject(0);
}

void CSyncPacket::Queue(CSocket* socket, CIOBuffer* buffer, const protocol::DBPACKET* packet, std::size_t index)
{
    CSyncPacket& queue = g_syncPackets[index];

    Element element = {};
    element.socket = socket;
    element.buffer = buffer;
    element.packet = packet;
    std::memcpy(element.bytes, packet, sizeof(element.bytes));

    buffer->AddRef();
    socket->AddRef();

    {
        std::lock_guard<std::mutex> guard(queue.lock_);
        queue.index_ = index;
        queue.Push(element);
    }

    if (InterlockedIncrement(&queue.queued_) == 1) {
        queue.PostObject(0);
    }
}

void CSyncPacket::QueueCommand(CSocket* socket, CIOBuffer* buffer, const protocol::DBPACKET* packet)
{
    if (socket == nullptr || buffer == nullptr || packet == nullptr) return;

    CCmdPacket* command = CCmdPacket::Alloc();
    if (command == nullptr) {
        socket->EndPacketProcessing();
        return;
    }

    buffer->AddRef();
    socket->AddRef();
    command->Initialize(socket, buffer);
    if (!command->PostObject(reinterpret_cast<int>(packet))) {
        socket->Release();
        buffer->Release();
        CCmdPacket::Free(command);
        socket->EndPacketProcessing();
    }
}

void CSyncPacket::OnIOCallback(BOOL, DWORD transferred, OVERLAPPED* overlapped)
{
    if (transferred != 0 || overlapped != nullptr) return;

    do {
        Element element = {};
        std::size_t index = 0;
        {
            std::lock_guard<std::mutex> guard(lock_);
            if (Empty()) break;
            element = Pop();
            index = index_;
        }

        if (element.storageTransfer) {
            const auto transfer = element.storageTransfer;
            if (InterlockedIncrement(&transfer->arrivals) == transfer->queueCount) {
                transfer->socket->ProcessStorageStackTransfer(*transfer->first, *transfer->second);
                transfer->ReleaseReferences();
                for (LONG i = 0; i < transfer->queueCount; ++i) {
                    auto& queue = g_syncPackets[transfer->keys[static_cast<std::size_t>(i)]];
                    if (InterlockedDecrement(&queue.queued_) != 0) queue.PostObject(0);
                }
            }
            // The first arrival parks its queue at this marker, not its worker.
            // Its count remains positive until the shared transfer completes.
            return;
        }
        if (element.packet != nullptr && CSocket::SynchronousKey(element.packet) == index) {
            element.socket->Process(element.packet, element.packet->size);
        } else if (element.socket != nullptr) {
            const std::ptrdiff_t packetOffset = element.packet != nullptr && element.buffer != nullptr
                ? reinterpret_cast<const char*>(element.packet) - element.buffer->Data()
                : 0;
            const int rawDumpSize = static_cast<int>(std::min<std::ptrdiff_t>(packetOffset, 1024));
            element.socket->LogErr(
                "Invalid Sync Packet m_front(%p) m_back(%p) m_nSize(%d) m_packet(%p) data(%02x%02x%02x%02x) m_pBuf(%p) m_pSocket(%p) m_nRef(%d) m_dwSize(%d)\n",
                elements_.empty() ? nullptr : &elements_[front_],
                elements_.empty() ? nullptr : &elements_[back_],
                queued_,
                element.packet,
                element.bytes[0],
                element.bytes[1],
                element.bytes[2],
                element.bytes[3],
                element.buffer,
                element.socket,
                element.buffer != nullptr ? element.buffer->RefCount() : 0,
                element.buffer != nullptr ? static_cast<int>(element.buffer->Size()) : 0);
            if (element.packet != nullptr) {
                LogPacket(element.socket, element.packet->opcode, element.packet->size, reinterpret_cast<const char*>(element.packet) + sizeof(protocol::DBPACKET));
            }
            if (element.buffer != nullptr) {
                LogPacket(element.socket, -1, rawDumpSize, element.buffer->Data());
            }
        }

        if (element.socket != nullptr) {
            element.socket->EndPacketProcessing();
            element.socket->Release();
        }
        if (element.buffer != nullptr) {
            element.buffer->Release();
        }
    } while (InterlockedDecrement(&queued_) != 0);
}

void CSyncPacket::OnFree()
{
}

void CSyncPacket::Push(const Element& element)
{
    elements_[back_] = element;
    ++back_;
    if (back_ == elements_.size()) {
        back_ = 0;
    }

    if (back_ == front_) {
        Element empty = {};
        empty.socket = reinterpret_cast<CSocket*>(0x7fffffff);
        empty.buffer = reinterpret_cast<CIOBuffer*>(0xffffffff);
        elements_.insert(elements_.begin() + static_cast<std::ptrdiff_t>(back_), empty);
        front_ = back_ + 1;
        if (front_ == elements_.size()) {
            front_ = 0;
        }
    }
}

void CSyncPacket::ReservePush()
{
    if ((back_ + 1) % elements_.size() == front_) elements_.reserve(elements_.size() + 1);
}

const CSyncPacket::Element& CSyncPacket::Front() const
{
    return elements_[front_];
}

CSyncPacket::Element CSyncPacket::Pop()
{
    Element element = elements_[front_];
    Element empty = {};
    empty.socket = reinterpret_cast<CSocket*>(0x7fffffff);
    empty.buffer = reinterpret_cast<CIOBuffer*>(0xffffffff);
    elements_[front_] = empty;
    ++front_;
    if (front_ == elements_.size()) {
        front_ = 0;
    }
    return element;
}

bool CSyncPacket::Empty() const
{
    return front_ == back_;
}

CCmdPacket::CCmdPacket()
    : socket_(nullptr)
    , buffer_(nullptr)
    , next_(nullptr)
{
}

CCmdPacket* CCmdPacket::Alloc()
{
    std::lock_guard<std::mutex> guard(g_cmdPacketLock);
    if (g_cmdPacketPool != nullptr) {
        CCmdPacket* packet = g_cmdPacketPool;
        g_cmdPacketPool = packet->next_;
        packet->next_ = nullptr;
        packet->socket_ = nullptr;
        packet->buffer_ = nullptr;
        return packet;
    }

    return new CCmdPacket();
}

void CCmdPacket::Free(CCmdPacket* packet)
{
    if (packet == nullptr) return;

    std::lock_guard<std::mutex> guard(g_cmdPacketLock);
    packet->socket_ = nullptr;
    packet->buffer_ = nullptr;
    packet->next_ = g_cmdPacketPool;
    g_cmdPacketPool = packet;
}

void CCmdPacket::Initialize(CSocket* socket, CIOBuffer* buffer)
{
    socket_ = socket;
    buffer_ = buffer;
}

void CCmdPacket::OnIOCallback(BOOL, DWORD transferred, OVERLAPPED*)
{
    protocol::DBPACKET* packet = reinterpret_cast<protocol::DBPACKET*>(transferred);
    CSocket* socket = socket_;
    CIOBuffer* buffer = buffer_;

    if (socket != nullptr && packet != nullptr) {
        socket->Process(packet, packet->size);
    }
    if (socket != nullptr) {
        socket->Release();
    }
    if (buffer != nullptr) {
        buffer->Release();
    }
    if (socket != nullptr) {
        socket->EndPacketProcessing();
    }
    Free(this);
}

void CCmdPacket::OnFree()
{
    Free(this);
}

} } // namespace dbsvrt::net
