#include "mainsvrt/world/PartyLoot.h"

namespace mainsvrt {
std::int32_t PartyMoneyShare(std::uint32_t quantity, std::size_t recipients) noexcept
{
    if (!recipients) return 0;
    const auto bits = quantity + static_cast<std::uint32_t>(recipients) - 1u;
    const auto signedNumerator = static_cast<std::int64_t>(bits) -
        ((bits & 0x80000000u) ? (std::int64_t{1} << 32) : 0);
    return static_cast<std::int32_t>(signedNumerator / static_cast<std::int64_t>(recipients));
}
bool PartyLootWithinRange(std::uint32_t x, std::uint32_t y,
                          std::uint32_t pickerX, std::uint32_t pickerY) noexcept
{
    const auto dx = std::int64_t{x} - pickerX;
    const auto dy = std::int64_t{y} - pickerY;
    return dx >= -640 && dx <= 640 && dy >= -640 && dy <= 640;
}
} // namespace mainsvrt
