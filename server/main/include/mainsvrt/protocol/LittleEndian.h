#pragma once

#include <cstdint>

namespace mainsvrt {
namespace protocol {

inline std::uint16_t ReadU16(const std::uint8_t* bytes)
{
    return static_cast<std::uint16_t>(bytes[0] | (std::uint16_t{bytes[1]} << 8));
}

inline std::uint32_t ReadU32(const std::uint8_t* bytes)
{
    return ReadU16(bytes) | (std::uint32_t{ReadU16(bytes + 2)} << 16);
}

inline std::uint64_t ReadU64(const std::uint8_t* bytes)
{
    return ReadU32(bytes) | (std::uint64_t{ReadU32(bytes + 4)} << 32);
}

inline std::uint8_t* WriteU16(std::uint8_t* bytes, std::uint16_t value)
{
    bytes[0] = static_cast<std::uint8_t>(value);
    bytes[1] = static_cast<std::uint8_t>(value >> 8);
    return bytes + 2;
}

inline std::uint8_t* WriteU32(std::uint8_t* bytes, std::uint32_t value)
{
    auto* high = WriteU16(bytes, static_cast<std::uint16_t>(value));
    return WriteU16(high, static_cast<std::uint16_t>(value >> 16));
}

inline std::uint8_t* WriteU64(std::uint8_t* bytes, std::uint64_t value)
{
    auto* high = WriteU32(bytes, static_cast<std::uint32_t>(value));
    return WriteU32(high, static_cast<std::uint32_t>(value >> 32));
}

} // namespace protocol
} // namespace mainsvrt
