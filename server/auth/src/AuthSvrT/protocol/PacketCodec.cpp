#include "authsvrt/protocol/PacketCodec.h"

#include <algorithm>
#include <cstring>

namespace authsvrt { namespace protocol {
namespace {

std::size_t StringBytes(const std::uint8_t* data, std::size_t bound)
{
    if (bound == 0) return 0;
    const auto* end = static_cast<const std::uint8_t*>(std::memchr(data, 0, bound));
    return end != nullptr ? static_cast<std::size_t>(end - data) + 1 : 0;
}

} // namespace

template<class UInt>
bool PacketWriter::Integer(UInt value)
{
    if (left_ < sizeof(value)) return false;
    auto bits = static_cast<std::uint64_t>(value);
    for (std::size_t i = 0; i < sizeof(value); ++i) {
        next_[i] = static_cast<std::uint8_t>(bits);
        bits >>= 8;
    }
    next_ += sizeof(value);
    left_ -= sizeof(value);
    return true;
}

bool PacketWriter::Byte(std::uint8_t value) { return Integer(value); }
bool PacketWriter::Word(std::uint16_t value) { return Integer(value); }
bool PacketWriter::Dword(std::uint32_t value) { return Integer(value); }
bool PacketWriter::Qword(std::uint64_t value) { return Integer(value); }

bool PacketWriter::String(const char* value)
{
    if (value == nullptr) return Byte(0);
    return Bytes(value, std::strlen(value) + 1);
}

bool PacketWriter::Bytes(const void* value, std::size_t size)
{
    if (size > left_) return false;
    if (size == 0) return true;
    std::memcpy(next_, value, size);
    next_ += size;
    left_ -= size;
    return true;
}

void PacketReader::Advance(std::size_t size)
{
    if (size != 0) next_ += size;
    left_ -= size;
}

template<class UInt>
bool PacketReader::Integer(UInt& value)
{
    if (left_ < sizeof(value)) return false;
    std::uint64_t decoded = 0;
    for (std::size_t i = 0; i < sizeof(value); ++i) {
        decoded |= std::uint64_t{next_[i]} << (8 * i);
    }
    value = static_cast<UInt>(decoded);
    Advance(sizeof(value));
    return true;
}

bool PacketReader::Byte(std::uint8_t& value) { return Integer(value); }
bool PacketReader::Word(std::uint16_t& value) { return Integer(value); }
bool PacketReader::Dword(std::uint32_t& value) { return Integer(value); }
bool PacketReader::Qword(std::uint64_t& value) { return Integer(value); }

bool PacketReader::ByteAsInt(std::int32_t& value)
{
    std::uint8_t byte;
    if (!Byte(byte)) return false;
    value = byte < 0x80 ? byte : static_cast<std::int32_t>(byte) - 0x100;
    return true;
}

bool PacketReader::WordAsUInt(std::uint32_t& value)
{
    std::uint16_t word;
    if (!Word(word)) return false;
    value = word;
    return true;
}

bool PacketReader::String(const char*& value)
{
    const auto count = StringBytes(next_, left_);
    if (count == 0) return false;
    value = reinterpret_cast<const char*>(next_);
    Advance(count);
    return true;
}

bool PacketReader::CopyString(char* value, std::size_t capacity)
{
    const auto count = StringBytes(next_, (std::min)(left_, capacity));
    return count != 0 && Bytes(value, count);
}

bool PacketReader::Bytes(void* value, std::size_t size)
{
    if (size > left_) return false;
    if (size != 0) std::memcpy(value, next_, size);
    Advance(size);
    return true;
}

bool PacketReader::View(const void*& value, std::size_t size)
{
    if (size > left_) return false;
    value = next_;
    Advance(size);
    return true;
}

const char* PacketReader::ScanString(std::size_t limit)
{
    const auto bound = (std::min)(left_, limit);
    const auto count = StringBytes(next_, bound);
    const char* result = count != 0 ? reinterpret_cast<const char*>(next_) : "";
    Advance(count != 0 ? count : bound);
    return result;
}

bool PacketReader::ScanCopyString(char* value, std::size_t capacity)
{
    if (capacity == 0) return false;
    const auto bound = (std::min)(left_, capacity);
    const auto count = StringBytes(next_, bound);
    if (count != 0) return Bytes(value, count);
    if (bound != 0) {
        Bytes(value, bound);
        value[bound - 1] = '\0';
    } else {
        *value = '\0';
    }
    return true;
}

} } // namespace authsvrt::protocol
