#pragma once

#include "mainsvrt/world/PlayerEvents.h"
#include "mainsvrt/world/GeneratedItems.h"
#include "mainsvrt/protocol/CharacterInventory.h"

#include <cstdint>
#include <functional>

namespace mainsvrt {
constexpr std::uint32_t moraHourMilliseconds = 3600000;
constexpr std::uint32_t moraEventFlag = 4;
using MoraClock = std::function<std::uint32_t()>;
using MoraRandom = std::function<std::uint32_t()>;

enum class MoraQuery { Quiet, BelowLevel, Eligible, Cooldown };
enum class MoraOutcome { Tie, Win, Invalid, Loss };
struct MoraReward {
    std::int32_t money = 0;
    std::int32_t itemIndex = 0;
    std::int32_t itemQuantity = 0;
};
enum class MoraPlayStatus { Quiet, Played, InvalidCallbacks };
struct MoraRound {
    MoraPlayStatus status = MoraPlayStatus::Quiet;
    std::uint8_t hand = 0;
    std::uint8_t drawn = 0;
    MoraOutcome outcome = MoraOutcome::Tie;
    std::uint16_t replyStreak = 0;
    bool finished = false;
    MoraReward reward;
};

// Query alone checks signedLV>=5. Eligible queries can create a list node.
MoraQuery QueryMora(PlayerEventList& events, bool enabled, std::int32_t level,
    const MoraClock& clock);
// No query/level prerequisite. Exactly one full-DWORD shared draw per admitted
// play. Completion samples clock again after the draw and commits state before
// returning its reward plan. Ties return0 without changing packed state.
MoraRound PlayMora(PlayerEventList& events, bool enabled, std::uint8_t hand,
    const MoraClock& clock, const MoraRandom& next);

enum class MoraRewardKind { Money, Item };
enum class MoraCreation { Created, Null, Unsupported };
enum class MoraAwardStatus { NotRequested, Inserted, CreationNull, UnsupportedCreation, InsertionFailed, InvalidCallbacks };
struct MoraAwards {
    MoraAwardStatus money = MoraAwardStatus::NotRequested;
    MoraAwardStatus item = MoraAwardStatus::NotRequested;
};
struct MoraRewardHooks {
    std::function<MoraCreation(const GeneratedItemRequest&, protocol::InventoryItem&)> create;
    std::function<int(protocol::InventoryItem&, MoraRewardKind)> insert;
    std::function<void(protocol::InventoryItem&)> invalidate;
    std::function<void(std::int32_t)> moneyInsertionFailure;
};
// One factory attempt per requested reward, money first; no reroll/refund.
// Money accepts nonzero insertion; the extra item accepts exactly1. The caller
// sends its round reply after this function, including after queue failure.
MoraAwards AwardMora(const MoraReward& reward, const MoraRewardHooks& hooks);
} // namespace mainsvrt
