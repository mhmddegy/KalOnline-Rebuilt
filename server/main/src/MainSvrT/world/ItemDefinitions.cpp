#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/protocol/CharacterInventory.h"

namespace mainsvrt {
const CItemDefinitions::Prefix* CItemDefinitions::FindPrefix(const protocol::InventoryItem& item) const
{
    //Nonzero direct-construction IDs remain supported. Only zero needs the
    //additional resolved-pointer identity retained by normal item loading.
    return item.prefix != 0 || item.prefixResolved ? FindPrefix(item.prefix) : nullptr;
}
} // namespace mainsvrt
