#pragma once

#include "mainsvrt/world/ItemModifiers.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {

// Original defense subtype minus two is the occupancy/appearance slot.
enum class ArmorSlot : std::uint8_t { Shield = 1, Helmet = 2, UpperArmor = 3, LowerArmor = 4, Gauntlet = 5, Boots = 6 };

struct ArmorDefinition {
    ArmorSlot slot = ArmorSlot::Helmet;
    int classLimit = -1;
    int minimumLevel = 0;
    int dodge = 0;
    int defense = 0;
    int absorption = 0;
    bool hasDodge = false;
    bool hasDefense = false;
    bool hasAbsorption = false;
    int maximumEndurance = 0;
    ItemModifierMap attributeModifiers;
    ItemModifierMap resistanceModifiers;
};

struct ArmorEquipment {
    std::array<std::uint32_t, 7> itemIds{};
    std::array<std::uint16_t, 7> indices{};
    std::array<int, 2> defense{};
    int dodge = 0;
    int absorption = 0;
};

constexpr std::size_t ArmorSlotIndex(ArmorSlot slot) { return static_cast<std::size_t>(slot); }

} // namespace mainsvrt
