#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mainsvrt {
namespace protocol { struct InventoryItem; }

using CookingAmounts = std::array<std::uint32_t,7>;
constexpr std::uint32_t cookingDelayMilliseconds = 10000;

// +4F4h is mode+1 until the callback predecrements it. These quantities are
// overwritten even by a rejected busy request. The deadline is shared with
// FishTrap and belongs to CharacterProfile::sharedActivityDeadline, not here.
struct CookingState {
    std::uint32_t mode = 0;
    CookingAmounts amounts{};
};
struct CookingItemAmount {
    std::uint16_t index = 0;
    std::uint32_t quantity = 0;
};
struct CookingPlan {
    std::array<CookingItemAmount,4> ingredients{};
    std::size_t ingredientCount = 0;
    std::array<CookingItemAmount,7> outputs{};
    std::size_t outputCount = 0;
    std::uint32_t fee = 0;
};
struct CookingFunding {
    std::array<std::uint32_t,4> ingredientIds{};
    std::uint32_t walletId = 0;
};

bool BuildCookingPlan(std::uint32_t mode, const CookingAmounts& amounts, CookingPlan& result);
bool FundCookingPlan(const CookingPlan& plan, const std::vector<protocol::InventoryItem>& inventory,
    std::uint32_t walletId, CookingFunding& result);

enum class CookingStart { Started, Busy, Unfunded, InvalidMode };
CookingStart BeginCooking(CookingState& state, std::uint32_t& sharedDeadline, std::uint32_t now,
    std::uint8_t mode, const CookingAmounts& amounts, bool alreadyCooking,
    const std::vector<protocol::InventoryItem>& inventory, std::uint32_t walletId);
enum class CookingVisit { NotDue, Rejected, Ready };
CookingVisit TakeDueCooking(CookingState& state, bool active, std::uint32_t sharedDeadline,
    std::uint32_t now, CookingPlan& result);

// The item family's virtual+78h can deliberately leave a nonplural item
// unchanged on a partial request. Erasure uses its full family audit words.
enum class CookingDebit { Quiet, Quantity, Erase };
CookingDebit PlanCookingDebit(const protocol::InventoryItem& item, std::uint32_t amount) noexcept;
const char* CookingInsertErrorFormat(std::uint32_t mode, std::size_t output) noexcept;
} // namespace mainsvrt
