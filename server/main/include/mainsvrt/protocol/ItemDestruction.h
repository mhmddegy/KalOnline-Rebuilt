#pragma once

#include "mainsvrt/protocol/CharacterInventory.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt { namespace protocol {
namespace main_to_client { namespace item_destruction {
constexpr std::uint8_t reason = 4;
constexpr std::uint8_t equipped = 11;
} }
namespace main_to_db { namespace item_destruction {
constexpr std::uint8_t reason = 4;
} }
namespace main_to_db { namespace equipment_salvage {
constexpr std::uint8_t destructionReason = 45;
constexpr std::uint8_t armorRewardReason = 21;
} }
namespace main_to_db { namespace weapon_enhancement {
constexpr std::uint8_t materialReason = 46;
constexpr std::uint8_t attemptReason = 47;
} }
namespace main_to_client { namespace weapon_enhancement {
constexpr std::uint8_t paidFailure = 81;
constexpr std::uint8_t destroyed = 82;
} }

enum class EquipmentOperationMode : std::uint8_t { Salvage = 0, AddMaterial = 1, Enhance = 2 };

struct EquipmentOperation {
    EquipmentOperationMode mode;
    std::uint32_t itemId;
};

bool DecodeItemDestruction(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& itemId);
bool DecodeEquipmentOperation(std::uint8_t row, const std::uint8_t* data, std::size_t size, EquipmentOperation& request);
std::array<std::uint8_t, 8> EncodeItemDestructionRemoval(std::uint32_t itemId,
    std::uint8_t reason = main_to_client::item_destruction::reason);
std::array<std::uint8_t, 8> EncodeWeaponEnhancementDestroyed(std::uint32_t itemId);
// These are the three original class-specific Data3 audit words, not a raw SQL row.
ItemDeletionMetadata MakeItemDestructionMetadata(const InventoryItem& item) noexcept;

} } // namespace mainsvrt::protocol
