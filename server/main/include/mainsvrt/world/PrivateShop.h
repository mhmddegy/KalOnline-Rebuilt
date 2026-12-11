#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <string>

namespace mainsvrt {

struct PrivateShop {
    using Listing = std::array<std::uint8_t, 30>;
    static constexpr std::size_t maximumListings = 16;
    static constexpr std::size_t maximumTitle = 64;
    std::map<std::uint32_t, Listing> listings;
    std::string title;
    std::uint32_t revision = 0;
};

} // namespace mainsvrt
