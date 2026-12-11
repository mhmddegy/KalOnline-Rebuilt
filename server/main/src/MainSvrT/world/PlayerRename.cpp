#include "mainsvrt/world/PlayerRename.h"
#include "mainsvrt/protocol/CharacterInventory.h"

#include <cstring>

namespace mainsvrt {
namespace {
std::int32_t Signed(std::uint32_t value) noexcept
{
    std::int32_t result;
    std::memcpy(&result, &value, sizeof result);
    return result;
}

PlayerRenameScroll FindRenameScroll(const std::vector<protocol::InventoryItem>& inventory, std::uint16_t index) noexcept
{
    PlayerRenameScroll selected;
    for (const auto& item : inventory) {
        if (item.index != index || !item.SupportsGenericItemOperations() || Signed(item.quantity) < 1) continue;
        if (!selected.found || Signed(item.id) < Signed(selected.id)) selected = {true, item.id};
    }
    return selected;
}
}

PlayerRenameAdmission AdmitPlayerRename(std::uint64_t extendedMagic,
    const std::string& currentName, const std::string& proposedName,
    bool localizedNameValid, bool scrollPresent) noexcept
{
    if (extendedMagic & player_rename::extendedCooldownMask) return PlayerRenameAdmission::Cooldown;
    if (!localizedNameValid || proposedName.empty() || proposedName.size() > player_rename::maximumNameBytes ||
        proposedName == currentName) return PlayerRenameAdmission::InvalidName;
    return scrollPresent ? PlayerRenameAdmission::Accepted : PlayerRenameAdmission::MissingScroll;
}

PlayerRenameScroll FindPlayerRenameScroll(const std::vector<protocol::InventoryItem>& inventory) noexcept
{
    return FindRenameScroll(inventory, player_rename::scrollIndex);
}
PlayerRenameScroll FindGuildRenameScroll(const std::vector<protocol::InventoryItem>& inventory) noexcept
{
    return FindRenameScroll(inventory, guild_rename::scrollIndex);
}

std::uint32_t PlayerRenameDeadline(std::uint32_t epochNow) noexcept
{
    return epochNow + player_rename::cooldownSeconds;
}
bool CanInstallFreshPlayerRenameEffect(std::uint64_t magic) noexcept
{
    // Rename effects use group32 and the appearance effect uses group128. Neither matches 46B390's secondary group4 gate.
    return !(magic & player_rename::rejectsFreshEffectMask);
}
bool PlayerRenameEffectExpired(std::uint32_t expiry, std::uint32_t epochNow) noexcept
{
    return expiry < epochNow;
}
LoadedPlayerRenameEffect LoadPlayerRenameEffect(std::uint32_t expiry,
    std::uint32_t comparisonNow, std::uint32_t remainingNow) noexcept
{
    if (PlayerRenameEffectExpired(expiry, comparisonNow)) return {false, true, 0};
    return {true, false, expiry - remainingNow};
}
PlayerRenameReplyPlan PlanPlayerRenameReply(std::uint8_t result, bool invalidated) noexcept
{
    if (!result) return {false, false, false, true, false};
    return {!invalidated, true, true, false, true};
}
} // namespace mainsvrt
