#include "authsvrt/net/IOBuffer.h"
#include "authsvrt/system/SpinLock.h"

#include <type_traits>

namespace authsvrt { namespace net {
namespace {

struct CSlot {
    CIOBuffer* head = nullptr;
    system::CIOSpinLock lock;
};

static_assert(sizeof(CSlot) == 8, "CIOBuffer slot must retain its original Win32 layout");
static_assert(std::is_trivially_destructible<CSlot>::value, "IOCP CRT cleanup drains the static buffer slots");

constexpr LONG kSlotMask = 3;
CSlot g_slots[kSlotMask + 1];
volatile LONG g_nAllocBuffer = -1;
volatile LONG g_nFreeBuffer = 0;

} // namespace

CIOBuffer* CIOBuffer::Alloc()
{
    static_assert(offsetof(CIOBuffer, m_size) == 0x1F40, "CIOBuffer size offset");
    static_assert(offsetof(CIOBuffer, m_refCount) == 0x1F44, "CIOBuffer reference offset");
    static_assert(offsetof(CIOBuffer, m_next) == 0x1F48, "CIOBuffer link offset");

    CSlot& slot = g_slots[InterlockedIncrement(&g_nAllocBuffer) & kSlotMask];
    slot.lock.Enter();
    CIOBuffer* buffer = slot.head;
    if (buffer != nullptr) slot.head = buffer->m_next;
    slot.lock.Leave();

    if (buffer == nullptr) buffer = new CIOBuffer;
    buffer->m_size = 0;
    buffer->m_refCount = 1;
    buffer->m_next = nullptr;
    return buffer;
}

void CIOBuffer::AddRef()
{
    InterlockedIncrement(&m_refCount);
}

void CIOBuffer::Release()
{
    if (InterlockedDecrement(&m_refCount) == 0) Free();
}

void CIOBuffer::Free()
{
    CSlot& slot = g_slots[InterlockedDecrement(&g_nFreeBuffer) & kSlotMask];
    slot.lock.Enter();
    m_next = slot.head;
    slot.head = this;
    slot.lock.Leave();
}

void CIOBuffer::FreeAll()
{
    for (CSlot& slot : g_slots) {
        slot.lock.Enter();
        while (slot.head != nullptr) {
            CIOBuffer* buffer = slot.head;
            slot.head = buffer->m_next;
            delete buffer;
        }
        slot.lock.Leave();
    }
}

} } // namespace authsvrt::net
