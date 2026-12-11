#pragma once

namespace mainsvrt {
namespace protocol { struct InventoryItem; }
namespace item_specialty_token {
constexpr unsigned hp = 14;
constexpr unsigned charming = 82;
constexpr unsigned repair = 84;
constexpr unsigned changePrefix = 88;
constexpr unsigned protect = 99;
}
enum class ItemTargetOperation { None, Repair, Protect, Charm, ChangePrefix, Unsupported };
bool RepairItemEndurance(protocol::InventoryItem& target) noexcept;
bool IsSpentEquipment(const protocol::InventoryItem& target) noexcept;
} // namespace mainsvrt
