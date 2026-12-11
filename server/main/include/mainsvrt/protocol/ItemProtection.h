#pragma once

#include <array>
#include <cstdint>

namespace mainsvrt { namespace protocol {
struct InventoryItem;
namespace main_to_client { namespace itemProtection {
constexpr std::uint32_t infoFlag = 64;
constexpr std::uint32_t blockedInfo = 65;
} }
namespace main_to_db { namespace itemProtection {
constexpr std::uint8_t set = 1;
} }

std::array<std::uint8_t, 27> EncodeItemProtectionWrite(const InventoryItem& item, std::uint32_t ownerId);
std::array<std::uint8_t, 29> EncodeItemProtectionNotice(const InventoryItem& item);
std::array<std::uint8_t, 17> EncodeItemProtectionClearWrite(std::uint32_t itemId,
    std::uint32_t ownerId,std::uint8_t reason);
} } // namespace mainsvrt::protocol
