#pragma once

#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/ItemPrefixChangeRules.h"

#include <array>
#include <cstdint>
#include <functional>

namespace mainsvrt {
namespace protocol { struct InventoryItem; }

using ItemPrefixChangeDraw = std::function<std::uint32_t()>;
using ItemPrefixChangeLookup = std::function<bool(std::int32_t)>;
// Bind the existing verified charm compensation math once, without copying tables.
// This callback is called only for a destroyed target with signed effective grade>=40.
using ItemPrefixChangeCompensation = std::function<std::int32_t(
    const protocol::InventoryItem&, const CItemDefinitions::Definition&, std::int32_t)>;

enum class ItemPrefixChangeOutcome { Refused, Changed, ProtectedFailure, EnduranceLoss, Destroyed, SameOrnamentPrefix };
enum class ItemPrefixChangeRewardFamily { Weapon, Defense };

struct ItemPrefixChangeResult {
    ItemPrefixChangeOutcome outcome = ItemPrefixChangeOutcome::Refused;
    std::int32_t selectedPrefixId = 0;
    std::uint8_t priorProtectionMask = 0;
    std::int32_t endurance = 0;
    std::int32_t compensationQuantity = 0;
    ItemPrefixChangeRewardFamily rewardFamily = ItemPrefixChangeRewardFamily::Weapon;
};

//4297B0/42B710/42CD20, matching-D7 static contract. No grade/country/application-count gate.
// livePrefixId must retain the full signed resolved-prefix identity. It must NOT
// be reconstructed from the wire BYTE or used as a permanent shadow of that BYTE.
// Root integration can bind it directly after widening InventoryItem.prefix.
// Changed mutates only livePrefixId; caller writes Data19 with the old mask before
// clearing Info64 and publishing92 for weapon/defense. Ornaments always write
// mask0, preserve Info64 and publish the common15-byte row. SameOrnamentPrefix
// sends error54 and consumes the source without a target write or endurance loss.
// ProtectedFailure leaves weapon/defense endurance/count alone.
// Unprotected same-result loses exactly5 after the one selection draw; no extra RNG.
// The model never clears Info64, consumes source, publishes packets or unlinks rows.
// Caller uses target deletion reason27, source reason21; reward reason is27 for
// Weapon and21 for Defense. Numeric wire constants belong to the protocol header.
ItemPrefixChangeResult BeginItemPrefixChange(protocol::InventoryItem& target,
    const CItemDefinitions::Definition& definition, std::int32_t oldPrefixLevel,
    std::int32_t& livePrefixId, const ItemPrefixChangeRules& rules,
    const ItemPrefixChangeLookup& lookup, const ItemPrefixChangeDraw& draw,
    const ItemPrefixChangeCompensation& compensation);
} // namespace mainsvrt
