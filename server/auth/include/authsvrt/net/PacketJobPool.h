#pragma once

#include "authsvrt/system/SpinLock.h"

#include <new>

namespace authsvrt { namespace net {

template<class Job>
class PacketJobPool {
public:
    Job* Alloc()
    {
        lock_.Enter();
        auto* job = head_;
        if (job != nullptr) head_ = job->next_;
        lock_.Leave();
        return job != nullptr ? job : new (std::nothrow) Job;
    }

    void Free(Job* job)
    {
        lock_.Enter();
        job->next_ = head_;
        head_ = job;
        lock_.Leave();
    }

    ~PacketJobPool()
    {
        lock_.Enter();
        while (head_ != nullptr) {
            auto* job = head_;
            head_ = job->next_;
            delete job;
        }
        lock_.Leave();
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
        Job::RecordPoolDrain();
#endif
    }

private:
    Job* head_ = nullptr;
    system::CIOSpinLock lock_;
};

} } // namespace authsvrt::net
