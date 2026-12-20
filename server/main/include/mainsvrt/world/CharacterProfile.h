#pragma once

#include "mainsvrt/world/ArmorEquipment.h"
#include "mainsvrt/world/OrnamentEquipment.h"
#include "mainsvrt/world/CharacterGeneralState.h"
#include "mainsvrt/world/PairedPvp.h"
#include "mainsvrt/world/Cooking.h"
#include "mainsvrt/world/PlayerSaveCounter.h"
#include "mainsvrt/world/PlayerEvents.h"
#include "mainsvrt/world/PlayerModifiers.h"
#include "mainsvrt/world/StatRespec.h"
#include "mainsvrt/world/SkillReset.h"
#include "mainsvrt/world/GuildRegistry.h"

#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/QuestFlags.h"
#include "mainsvrt/protocol/MentoringPackets.h"
#include "mainsvrt/world/QuestDefinitions.h"

#include <cstddef>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt {

struct CharacterProperties {
    std::uint8_t* BaseProperty(std::uint8_t property);

    std::uint8_t level = 0;
    std::uint8_t specialty = 0;
    std::int32_t contribution = 0;
    std::uint64_t experience = 0;
    std::int32_t combatRole = 0; // Original signed DWORD+0x218; SQL GRole/wire fields narrow to a byte.
    std::uint8_t strength = 0;
    std::uint8_t health = 0;
    std::uint8_t intelligence = 0;
    std::uint8_t wisdom = 0;
    std::uint8_t dexterity = 0;
    std::uint32_t currentHp = 0;
    std::uint32_t currentMp = 0;
    std::int32_t propertyPoints = 0;
    std::int32_t skillPoints = 0;
    std::uint32_t killed = 0;
    std::uint8_t map = 0;
    std::uint32_t x = 0;
    std::uint32_t y = 0;
    std::uint32_t z = 0;
    std::uint32_t rage = 0;
    std::uint16_t direction = 1;
};

struct PhysicalAttackStats {
    int hit;
    int dodge;
    int minimumAttack;
    int maximumAttack;
};

struct MagicAttackStats {
    int minimumMagic;
    int maximumMagic;
};

struct EquippedWeapon {
    std::uint32_t itemId = 0;
    // Owns original occupancy bit12; independent of shield appearance word1.
    std::uint32_t twoHandedItemId = 0;
    std::uint16_t index = 0;
    int range = 0;
    int attackSpeed = 0;
    int hit = 0;
    int minimumAttack = 0;
    int maximumAttack = 0;
    int minimumMagic = 0;
    int maximumMagic = 0;
};

struct CharacterProfile {
    static constexpr std::size_t maxNameLength = 24;

    const protocol::PersistedSkill* ReinforceVitality() const;
    std::uint32_t MaximumHp() const;
    std::uint32_t MaximumMp() const;
    bool EnsureModifierState();
    void RefreshModifierSources();
    void RebaseModifierAttribute(std::uint8_t property);
    void RebaseModifierLevel();
    std::int32_t EffectiveAttribute(PlayerAttribute attribute) const;
    std::int32_t ElementalResistance(std::size_t channel) const;
    std::int32_t AttackSpeed() const;
    std::int32_t SkillInternal31(bool percent) const;
    std::int32_t MagePassiveChannel(std::size_t channel) const;
    std::int32_t RestingSkillRank() const;
    std::uint8_t BasePropertyPointCost(std::uint8_t property, std::uint8_t value) const;
    PhysicalAttackStats PhysicalAttack() const;
    PhysicalAttackStats UnequippedPhysicalAttack() const;
    int PhysicalDefense(int attackType) const;
    int PhysicalAbsorption() const;
    int MonsterHostilityPercent() const noexcept
    {
        return (magicState & protocol::knightProtectMagicMask) ? modifiers.percentInternal37 : 0;
    }
    MagicAttackStats MagicAttack() const;

