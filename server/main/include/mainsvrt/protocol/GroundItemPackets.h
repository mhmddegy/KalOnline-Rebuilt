#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

namespace main_to_client {
namespace ground_item {
constexpr std::uint8_t notOwner = 23;
}
}

struct GroundItemPickupRequest {
    std::uint32_t sceneId;
    std::uint32_t tileX;
    std::uint32_t tileY;
};

bool DecodeGroundItemPickup(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                             GroundItemPickupRequest& request);
std::array<std::uint8_t, 21> EncodeGroundItemCreated(std::uint16_t index, std::uint32_t sceneId,
    std::uint32_t x, std::uint32_t y, std::uint32_t count);
std::array<std::uint8_t, 7> EncodeGroundItemRemoved(std::uint32_t sceneId);

} // namespace protocol
} // namespace mainsvrt
