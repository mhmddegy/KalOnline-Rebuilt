#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt { namespace protocol {

namespace main_to_client { namespace revival_point {
constexpr std::uint8_t selected = 41;
constexpr std::uint8_t denied = 76;
}}

// Original C2S56 reads bd but forwards only the BYTE to 464A50.
bool DecodeRevivalPointSelection(std::uint8_t row, const std::uint8_t* data,
                                 std::size_t size, std::uint8_t& index);
std::array<std::uint8_t, 8> EncodeRevivalPointSave(std::uint32_t characterId, std::uint8_t index);

}} // namespace mainsvrt::protocol
