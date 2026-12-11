#pragma once

#include <cstddef>
#include <cstdint>

namespace mainsvrt {

enum class OrnamentSubtype : std::uint8_t { Ring = 9, Necklace = 10, Trinket = 11 };
enum class OrnamentSlot : std::uint8_t { Ring = 7, Necklace = 8, Trinket = 9 };

struct OrnamentDefinition {
    OrnamentSubtype subtype = OrnamentSubtype::Ring;
    int classLimit = -1;
    int minimumLevel = 0;
};

// The Original uses occupancy bits, without an owning-IID test on unwear.
// Keep unrelated equipment bits when sharing this state with the player.
struct OrnamentEquipment {
    std::uint32_t occupancy = 0;
};

enum class OrnamentEquipmentResult {
    Quiet, Equipped, Unequipped, Activated, Corrected,
    RequirementsNotMet, SlotOccupied, UnsupportedSubtype
};

bool TryOrnamentSlot(OrnamentSubtype subtype, OrnamentSlot& result) noexcept;
constexpr std::size_t OrnamentSlotIndex(OrnamentSlot slot) noexcept
{
    return static_cast<std::size_t>(slot);
}
constexpr std::uint32_t OrnamentSlotMask(OrnamentSlot slot) noexcept
{
    return slot == OrnamentSlot::Ring ? (std::uint32_t{1} << 7) :
           slot == OrnamentSlot::Necklace ? (std::uint32_t{1} << 8) :
           slot == OrnamentSlot::Trinket ? (std::uint32_t{1} << 9) : 0;
}

// Neutral equipment gates/state only, recovered from42C760/42C870/42C4B0.
// Equipped/Activated require the caller's apply hook; Unequipped requires its
// remove hook. This does not implement positive specialty/prefix modifiers.
// The caller maps semantic results to notices and Data writes. Unsupported
// subtypes are outside this bounded model, not a recovered wire denial.
OrnamentEquipmentResult EquipOrnament(OrnamentEquipment& equipment, std::uint32_t& itemInfo,
    const OrnamentDefinition& definition, int playerClass, int playerLevel) noexcept;
OrnamentEquipmentResult UnequipOrnament(OrnamentEquipment& equipment, std::uint32_t& itemInfo,
    const OrnamentDefinition& definition) noexcept;

// Call in the inventory's signed-IID traversal order. A corrected loaded row
// clears only Info1 and needs Data5; activation has no manual equip notice.
OrnamentEquipmentResult ActivateLoadedOrnament(OrnamentEquipment& equipment, std::uint32_t& itemInfo,
    const OrnamentDefinition& definition, int playerClass, int playerLevel) noexcept;

} // namespace mainsvrt
