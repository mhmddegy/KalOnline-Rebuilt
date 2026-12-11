#pragma once
#include <array>
#include <cstdint>

namespace mainsvrt {
struct ItemPrefixChoice {
    std::int32_t threshold = 0;
    std::int32_t prefixId = 0;
};

struct ItemPrefixChangeRules {
    //41D640 returns -1 for an unknown name. Every negative selector is a wildcard.
    std::int32_t selector = -1;
    std::array<ItemPrefixChoice, 2> choices{};
};

} // namespace mainsvrt
