#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt { namespace protocol {
namespace main_to_db { namespace itemTargetOperation {
constexpr std::uint8_t sourceReason = 21;
} }
struct ItemTargetRequest { std::uint32_t source; std::uint32_t target; };
bool DecodeItemTargetRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, ItemTargetRequest& request);
std::array<std::uint8_t, 8> EncodeItemEnduranceNotice(std::uint32_t itemId, std::uint8_t endurance);
std::array<std::uint8_t, 12> EncodeItemEnduranceWrite(std::uint32_t itemId, std::uint32_t ownerId, std::uint8_t endurance);
} } // namespace mainsvrt::protocol
