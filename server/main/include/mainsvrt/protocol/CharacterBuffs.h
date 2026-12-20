#pragma once

#include <array>
#include <vector>
#include <cstdint>
#include <cstddef>

namespace mainsvrt {
namespace protocol {

namespace main_to_db {
enum class StateMarkerMode : std::uint8_t { Insert = 0, Delete = 1, Update = 2 };
}

constexpr std::uint32_t knockoutMarkerInitialSeconds = 600;
using StateMarkerPacket = std::array<std::uint8_t, 13>;

enum class StateMarkerType : std::uint8_t {
    StoneShield = 1, ArcherFatalChance = 3, LinkedRevivalWeakness = 4, PhysicalAttackBuff = 5, MagicAttackBuff = 6, WildAccuracy = 9, WildStrength = 10,
    MovementBuff12 = 12, KnightProtect = 13, ProtectRange = 14,
    DeathExperienceProtection = 16, DeathCountProtection = 17,
    RestHpBuff = 18, RestMpBuff = 19,
    CocoonFury = 23, CocoonSureCritical = 25, ReinforceDefense = 27, ChantProtect = 28,
    Epoch30 = 30, Epoch31 = 31, Epoch32 = 32, EnchantWeapon = 36, AuraDefense = 37, ChantHealing = 38,
    StrengthenStrength = 46, StrengthenHealth = 47, StrengthenDexterity = 48, StrengthenIntelligence = 49, StrengthenFatal = 50, DamageBuff51 = 51, MonsterDefenseBuff52 = 52, MonsterHitBuff56 = 56, ProtectionCharges58 = 58, Knockout = 65, PlayerKillerDefeat = 66, PlayerKillerDeath = 67, Berserk = 69, ChantLightning = 70, ChantIce = 71, ChantFire = 72, ChantAccuracy = 73, ChantBattle = 74, ShieldResilience = 75,
    PlayerRenameCooldown = 97, GuildRenameCooldown = 98, AppearanceCooldown = 102, HealthBuff107 = 107
};

struct PaidDeathBuffRequest {
    std::uint8_t selection = 0;
    std::uint8_t hours = 0;
};
bool DecodePaidDeathBuffRequest(std::uint8_t row, const std::uint8_t* payload, std::size_t size,
    PaidDeathBuffRequest& request);
constexpr std::uint64_t deathExperienceProtectionMask = 0x80;
constexpr std::uint64_t deathCountProtectionMask = 0x100;
constexpr std::uint64_t knightProtectMagicMask = 0x4000;
constexpr std::uint64_t protectRangeMagicMask = 0x8000;
constexpr std::uint64_t cocoonFuryMagicMask = 0x02000000;
constexpr std::uint64_t cocoonSureCriticalMagicMask = 0x08000000;
constexpr bool IsCocoonSelfBuff(StateMarkerType type) noexcept
{
    return type == StateMarkerType::CocoonFury || type == StateMarkerType::CocoonSureCritical;
}
constexpr std::uint64_t protectionCharges58Mask = 0x10000;
constexpr bool IsChant(StateMarkerType type) noexcept
{
    return type == StateMarkerType::ChantProtect || type == StateMarkerType::ChantHealing ||
        type == StateMarkerType::ChantLightning || type == StateMarkerType::ChantIce || type == StateMarkerType::ChantFire ||
        type == StateMarkerType::ChantAccuracy || type == StateMarkerType::ChantBattle;
}
constexpr bool IsGroupTwoBuff(StateMarkerType type) noexcept
{
    return type == StateMarkerType::AuraDefense || type == StateMarkerType::ShieldResilience || type == StateMarkerType::Berserk || type == StateMarkerType::ReinforceDefense || type == StateMarkerType::StrengthenFatal || type == StateMarkerType::StrengthenStrength || type == StateMarkerType::StrengthenHealth ||
        type == StateMarkerType::StrengthenDexterity || type == StateMarkerType::StrengthenIntelligence ||
        type == StateMarkerType::StoneShield || type == StateMarkerType::EnchantWeapon || type == StateMarkerType::ArcherFatalChance || type == StateMarkerType::WildAccuracy || type == StateMarkerType::WildStrength ||
        type == StateMarkerType::KnightProtect || type == StateMarkerType::ProtectRange ||
        IsCocoonSelfBuff(type);
}
std::uint64_t PaidDeathBuffMask(StateMarkerType type) noexcept;
std::uint64_t TimedCombatBuffMask(StateMarkerType type) noexcept;

std::uint64_t EpochStateMask(StateMarkerType type) noexcept;
bool IsEpochStateMarker(StateMarkerType type) noexcept;
std::array<std::uint8_t, 7> EncodeExtendedState(std::uint32_t state);
std::array<std::uint8_t, 16> EncodeEpochStateAdd(std::uint64_t mask, std::uint32_t remaining);
std::array<std::uint8_t, 12> EncodeEpochStateRemove(std::uint64_t mask);

struct StateMarker {
    StateMarkerType type = StateMarkerType::Knockout;
    std::uint32_t remainingSeconds = 0;
    std::int32_t magnitude = 0;
    std::int32_t secondaryMagnitude = 0;
    //97 stores an absolute unsigned epoch;65/67 retain relative DWORD counters.
    std::uint32_t EpochExpiry() const noexcept { return remainingSeconds; }
};

// Original effects link at the head. Fresh same-type clones are discarded;
// loaded97 clones retain their individual callbacks and list positions.
class StateMarkers {
public:
    StateMarker* Find(StateMarkerType type) noexcept;
    const StateMarker* Find(StateMarkerType type) const noexcept;
    bool Attach(StateMarkerType type, std::uint32_t value);
    bool AttachHealthBuff107(std::uint32_t remaining, std::int32_t magnitude);
    void AttachLoadedEpoch(std::uint32_t expiry);
    void AttachLoadedEpoch(StateMarkerType type, std::uint32_t expiry);
    void AttachLoaded(StateMarkerType type, std::uint32_t value);
    bool AttachMovementBuff12(std::uint32_t deadline, std::int32_t magnitude);
    bool AttachAttackBuff(StateMarkerType type, std::uint32_t deadline, std::int32_t magnitude);
    bool AttachGroupTwoBuff(StateMarkerType type, std::uint32_t deadline, std::int32_t magnitude);
    bool AttachStoneShield(std::uint32_t deadline, std::int32_t absorption, std::int32_t defense);
    bool AttachOrRefreshLinkedRevivalWeakness(std::uint32_t deadline, bool& created);
    bool AttachOrRefreshRestBuff(StateMarkerType type, std::uint32_t deadline, std::int32_t magnitude, bool& created);
    void Remove(StateMarkerType type) noexcept;
    void RemoveAt(std::size_t index) noexcept;
    bool Empty() const noexcept { return entries_.empty(); }
    std::size_t Size() const noexcept { return entries_.size(); }
    StateMarker& At(std::size_t index) noexcept { return entries_[index]; }
    const StateMarker& At(std::size_t index) const noexcept { return entries_[index]; }
    std::vector<StateMarker>::const_iterator begin() const noexcept { return entries_.begin(); }
    std::vector<StateMarker>::const_iterator end() const noexcept { return entries_.end(); }
private:
    std::vector<StateMarker> entries_;
};

bool DecodeStateMarkers(const std::uint8_t*& cursor, const std::uint8_t* end, StateMarkers& markers);
StateMarkerPacket EncodeStateMarker(std::uint32_t characterId, StateMarkerType type,
    std::uint32_t remainingSeconds, main_to_db::StateMarkerMode mode);


} // namespace protocol
} // namespace mainsvrt
