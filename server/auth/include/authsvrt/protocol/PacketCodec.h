#pragma once

#include <cstddef>
#include <cstdint>

namespace authsvrt { namespace protocol {

class PacketWriter {
public:
    PacketWriter(void* data, std::size_t capacity)
        : next_(static_cast<std::uint8_t*>(data)), left_(capacity) {}

    bool Byte(std::uint8_t value);
    bool Word(std::uint16_t value);
    bool Dword(std::uint32_t value);
    bool Qword(std::uint64_t value);
    bool String(const char* value);
    bool Bytes(const void* value, std::size_t size);

    std::size_t Remaining() const { return left_; }

private:
    template<class UInt> bool Integer(UInt value);

    std::uint8_t* next_;
    std::size_t left_;
};

class PacketReader {
public:
    PacketReader(const void* data, std::size_t size)
        : next_(static_cast<const std::uint8_t*>(data)), left_(size) {}

    bool Byte(std::uint8_t& value);
    bool ByteAsInt(std::int32_t& value);
    bool Word(std::uint16_t& value);
    bool WordAsUInt(std::uint32_t& value);
    bool Dword(std::uint32_t& value);
    bool Qword(std::uint64_t& value);

    // Strict forms leave cursor and output untouched when input is incomplete.
    bool String(const char*& value);
    bool CopyString(char* value, std::size_t capacity);
    bool Bytes(void* value, std::size_t size);
    bool View(const void*& value, std::size_t size);

    // Scanner forms consume up to the given bound, even without a terminator.
    const char* ScanString(std::size_t limit);
    bool ScanCopyString(char* value, std::size_t capacity);

    std::size_t Remaining() const { return left_; }

private:
    template<class UInt> bool Integer(UInt& value);
    void Advance(std::size_t size);

    const std::uint8_t* next_;
    std::size_t left_;
};

} } // namespace authsvrt::protocol
