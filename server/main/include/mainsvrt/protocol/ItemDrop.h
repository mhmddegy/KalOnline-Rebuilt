#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

namespace main_to_client {
namespace item_drop {
constexpr std::uint8_t reason = 11;
}
}
namespace main_to_db {
namespace item_drop {
constexpr std::uint8_t reason = 11;
}
}

struct ItemDropRequest {
    std::uint32_t itemId;
    std::int32_t count;
};

bool DecodeItemDrop(std::uint8_t row, const std::uint8_t* data, std::size_t size, ItemDropRequest& request);
std::array<std::uint8_t, 8> EncodeItemDropRemoval(std::uint32_t itemId);

} // namespace protocol
} // namespace mainsvrt
