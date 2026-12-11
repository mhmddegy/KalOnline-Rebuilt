#include "mainsvrt/world/ItemTargetOperation.h"
#include "mainsvrt/protocol/CharacterInventory.h"

namespace mainsvrt {
bool RepairItemEndurance(protocol::InventoryItem& target) noexcept
{
    if (target.weapon.present && target.weapon.currentEndurance < target.weapon.maximumEndurance) {
        ++target.weapon.currentEndurance;
        return true;
    }
    if (target.armor.present && target.armor.currentEndurance < target.armor.maximumEndurance) {
        ++target.armor.currentEndurance;
        return true;
    }
    return false;
}

bool IsSpentEquipment(const protocol::InventoryItem& target) noexcept
{
    return (target.weapon.present && !target.weapon.currentEndurance) ||
           (target.armor.present && !target.armor.currentEndurance);
}
} // namespace mainsvrt
