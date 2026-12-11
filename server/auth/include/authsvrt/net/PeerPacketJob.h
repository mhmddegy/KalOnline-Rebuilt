#pragma once

#include "authsvrt/net/IOBuffer.h"
#include "authsvrt/net/IOObject.h"
#include "authsvrt/net/PacketJobPool.h"

#ifdef AUTHSVRT_PACKET_POOL_FIXTURE
#include <cstddef>
namespace authsvrt { namespace auth { namespace packet_pool_fixture {
void ObservePeer(std::size_t frameSize, const char* action, const void* job);
} } }
#endif

#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
#include <cstddef>
namespace authsvrt { namespace shutdown_lifetime_fixture {
void RecordPeerPool(std::size_t frameSize, bool dispatched);
void HoldPeerJob(std::size_t frameSize);
} }
#endif

namespace authsvrt { namespace net {

template<class Frame, void (*Dispatch)(const Frame&)>
class PeerPacketJob final : public CIOObject {
public:
    static bool Post(CIOBuffer& buffer, const char* frame)
    {
        static_assert(sizeof(PeerPacketJob) == 0x14, "Peer packet job size");
        auto* job = pool_.Alloc();
        if (job == nullptr) return false;
#ifdef AUTHSVRT_PACKET_POOL_FIXTURE
        auth::packet_pool_fixture::ObservePeer(sizeof(Frame), "allocate", job);
#endif
        job->buffer_ = &buffer;
        buffer.AddRef();
        if (job->PostObject(static_cast<int>(reinterpret_cast<ULONG_PTR>(frame)))) return true;
        job->Recycle();
        return false;
    }

private:
    friend class PacketJobPool<PeerPacketJob>;

#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
    static void RecordPoolDrain() { shutdown_lifetime_fixture::RecordPeerPool(sizeof(Frame), false); }
#endif

#ifdef AUTHSVRT_PACKET_POOL_FIXTURE
    ~PeerPacketJob() override
    {
        auth::packet_pool_fixture::ObservePeer(sizeof(Frame), "delete", this);
    }
#endif

    void Recycle()
    {
        buffer_->Release();
        pool_.Free(this);
#ifdef AUTHSVRT_PACKET_POOL_FIXTURE
        auth::packet_pool_fixture::ObservePeer(sizeof(Frame), "recycle", this);
#endif
    }

    void OnIOCallback(BOOL, DWORD transferred, OVERLAPPED*) override
    {
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
        shutdown_lifetime_fixture::HoldPeerJob(sizeof(Frame));
#endif
        Dispatch(*reinterpret_cast<const Frame*>(
            static_cast<ULONG_PTR>(transferred)));
        Recycle();
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
        shutdown_lifetime_fixture::RecordPeerPool(sizeof(Frame), true);
#endif
    }

    static PacketJobPool<PeerPacketJob> pool_;
    union {
        CIOBuffer* buffer_;
        PeerPacketJob* next_;
    };
};

} } // namespace authsvrt::net
