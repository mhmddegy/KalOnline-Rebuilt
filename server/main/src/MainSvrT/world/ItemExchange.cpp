#include "mainsvrt/world/ItemExchange.h"

namespace mainsvrt {

bool SupportsItemExchange(InventoryItemKind kind) noexcept
{
    return kind == InventoryItemKind::General || kind == InventoryItemKind::Currency ||
        kind == InventoryItemKind::Weapon || kind == InventoryItemKind::Armor;
}

bool CanOfferItem(const protocol::InventoryItem& item, InventoryItemKind kind,
                   std::int32_t quantity, std::uint32_t systemFlags) noexcept
{
    if (!SupportsItemExchange(kind) || quantity <= 0 ||
        static_cast<std::int32_t>(item.quantity) < quantity) return false;
    const bool equipment = kind == InventoryItemKind::Weapon || kind == InventoryItemKind::Armor;
    if (equipment && ((item.info & protocol::item_info::equipped) || item.quantity != 1 ||
                      (!item.weapon.present && !item.armor.present))) return false;
    return (systemFlags & 2u) || !(item.info & protocol::item_info::stackMergeMask);
}

} // namespace mainsvrt
