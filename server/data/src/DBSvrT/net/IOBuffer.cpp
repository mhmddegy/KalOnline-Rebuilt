#include "dbsvrt/net/IOBuffer.h"

#include <algorithm>
#include <array>
#include <mutex>

namespace dbsvrt { namespace net {

namespace {

struct BufferBucket {
    CIOBuffer* head = nullptr;
    std::mutex lock;
};

std::array<BufferBucket, 16> g_freeBuffers;
volatile LONG g_allocBuffer = 0;
volatile LONG g_freeBuffer = 0;

} // namespace

CIOBuffer* CIOBuffer::Alloc(std::size_t capacity)
{
    (void)capacity;

    const LONG bucketIndex = InterlockedIncrement(&g_allocBuffer) & 0x0f;
    BufferBucket& bucket = g_freeBuffers[static_cast<std::size_t>(bucketIndex)];

    CIOBuffer* buffer = nullptr;
    {
        std::lock_guard<std::mutex> guard(bucket.lock);
        buffer = bucket.head;
        if (buffer != nullptr) {
            bucket.head = buffer->next_;
        }
    }

    if (buffer == nullptr) {
        buffer = new CIOBuffer();
    }

    buffer->size_ = 0;
    buffer->refCount_ = 1;
    buffer->next_ = nullptr;
    return buffer;
}

void CIOBuffer::FreeAll()
{
    for (BufferBucket& bucket : g_freeBuffers) {
        std::lock_guard<std::mutex> guard(bucket.lock);
        CIOBuffer* current = bucket.head;
        bucket.head = nullptr;

        while (current != nullptr) {
            CIOBuffer* next = current->next_;
            delete current;
            current = next;
        }
    }
}

CIOBuffer::CIOBuffer()
    : storage_()
    , size_(0)
    , refCount_(1)
    , next_(nullptr)
{
}

void CIOBuffer::AddRef()
{
    InterlockedIncrement(&refCount_);
}

void CIOBuffer::Release()
{
    if (InterlockedDecrement(&refCount_) == 0) {
        Free();
    }
}

void CIOBuffer::Free()
{
    const LONG bucketIndex = InterlockedDecrement(&g_freeBuffer) & 0x0f;
    BufferBucket& bucket = g_freeBuffers[static_cast<std::size_t>(bucketIndex)];

    std::lock_guard<std::mutex> guard(bucket.lock);
    next_ = bucket.head;
    bucket.head = this;
}

char* CIOBuffer::Data()
{
    return storage_;
}

const char* CIOBuffer::Data() const
{
    return storage_;
}

std::size_t CIOBuffer::Size() const
{
    return static_cast<std::size_t>(size_);
}

std::size_t CIOBuffer::Capacity() const
{
    return kCapacity;
}

LONG CIOBuffer::RefCount() const
{
    return refCount_;
}

void CIOBuffer::Resize(std::size_t size)
{
    size_ = static_cast<LONG>(std::min(size, kCapacity));
}

} } // namespace dbsvrt::net
