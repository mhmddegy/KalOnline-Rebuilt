#pragma once

#include <cstdint>
#include <limits>

namespace mainsvrt {
// The original stores these totals in signed DWORD fields, narrowing only on the wire.
constexpr std::int32_t AddCharacterPoints(std::int32_t value, std::int32_t change) noexcept
{
    std::int64_t result = static_cast<std::int64_t>(value) + change;
    if (result > (std::numeric_limits<std::int32_t>::max)()) {
        result -= (std::int64_t{1} << 32);
    } else if (result < (std::numeric_limits<std::int32_t>::min)()) {
        result += (std::int64_t{1} << 32);
    }
    return static_cast<std::int32_t>(result);
}
} // namespace mainsvrt
