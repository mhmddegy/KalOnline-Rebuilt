#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {

struct CharacterProperties;

namespace protocol {

struct MovementDelta {
    std::int8_t x;
    std::int8_t y;
    std::int8_t z;
};

bool DecodeMovementDelta(std::uint8_t row, const std::uint8_t* data, std::size_t size, MovementDelta& delta);
std::array<std::uint8_t, 10> EncodePlayerMovement(std::uint32_t id, const MovementDelta& delta, bool endpoint);
std::array<std::uint8_t, 21> EncodePositionCorrection(std::uint32_t id, const CharacterProperties& position);

} // namespace protocol
} // namespace mainsvrt
