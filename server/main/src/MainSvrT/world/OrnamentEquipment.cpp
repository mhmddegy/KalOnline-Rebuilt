#include "mainsvrt/world/OrnamentEquipment.h"

namespace mainsvrt {
namespace {
constexpr std::uint32_t equippedInfo = 1;

bool RequirementsMet(const OrnamentDefinition& definition, int playerClass, int playerLevel) noexcept
{
    return (definition.classLimit < 0 || definition.classLimit == playerClass) &&
           definition.minimumLevel <= playerLevel;
}

std::uint32_t SlotMask(const OrnamentDefinition& definition) noexcept
{
    OrnamentSlot slot;
    return TryOrnamentSlot(definition.subtype,slot) ? OrnamentSlotMask(slot) : 0;
}
} // namespace

bool TryOrnamentSlot(OrnamentSubtype subtype, OrnamentSlot& result) noexcept
{
    switch (subtype) {
    case OrnamentSubtype::Ring: result = OrnamentSlot::Ring; return true;
    case OrnamentSubtype::Necklace: result = OrnamentSlot::Necklace; return true;
    case OrnamentSubtype::Trinket: result = OrnamentSlot::Trinket; return true;
    default: return false;
    }
}

OrnamentEquipmentResult EquipOrnament(OrnamentEquipment& equipment, std::uint32_t& itemInfo,
    const OrnamentDefinition& definition, int playerClass, int playerLevel) noexcept
{
    const auto mask = SlotMask(definition);
    if (!mask) return OrnamentEquipmentResult::UnsupportedSubtype;
    //42C760 checks requirements even when the item already carries Info1.
    if (!RequirementsMet(definition,playerClass,playerLevel)) return OrnamentEquipmentResult::RequirementsNotMet;
    if (itemInfo & equippedInfo) return OrnamentEquipmentResult::Quiet;
    if (equipment.occupancy & mask) return OrnamentEquipmentResult::SlotOccupied;
    equipment.occupancy |= mask;
    itemInfo |= equippedInfo;
    return OrnamentEquipmentResult::Equipped;
}

OrnamentEquipmentResult UnequipOrnament(OrnamentEquipment& equipment, std::uint32_t& itemInfo,
    const OrnamentDefinition& definition) noexcept
{
    const auto mask = SlotMask(definition);
    if (!mask) return OrnamentEquipmentResult::UnsupportedSubtype;
    if (!(itemInfo & equippedInfo) || !(equipment.occupancy & mask)) return OrnamentEquipmentResult::Quiet;
    equipment.occupancy &= ~mask;
    itemInfo &= ~equippedInfo;
    return OrnamentEquipmentResult::Unequipped;
}

OrnamentEquipmentResult ActivateLoadedOrnament(OrnamentEquipment& equipment, std::uint32_t& itemInfo,
    const OrnamentDefinition& definition, int playerClass, int playerLevel) noexcept
{
    const auto mask = SlotMask(definition);
    if (!mask) return OrnamentEquipmentResult::UnsupportedSubtype;
    if (!(itemInfo & equippedInfo)) return OrnamentEquipmentResult::Quiet;
    if (!RequirementsMet(definition,playerClass,playerLevel) || (equipment.occupancy & mask)) {
        itemInfo &= ~equippedInfo;
        return OrnamentEquipmentResult::Corrected;
    }
    equipment.occupancy |= mask;
    return OrnamentEquipmentResult::Activated;
}
} // namespace mainsvrt
