#include "mainsvrt/world/OwnedItemConsumption.h"
namespace mainsvrt {
OwnedItemConsumption PlanOwnedItemConsumption(const protocol::InventoryItem& item,std::uint32_t amount) noexcept
{
    const auto remainder=static_cast<std::int32_t>(item.quantity-amount);
    if(remainder<=0)return OwnedItemConsumption::Erase;
    if(!item.currency&&(!item.stackable||item.weapon.present||item.armor.present||item.ornament))return OwnedItemConsumption::Quiet;
    return OwnedItemConsumption::Quantity;
}
}
