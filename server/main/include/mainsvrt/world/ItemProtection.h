#pragma once

#include <cstdint>

namespace mainsvrt {
namespace protocol { struct InventoryItem; }
namespace item_protection {
constexpr int minimumGrade = 40;
constexpr int defenseMaximumApplications = 30;
constexpr int unlimitedCountry = 2;
}

struct ItemProtectionRules {
    std::int32_t grade = 0;
    std::int32_t maximumApplications = 0;
};

// Advance the original signed DWORD counter. The caller writes Data21 before setting Info64.
bool BeginItemProtection(protocol::InventoryItem& target, const ItemProtectionRules& rules,
                         int prefixLevel, int country) noexcept;
} // namespace mainsvrt
