#pragma once
#include <cstdint>

namespace mainsvrt {
struct CharacterProfile;
struct PaidDeathBuffPlan {
    std::uint32_t fee = 0;
    std::uint32_t remainingSeconds = 0;
};
PaidDeathBuffPlan PlanPaidDeathBuffPurchase(std::uint8_t level, std::uint8_t selection, std::uint8_t hours) noexcept;
void ApplyPaidDeathBuffs(CharacterProfile& profile, bool countDeath) noexcept;
namespace character_transient_state {
constexpr std::uint32_t linkedRevivalOffer = 8;
constexpr std::uint32_t pairedPvpDefeat = 16;
constexpr std::uint32_t killedPlayerKiller = 32;
constexpr std::uint32_t killedByPlayerKiller = 64;
constexpr std::uint32_t reducedRevivalLoss = 128;
constexpr std::uint32_t noRevivalLoss = 256;
}
struct RevivalPenalty {
    bool notify = false;
    std::uint64_t amount = 0;
};
// Original4643A0; producer eligibility remains separate from penalty consumption.
RevivalPenalty PlayerRevivalPenalty(CharacterProfile& profile, std::uint32_t terrain);
} // namespace mainsvrt
