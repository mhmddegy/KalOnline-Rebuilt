#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace mainsvrt { namespace protocol {
struct InventoryItem;
namespace main_to_client { namespace itemPrefixChange {
constexpr std::uint8_t sameOrnamentPrefix = 54;
} }
std::vector<std::uint8_t> EncodeItemPrefixNotice(const InventoryItem& item);
namespace main_to_db { namespace itemPrefixChange {
constexpr std::uint8_t protectedFailure = 255;
constexpr std::uint8_t targetDestructionReason = 27;
constexpr std::uint8_t weaponRewardReason = 27;
constexpr std::uint8_t armorRewardReason = 21;
} }
// Runtime prefix identities are DWORDs. Data19 publishes only the low BYTE.
std::array<std::uint8_t,13> EncodeItemPrefixWrite(std::uint32_t itemId,std::uint32_t ownerId,
    std::int32_t prefixId,std::uint8_t priorProtectionMask);
} }
