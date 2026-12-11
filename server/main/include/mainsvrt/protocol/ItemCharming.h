#pragma once

#include <array>
#include <cstdint>

namespace mainsvrt { namespace protocol {
namespace main_to_db { namespace itemCharming {
enum class Property : std::uint8_t {
    hit = 9, dodge = 10, defense = 15, attack = 27, magic = 28
};
constexpr std::uint32_t protectionFlag = 64;
constexpr std::uint8_t clearProtection = 0;
} }

//429100/42B210 use the original mask (0 or64), rather than a boolean.
std::array<std::uint8_t,14> EncodeItemCharmWrite(std::uint32_t itemId, std::uint32_t ownerId,
    main_to_db::itemCharming::Property property, std::uint8_t value, std::uint8_t priorProtectionMask);
// Protected failed charms use Data21's short clear branch, without metadata/count.
std::array<std::uint8_t,17> EncodeItemCharmProtectionClear(std::uint32_t itemId, std::uint32_t ownerId,
    main_to_db::itemCharming::Property property);
} }
