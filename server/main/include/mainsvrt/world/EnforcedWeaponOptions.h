#pragma once

#include "mainsvrt/world/ItemModifiers.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {

namespace enforced_weapon_options {
constexpr std::uint32_t optionMask = 0x7ff00u;
constexpr std::uint32_t firstTier = 0x80000u;
constexpr std::uint32_t secondTier = 0x100000u;
constexpr std::uint32_t secondTierGeneral = 0x80000000u;
}

enum class EnforcedWeaponOptionOperation { ManualWear, LoadedWear, LoadedPrepass, Remove };
enum class EnforcedWeaponOptionAction { GeneralState, Modifier };

struct EnforcedWeaponOptionCommand {
    EnforcedWeaponOptionAction action = EnforcedWeaponOptionAction::GeneralState;
    bool enabled = false;
    //456C40 uses direct silent General OR; manual428140/428770 emit sight46.
    bool broadcastState = true;
    std::uint32_t generalMask = 0;
    ItemModifier modifier{};
};

struct EnforcedWeaponOptionPlan {
    // Tier marker + option marker + seven ordered property callbacks.
    std::array<EnforcedWeaponOptionCommand, 9> commands{};
    std::size_t count = 0;
};

// 428140/428770/427AA0. Ordinary definition/prefix/X effects have already run.
// LoadedWear means only427AA0 activation: no option commands. LoadedPrepass is
// the earlier456C40 wire-row owner and applies options with silent General OR.
// Apply selects an
// exact mask; removal selects its first bit and uses the LIVE General tier marker.
// Percent commands retain their original selectors rather than symmetric undo.
EnforcedWeaponOptionPlan PlanEnforcedWeaponOptions(std::uint32_t itemInfo,
    std::uint32_t currentGeneralState, EnforcedWeaponOptionOperation operation) noexcept;

} // namespace mainsvrt
