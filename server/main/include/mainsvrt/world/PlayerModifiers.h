#pragma once

#include "mainsvrt/world/ItemModifiers.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {

enum class PlayerAttribute : std::uint8_t { Strength, Health, Intelligence, Wisdom, Dexterity };

struct PlayerAttributeValues {
    std::int32_t strength = 0;
    std::int32_t health = 0;
    std::int32_t intelligence = 0;
    std::int32_t wisdom = 0;
    std::int32_t dexterity = 0;
};

struct PlayerCombatChannels {
    std::int32_t hit = 0;
    std::int32_t dodge = 0;
    std::int32_t minimumPhysical = 0;
    std::int32_t maximumPhysical = 0;
    std::int32_t minimumMagic = 0;
    std::int32_t maximumMagic = 0;
    std::array<std::int32_t,2> defense{};
    std::int32_t absorption = 0;
    std::int32_t attackSpeed = 0;
    // Fire, ice, lightning, curse, palsy. Original has no percent-resistance cases.
    std::array<std::int32_t,5> resistances{};
};

struct PlayerCombatPercentChannels {
    std::int32_t hit = 0;
    std::int32_t dodge = 0;
    std::int32_t minimumPhysical = 0;
    std::int32_t maximumPhysical = 0;
    std::int32_t minimumMagic = 0;
    std::int32_t maximumMagic = 0;
    std::array<std::int32_t,2> defense{};
    std::int32_t absorption = 0;
    std::int32_t attackSpeed = 0;
};

struct PlayerDerivedChannels {
    std::int32_t maximumHp = 0;
    std::int32_t maximumMp = 0;
    PlayerCombatChannels combat;
};

struct PlayerModifierBase {
    PlayerAttributeValues attributes;
    std::int32_t level = 0;
    std::int32_t characterClass = 0;
    std::int32_t currentHp = 0;
    std::int32_t currentMp = 0;
};

struct PlayerModifierExternalChannels {
    // Existing weapon/armor/passive owners can project their raw contributions
    // here without transferring ownership or adding them to Initialize twice.
    PlayerCombatChannels combat;
    // Flat HP/MP producers, including the existing vitality passive, remain
    // outside the percentage applied to the base resource channel.
    std::int32_t flatMaximumHp = 0;
    std::int32_t flatMaximumMp = 0;
    std::int32_t absoluteInternal31 = 0;
    std::int32_t percentInternal31 = 0;
};

enum class PlayerModifierNoticeShape { AttributeAndWords, Words, Movement };
enum class PlayerModifierAudience { Owner, Sight };

struct PlayerModifierNotice {
    ItemModifierProperty property = ItemModifierProperty::Strength;
    PlayerModifierNoticeShape shape = PlayerModifierNoticeShape::Words;
    PlayerModifierAudience audience = PlayerModifierAudience::Owner;
    // Attribute shapes begin with an effective BYTE; other values project to WORDs.
    // Movement's actor DWORD is supplied by the session owner, not by this model.
    std::array<std::int32_t,6> values{};
    std::size_t count = 0;
};

struct PlayerModifierResult {
    bool handled = false;
    bool hasNotice = false;
    PlayerModifierNotice notice;
    // The owner performs these after sending the private notice. Original's
    // percent-MP path looks up/releases a party but dispatch argument8 does nothing.
    bool partyHpChanged = false;
    bool partyLookupOnly = false;
};

// Named channels mirror recovered ownership, not packet layout. Raw derived
// channels combine base contributions, gear, passives and flat effects BEFORE
// their percent getter. Do not reset them when applying/removing one effect.
struct PlayerModifierState {
    PlayerModifierBase base;
    PlayerAttributeValues absoluteAttributes;
    PlayerAttributeValues percentAttributes;
    PlayerDerivedChannels derived;
    PlayerCombatPercentChannels percentCombat;
    std::int32_t flatMaximumHp = 0;
    std::int32_t flatMaximumMp = 0;
    std::int32_t percentMaximumHp = 0;
    std::int32_t percentMaximumMp = 0;
    std::int32_t absoluteInternal31 = 0;
    std::int32_t percentInternal31 = 0;
    std::int32_t absoluteInternal36 = 0;
    std::int32_t percentMovementSpeed = 0;
    std::int32_t percentInternal33 = 0;
    std::int32_t percentInternal37 = 0;
    std::int32_t currentHp = 0;
    std::int32_t currentMp = 0;
    PlayerModifierExternalChannels external;

    //40AE20/451D20. Invoke once before passive/equipment producers. Classes
    // outside the recovered0..2 domain returnfalse without altering this state;
    // the Original's unchecked table indexing has no invented fallback formula.
    bool Initialize(const PlayerModifierBase& input) noexcept;

    // Rebase only the saved producer's contribution while keeping all live
    // channels. These silent arithmetic operations do not encode allocation or
    // level-up policy, notices, resource clamps or persistence.
    void RebaseAttribute(PlayerAttribute attribute,std::int32_t newSavedValue) noexcept;
    void RebaseLevel(std::int32_t newLevel) noexcept;

    // Refresh projections before evaluating getters/effects; these methods do
    // not emit notices, recompute contributions or clamp the current resources.
    void SetExternalChannels(const PlayerModifierExternalChannels& input) noexcept;
    void SetCurrentVitals(std::int32_t hp,std::int32_t mp) noexcept;
    std::int32_t CurrentHp() const noexcept { return currentHp; }
    std::int32_t CurrentMp() const noexcept { return currentMp; }

    std::int32_t Attribute(PlayerAttribute attribute) const noexcept;
    std::int32_t MaximumHp() const noexcept;
    std::int32_t MaximumMp() const noexcept;
    std::int32_t Hit() const noexcept;
    std::int32_t Dodge() const noexcept;
    std::int32_t MinimumPhysicalAttack() const noexcept;
    std::int32_t MaximumPhysicalAttack() const noexcept;
    std::int32_t MinimumMagicAttack() const noexcept;
    std::int32_t MaximumMagicAttack() const noexcept;
    std::int32_t Defense(std::size_t channel) const noexcept;
    std::int32_t Absorption() const noexcept;
    std::int32_t Resistance(std::size_t channel) const noexcept;
    std::int32_t AttackSpeed() const noexcept;

    //459840/45B100. Does not send packets, persist fields or change equipment.
    // One effect produces at most one semantic notice, then the party intent.
    PlayerModifierResult Modify(const ItemModifier& effect, bool apply) noexcept;

    // Silent raw contributions for existing passive/gear producers. Negative
    // entries remove contributions using the same DWORD arithmetic.
    void AddDerivedChannels(const PlayerDerivedChannels& delta) noexcept;
};

} // namespace mainsvrt
