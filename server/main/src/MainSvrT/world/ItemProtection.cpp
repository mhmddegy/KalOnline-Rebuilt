#include "mainsvrt/world/ItemProtection.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemProtection.h"

#include <cstring>

namespace mainsvrt {
namespace {
std::int32_t AddDword(std::int32_t left, std::int32_t right) noexcept
{
    const std::uint32_t bits = static_cast<std::uint32_t>(left) + static_cast<std::uint32_t>(right);
    std::int32_t result;
    std::memcpy(&result, &bits, sizeof(result));
    return result;
}
}

bool BeginItemProtection(protocol::InventoryItem& target, const ItemProtectionRules& rules,
                         int prefixLevel, int country) noexcept
{
    auto* count = target.weapon.present ? &target.weapon.protection :
                  target.armor.present ? &target.armor.protection : nullptr;
    if (!count || AddDword(rules.grade, prefixLevel) < item_protection::minimumGrade ||
        (country != item_protection::unlimitedCountry && *count >= rules.maximumApplications) ||
        (target.info & protocol::main_to_client::itemProtection::blockedInfo)) return false;
    *count = AddDword(*count, 1);
    return true;
}
} // namespace mainsvrt
