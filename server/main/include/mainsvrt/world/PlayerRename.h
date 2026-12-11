#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace mainsvrt {
namespace protocol { struct InventoryItem; }
namespace player_rename {
constexpr std::uint16_t scrollIndex = 639;
constexpr std::uint8_t cooldownEffect = 97;
constexpr std::uint32_t cooldownSeconds = 1814400;
constexpr std::uint64_t extendedCooldownMask = 0x800000ull;
constexpr std::uint64_t rejectsFreshEffectMask = 0x80000ull;
constexpr std::size_t maximumNameBytes = 14;
}
namespace guild_rename {
constexpr std::uint16_t scrollIndex = 640;
}

enum class PlayerRenameAdmission { Accepted, Cooldown, InvalidName, MissingScroll };

//46CEA0: only checks possession; the successful reply performs the later debit.
PlayerRenameAdmission AdmitPlayerRename(std::uint64_t extendedMagic,
    const std::string& currentName, const std::string& proposedName,
    bool localizedNameValid, bool scrollPresent) noexcept;
struct PlayerRenameScroll { bool found = false;std::uint32_t id = 0; };
PlayerRenameScroll FindPlayerRenameScroll(const std::vector<protocol::InventoryItem>& inventory) noexcept;
PlayerRenameScroll FindGuildRenameScroll(const std::vector<protocol::InventoryItem>& inventory) noexcept;
std::uint32_t PlayerRenameDeadline(std::uint32_t epochNow) noexcept;
bool CanInstallFreshPlayerRenameEffect(std::uint64_t magic) noexcept;
bool PlayerRenameEffectExpired(std::uint32_t expiry, std::uint32_t epochNow) noexcept;

struct LoadedPlayerRenameEffect {
    bool linked = false;
    bool deletePersistedRow = false;
    std::uint32_t remainingSeconds = 0;
};
//4094F0 samples time twice: equality is live; the subtraction is not clamped.
LoadedPlayerRenameEffect LoadPlayerRenameEffect(std::uint32_t expiry,
    std::uint32_t comparisonNow, std::uint32_t remainingNow) noexcept;

struct PlayerRenameReplyPlan {
    bool renameLiveAndIndex = false;
    bool consumeScroll = false;
    bool updateGuildMemberName = false;
    bool removeCooldown = false;
    bool succeeded = false;
};
//46CFC0 has no pending-name/old-name/scroll revalidation. Invalidation skips
//only the live name/index mutation; success still debits/logs/caches/notifies.
PlayerRenameReplyPlan PlanPlayerRenameReply(std::uint8_t result, bool invalidated) noexcept;
} // namespace mainsvrt