    std::string name;
    std::uint8_t admin = 0; // Original player+456; grade 1 is blocked at load.
    std::uint8_t characterClass = 0;
    std::uint8_t face = 0;
    std::uint8_t hair = 0;
    std::uint8_t revivalId = 0;
    CharacterProperties properties;
    // Saved GID+1E0 and retained association/presentation are distinct from
    // combatRole+218. The listener registry owns guild/member snapshots.
    std::uint32_t guildId = 0;
    GuildLoadTrailer guildTrailer;
    bool guildAssociated = false;
    GuildPresentation guild;
    // Saved BYTE attributes remain in properties; effective signed channels are
    // initialized once when the first positive-modifier consumer is reached.
    bool modifiersActive = false;
    PlayerModifierState modifiers;
    StatRespecRuntime statRespec;
    // Live residual after a callback sets rank0 and deletes its slot. Reload
    // starts with no residual; a new learn adds its contribution independently.
    SkillResetPassiveProjection skillResetAdjustment;
    // General DWORD+0x118; existing KO/revival bool owners remain synchronized at the boundary.
    PairedPvpState pairedPvp;
    std::uint32_t generalState = 0;
    std::uint8_t cocoonSpecies = 0;
    std::uint8_t cocoonTier = 0;
    std::uint32_t cocoonLightningDeadline = 0;
    std::uint32_t cocoonTempestDeadline = 0;
    std::array<std::uint32_t, 3> cocoonPhysicalDeadlines{}; // Slots67,68 and70 retain separate clone deadlines across form exit.
    std::uint64_t magicState = 0; // Original QWORD+0x120; producers remain separately owned.
    std::uint64_t extendedMagicState = 0; // Original QWORD+0x130.
    // Original group4 effects are linked at the head and retain their position across refreshes.
    enum class PurgeEffect : std::size_t { Slow, Stun, Freeze, Poison, Count };
    std::uint64_t nextPurgeOrder = 0;
    std::array<std::uint64_t, static_cast<std::size_t>(PurgeEffect::Count)> purgeOrder{};
    void TrackPurgeEffect(PurgeEffect effect) noexcept { purgeOrder[static_cast<std::size_t>(effect)] = ++nextPurgeOrder; }
    // Transient type7 object remains after expiry to retain diminishing refresh history.
    bool stunTracked = false;
    enum class IceSlowChange { Rejected, Added, Refreshed, Reactivated };
    bool iceSlowTracked = false;
    bool iceSlowActive = false;
    std::uint32_t iceSlowDeadline = 0;
    std::uint32_t iceSlowRefreshes = 0;
    std::int32_t iceSlowMagnitude = 0;
    IceSlowChange AttachIceSlow(std::uint32_t now, std::uint32_t rank) noexcept
    {
        if (!rank || rank > 5) return IceSlowChange::Rejected;
        constexpr std::uint32_t shortening[] = {0, 25, 50, 75, 90, 95};
        const bool first = !iceSlowTracked, wasActive = iceSlowActive;
        if (iceSlowTracked && iceSlowRefreshes < 5) ++iceSlowRefreshes;
        else if (iceSlowTracked && iceSlowDeadline + 600000u > now) return IceSlowChange::Rejected;
        else iceSlowRefreshes = 0;
        const auto duration = 1000u * (rank + 2u);
        iceSlowDeadline = now + duration - shortening[iceSlowRefreshes] * duration / 100u;
        if (first) TrackPurgeEffect(PurgeEffect::Slow);
        iceSlowTracked = iceSlowActive = true;
        iceSlowMagnitude = -20 * static_cast<std::int32_t>(rank);
        if (first) return IceSlowChange::Added;
        return wasActive ? IceSlowChange::Refreshed : IceSlowChange::Reactivated;
    }
    bool IceSlowExpired(std::uint32_t now) const noexcept
    {
        return iceSlowActive && static_cast<std::int32_t>(iceSlowDeadline - now) <= 0;
    }
    bool freezeTracked = false;
    std::uint32_t freezeDeadline = 0, freezeRefreshes = 0;
    bool AttachFreeze(std::uint32_t now, std::uint32_t duration) noexcept
    {
        constexpr std::uint32_t shortening[] = {0,25,50,75,90,95};
        if (freezeTracked && freezeRefreshes < 5) ++freezeRefreshes;
        else if (freezeTracked && freezeDeadline + 600000u > now) return false;
        else freezeRefreshes = 0;
        if (!freezeTracked) TrackPurgeEffect(PurgeEffect::Freeze);
        freezeTracked = true;
        freezeDeadline = now + duration - shortening[freezeRefreshes] * duration / 100u;
        const bool added = !(magicState & 0x200u);
        magicState |= 0x200u;
        return added;
    }
    bool ExpireFreeze(std::uint32_t now) noexcept
    {
        if (!freezeTracked || !(magicState & 0x200u) || static_cast<std::int32_t>(freezeDeadline - now) > 0) return false;
        magicState &= ~std::uint64_t{0x200}; return true;
    }
    bool poisonTracked = false;
    std::uint32_t poisonDeadline = 0, poisonRefreshes = 0, poisonNextTick = 0;
    std::int32_t poisonDamage = 0;
    bool AttachPoison(std::uint32_t now, std::uint32_t duration, std::int32_t damage) noexcept
    {
        constexpr std::uint32_t shortening[] = {0, 25, 50, 75, 90, 95};
        if (poisonTracked && poisonRefreshes < 5) ++poisonRefreshes;
        else if (poisonTracked && poisonDeadline + 600000u > now) return false;
        else poisonRefreshes = 0;
        const bool added = !(magicState & 0x1000u);
        const bool first = !poisonTracked;
        if (first) TrackPurgeEffect(PurgeEffect::Poison);
        poisonTracked = true;
        poisonDeadline = now + duration - shortening[poisonRefreshes] * duration / 100u;
        poisonDamage = damage;
        if (first) poisonNextTick = now + 2000u;
        magicState |= 0x1000u;
        return added;
    }
    std::uint32_t stunDeadline = 0;
    std::uint32_t stunRefreshes = 0;
    // Returns true only when a newly visible magic-state notice is required.
    bool AttachStun(std::uint32_t now, std::uint32_t duration) noexcept
    {
        constexpr std::uint32_t shortening[] = {0, 25, 50, 75, 90, 95};
        if (stunTracked && stunRefreshes < 5) ++stunRefreshes;
        else if (stunTracked && stunDeadline + 600000u > now) return false;
        else stunRefreshes = 0;
        if (!stunTracked) TrackPurgeEffect(PurgeEffect::Stun);
        stunTracked = true;
        stunDeadline = now + duration - shortening[stunRefreshes] * duration / 100u;
        const bool added = !(magicState & 0x100u);
        magicState |= 0x100u;
        return added;
    }
    bool ExpireStun(std::uint32_t now) noexcept
    {
        if (!stunTracked || !(magicState & 0x100u) ||
            static_cast<std::int32_t>(stunDeadline - now) > 0) return false;
        magicState &= ~std::uint64_t{0x100};
        return true;
    }
    CookingState cooking;
    std::uint32_t sharedActivityDeadline = 0; //Original+5BC: FishTrap first, cooking second.
    std::uint32_t GeneralState() const noexcept
    {
        return generalState | (knockedOut ? character_state::knockedOut : 0u) |
            (revivalPending ? character_state::revivalPending : 0u);
    }
    bool CanAttack() const noexcept
    {
        return !deleting && static_cast<std::int32_t>(properties.currentHp) > 0 &&
            !(GeneralState() & character_state::cannotAttack) && !(magicState & 0x80000u);
    }

