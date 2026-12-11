#pragma once

#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/world/ItemDefinitions.h"

namespace mainsvrt {

bool SupportsItemExchange(InventoryItemKind kind) noexcept;
// Main42EE90 equipment wrapper precedes427150: System2 never permits worn equipment.
// Country2 pay/version and malformed nonstackable counts remain separate contracts.
bool CanOfferItem(const protocol::InventoryItem& item, InventoryItemKind kind,
                   std::int32_t quantity, std::uint32_t systemFlags) noexcept;

} // namespace mainsvrt
