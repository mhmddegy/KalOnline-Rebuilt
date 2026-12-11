#pragma once

#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

struct WorldEntryRequest {
    bool accepted = false;
    std::uint32_t z = 0;
};

bool DecodeWorldEntry(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                      WorldEntryRequest& request);
std::uint8_t WorldEntryBillingFlag(int country, std::uint32_t customerId);

} // namespace protocol
} // namespace mainsvrt