    PlayerSaveCounter propertySaveCounter;
    // Original object delete flag; lookup release and intrusive registry unlink are separate.
    bool deleting = false;
    bool knockedOut = false;
    bool revivalPending = false;
    // Each learned clone owns an independent deadline; wire skill indices are bytes.
    std::array<std::uint32_t, 256> skillDeadlines{};
    std::uint8_t ownedChantType = 0; // Original player+0x248; party propagation owner.
    protocol::StateMarkers stateMarkers;
    PlayerEventList playerEvents;
    std::uint32_t transientState = 0; // Original DWORD+0x238, independent of general/magic state.
    std::uint32_t linkedRevivalHp = 0;
    std::uint32_t linkedRevivalMp = 0;
    // Signed original CPlayer +0x108; learned passives are separate from armor defense.
    int blocking = 0;
    EquippedWeapon weapon;
    ArmorEquipment armor;
    OrnamentEquipment ornament;
    std::vector<std::uint8_t> armorModifierCorrections;
    std::vector<protocol::PersistedSkill> skills;
    std::vector<protocol::InventoryItem> inventory;
    // Original player+450: action success increments even when a quest stack merges.
    std::int64_t questItemCount = 0;
    std::int64_t InventorySlotsUsed() const noexcept {
        return static_cast<std::int64_t>(inventory.size()) - questItemCount;
    }
    //Transient456C40 option prepass, WIRE order before signed-IID map insertion.
    //Cleared once after learned-skill notices and before quest/ordinary gear.
    std::vector<std::uint32_t> loadedEnforcedOptionInfos;
    std::uint32_t currencyItemId = 0;
    std::vector<protocol::MentoringRelation> mentoring;
    std::uint32_t pendingMentorMoney = 0;
    std::uint32_t pendingMentorReward = 0;
    bool mentorRewardLimit = false;
    protocol::StoredInventory storage;
    std::vector<protocol::QuestFlag> questFlags;
    std::map<std::int32_t, QuestProgress> questProgress;
};

bool DecodeCharacterProfile(const std::uint8_t* data, std::size_t size, std::uint32_t eventFlags,
                            const CItemDefinitions& itemDefinitions, int country, CharacterProfile& result);

} // namespace mainsvrt
