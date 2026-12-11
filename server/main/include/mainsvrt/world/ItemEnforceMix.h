#pragma once

#include "mainsvrt/protocol/ItemEnforceMix.h"
#include "mainsvrt/world/ItemEnforceMixRules.h"

#include <array>
#include <cstdint>
#include <functional>

namespace mainsvrt {
namespace protocol { struct InventoryItem; }

struct ItemEnforceMixObject {
    bool found = false;
    std::uint32_t id = 0;
    std::int32_t index = 0;
    std::int32_t quantity = 0;
    std::uint32_t info = 0;
    ItemEnforceMixDefinition definition{};
    bool unsupportedOperand = false;
};
struct ItemEnforceMixInput {
    protocol::client_to_main::itemEnforceMix::Mode mode{};
    bool walletPresent = false;
    std::int32_t walletQuantity = 0;
    std::array<ItemEnforceMixObject, 5> items{};
};
enum class ItemEnforceMixOutcome { Ignored, Refused, Failed, Enforced, Mixed, PartialRefusal };
enum class ItemEnforceMixRefusal {
    None, Money, MissingTarget, MixedTarget, MissingReagent, ReagentQuantity,
    MissingArmor, MissingOptionA, MissingOptionB, SameOptions, Recipe, AlternateRecipe,
    RequiresLevel2
};
struct ItemEnforceMixPlan {
    ItemEnforceMixOutcome outcome = ItemEnforceMixOutcome::Refused;
    ItemEnforceMixRefusal refusal = ItemEnforceMixRefusal::None;
    std::uint32_t fee = 0;
    std::uint32_t reagentQuantity = 1;
    std::uint32_t firstClearInfo = 0;
    std::uint32_t finalInfo = 0;
    bool clearLevel1 = false;
    std::int32_t rewardIndex = 0;
    std::int32_t rawRoll = -1;
};
using ItemEnforceMixDraw = std::function<std::uint32_t()>;

//46E1B0/46F350/46EF90. Only the first admission draw occurs here. The second
// failure draw must occur after fee/options and the mode-specific notice order.
ItemEnforceMixPlan BeginItemEnforceMix(const ItemEnforceMixInput& input,
    const ItemEnforceMixDraw& draw);
struct ItemEnforceMixDamage {
    std::int32_t loss;
    std::int32_t endurance;
    bool destroyed;
};
ItemEnforceMixDamage FinishItemEnforceMixFailure(std::int32_t endurance,
    const ItemEnforceMixDraw& draw);

struct MixRewardCopy {
    std::array<protocol::MixMetadataWrite, 7> writes{};
    std::size_t count = 0;
    bool usesLegacyPrefixAddress = false;
    // Original Mix reads Special/Scale outside an ordinary armor object's allocation.
    bool sourceLayoutGap = false;
    bool rewardLayoutGap = false;
};
// Factory output is still IID0. Copy the exact seven fields in original order,
// then Info. Do not move writes after insertion, resolve the pointer to an ID,
// copy Version/endurance/Protect, or synthesize an unconditional postinsert21.
// The live rebuild's prefix object address preserves pointer->BYTE semantics;
// matching Original pointer bytes/allocator identity remain explicitly unverified.
MixRewardCopy CopyMixRewardFields(const protocol::InventoryItem& source,
    protocol::InventoryItem& reward, std::uint32_t sourceLegacyPrefixAddress);
} // namespace mainsvrt
