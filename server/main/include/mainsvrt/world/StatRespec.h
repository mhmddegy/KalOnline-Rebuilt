#pragma once

#include "mainsvrt/world/PlayerModifiers.h"
#include "mainsvrt/protocol/CharacterInventory.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mainsvrt {
struct CharacterProfile;

namespace stat_respec {
constexpr std::uint16_t primaryScroll=361;
constexpr std::uint16_t alternateScroll=501;
constexpr std::uint32_t retainedEffectBits=0xe0u;
constexpr std::uint8_t knightSource=1,archerSource=2,vitalitySource=4,archerHitSource=8,allPassiveSources=15;
}

// Ordered callback operands, not an inferred mapping from magic/GeneralState
// bits. A future effect producer must register its real type and callback order.
struct StatRespecEffect {
    std::uint32_t type=0;
    std::vector<ItemModifier> modifiers;
};
struct StatRespecRuntime {
    std::vector<StatRespecEffect> effects;
    // Normally all enabled. Respec enables each existing source at its slot's
    // callback so equipment notices do not see passive bonuses prematurely.
    std::uint8_t passiveSources=stat_respec::allPassiveSources;
    std::array<std::int32_t,7> auxiliary{}; // Original+254..26C; no invented names.
};
struct StatRespecScroll {
    std::uint32_t itemId=0;
    std::uint16_t index=0;
};
bool SelectStatRespecScroll(const std::vector<protocol::InventoryItem>& inventory,StatRespecScroll& selected) noexcept;
bool RetainStatRespecEffect(std::uint32_t type) noexcept;
bool StatRespecBaseAttributes(std::uint8_t characterClass,PlayerAttributeValues& result) noexcept;

// Caller first invokes removal callbacks for rejected effect nodes, then erases
// those nodes. These phases preserve inventory, learned skills and durable data.
bool ClearStatRespecChannels(CharacterProfile& profile) noexcept;
void AddStatRespecBaseChannels(CharacterProfile& profile) noexcept;
void AssignStatRespecPoints(CharacterProfile& profile) noexcept;
void FinalizeStatRespec(CharacterProfile& profile) noexcept;

struct StatRespecPassiveResult {
    std::array<PlayerModifierNotice,3> notices{};
    std::size_t count=0;
    bool partyHpChanged=false;
};
//47FC00 visits the existing slot0..83 in ascending order, including rank0.
// Current known callbacks: physical passives, blocking and ReinforceVitality.
StatRespecPassiveResult ReapplyStatRespecPassive(CharacterProfile& profile,std::uint8_t index) noexcept;
}
