#pragma once

#include <cstddef>
#include <windows.h>

namespace authsvrt { namespace net {

class CIOBuffer {
    friend class CIOSocket;

public:
    static constexpr std::size_t kCapacity = 8000;

    static CIOBuffer* Alloc();
    static void FreeAll();

    void AddRef();
    void Release();

    char* Data() { return m_buffer; }
    const char* Data() const { return m_buffer; }
    DWORD Size() const { return m_size; }
    void SetSize(DWORD size) { m_size = size; }

private:
    CIOBuffer() = default;
    CIOBuffer(const CIOBuffer&) = delete;
    CIOBuffer& operator=(const CIOBuffer&) = delete;
    void Free();

    char m_buffer[kCapacity];
    DWORD m_size;
    volatile LONG m_refCount;
    CIOBuffer* m_next;
};

static_assert(sizeof(CIOBuffer) == 0x1F4C, "CIOBuffer must retain its original Win32 layout");

} } // namespace authsvrt::net
