#pragma once
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
// 44EAE2 uses CDQ/IDIV after a low-DWORD addition, not unsigned ceiling division.
std::int32_t PartyMoneyShare(std::uint32_t quantity, std::size_t recipients) noexcept;
bool PartyLootWithinRange(std::uint32_t x, std::uint32_t y,
                          std::uint32_t pickerX, std::uint32_t pickerY) noexcept;
} // namespace mainsvrt
