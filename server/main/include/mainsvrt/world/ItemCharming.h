#pragma once

#include "mainsvrt/protocol/ItemCharming.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <cstdint>
#include <functional>

namespace mainsvrt {
namespace protocol { struct InventoryItem; }

using ItemCharmingDraw = std::function<std::uint32_t()>;

enum class ItemCharmingOutcome { Refused, Success, ProtectedFailure, EnduranceLoss, Destroyed };

struct ItemCharmingResult {
    ItemCharmingOutcome outcome = ItemCharmingOutcome::Refused;
    std::uint8_t priorProtectionMask = 0;
    std::uint8_t newValue = 0;
    // The original signed DWORD can become negative. InventoryItem currently
    // retains the surviving wire BYTE; a destroyed row is represented there by0.
    std::int32_t endurance = 0;
    std::int32_t compensationQuantity = 0;
};

// Shared by the recovered charm and prefix destruction paths.
std::int32_t ItemCharmingCompensation(const protocol::InventoryItem& target,
    const CItemDefinitions::Definition& definition,std::int32_t effectiveGrade) noexcept;

//429100/42B210. Uses the caller's shared unsigned RNG stream, including a draw
// for100% rates. Does not clear Info64, consume the source or alter ownership.
// Success: persist Data17(priorProtectionMask), clear64, publish92.
// ProtectedFailure: persist short21, clear64, publish92.
// EnduranceLoss: publish91 then persist18. Destroyed: publish91/0, persist3,
// attempt reward517 when compensationQuantity>0, then invalidate the target.
// Every non-refused outcome then consumes one source, followed by dispatcher cleanup.
ItemCharmingResult BeginItemCharming(protocol::InventoryItem& target,
    const CItemDefinitions::Definition& definition, int prefixLevel,
    protocol::main_to_db::itemCharming::Property property, const ItemCharmingDraw& draw);
} // namespace mainsvrt
