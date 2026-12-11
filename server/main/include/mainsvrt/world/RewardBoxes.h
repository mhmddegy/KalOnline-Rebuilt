#pragma once

#include "mainsvrt/world/GeneratedItems.h"
#include "mainsvrt/protocol/CharacterInventory.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace mainsvrt {

enum class RewardBoxKind { Small, Large };
enum class RewardBoxCommand { Arm, Open };
enum class RewardBoxVariant { Regular, Alternate };

// Original player+238, separate from persisted properties/general state+14.
struct RewardBoxState { std::uint32_t authorization = 0; };
enum class RewardBoxAction { Quiet, Armed, CapacityRejected, Exchange };
struct RewardBoxAdmission {
    RewardBoxAction action = RewardBoxAction::Quiet;
    std::uint32_t sourceId = 0;
    std::uint16_t sourceIndex = 0;
};
struct RewardBoxReward { std::int32_t index = 0, quantity = 0; };

// Original DWORD subtraction, followed by a signed capacity comparison. The
// caller supplies the actual map/exemption census; Money is not exempt.
std::int32_t RewardBoxUsedSlots(std::uint32_t mapSize, std::uint32_t questExemptions) noexcept;
RewardBoxAdmission BeginRewardBox(RewardBoxState& state, RewardBoxKind kind,
    RewardBoxCommand command, RewardBoxVariant variant, std::int32_t usedSlots,
    const std::vector<protocol::InventoryItem>& inventory) noexcept;
std::uint32_t RewardBoxRollMaximum(RewardBoxKind kind) noexcept;
// Pure integer classifier. Invalid internal kind/roll/variant leaves output
// unchanged; the normal shared RNG always supplies an in-range inclusive roll.
bool ClassifyRewardBoxRoll(RewardBoxKind kind, RewardBoxVariant variant,
    std::uint32_t inclusiveRoll, RewardBoxReward& reward) noexcept;
using RewardBoxRandom = std::function<std::uint32_t()>;
bool DrawRewardBoxReward(RewardBoxKind kind, RewardBoxVariant variant,
    const RewardBoxRandom& next, RewardBoxReward& reward);

enum class RewardBoxCreation { Created, Null, Unsupported };
enum class RewardBoxFailure { Creation, Insertion };
enum class RewardBoxExchangeStatus {
    Inserted, CreationFailed, InsertionFailed, UnsupportedCreation, InvalidCallbacks
};
struct RewardBoxExchangeResult {
    RewardBoxExchangeStatus status = RewardBoxExchangeStatus::InvalidCallbacks;
    unsigned createAttempts = 0;
};
struct RewardBoxExchangeHooks {
    std::function<void(std::uint32_t)> consume;
    std::function<RewardBoxCreation(const GeneratedItemRequest&, protocol::InventoryItem&)> create;
    std::function<int(protocol::InventoryItem&)> insert;
    std::function<void(protocol::InventoryItem&)> invalidate;
    std::function<void(RewardBoxFailure)> diagnostic;
};
// 456AD0: consume once; same factory request up to five null returns; the first
// nonnull item gets exactly one insertion attempt. No refund or RNG call here.
// Unsupported describes a recorded rebuild factory gap, not an Original null.
RewardBoxExchangeResult ExchangeRewardBox(const RewardBoxReward& reward,
    const RewardBoxExchangeHooks& hooks);
} // namespace mainsvrt
