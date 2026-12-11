#pragma once

#include "dbsvrt/compat/Types.h"

#include <cstddef>

namespace dbsvrt { namespace net {

class CIOBuffer {
    friend class CIOSocket;

public:
    static constexpr std::size_t kCapacity = 8000;

    static CIOBuffer* Alloc(std::size_t capacity = kCapacity);
    static void FreeAll();

    void AddRef();
    void Release();
    void Free();

    char* Data();
    const char* Data() const;
    std::size_t Size() const;
    std::size_t Capacity() const;
    LONG RefCount() const;
    void Resize(std::size_t size);

private:
    CIOBuffer();

    char storage_[kCapacity];
    volatile LONG size_;
    volatile LONG refCount_;
    CIOBuffer* next_;
};

} } // namespace dbsvrt::net
