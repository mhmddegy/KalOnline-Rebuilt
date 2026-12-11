#pragma once
#include "mainsvrt/protocol/CharacterInventory.h"
#include <cstdint>
namespace mainsvrt {
enum class OwnedItemConsumption { Quiet, Quantity, Erase };
// Original item virtual+78. No state, wire, or caller-specific reason policy.
OwnedItemConsumption PlanOwnedItemConsumption(const protocol::InventoryItem& item,std::uint32_t amount) noexcept;
}
