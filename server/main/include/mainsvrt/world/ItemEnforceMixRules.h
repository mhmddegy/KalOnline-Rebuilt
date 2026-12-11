#pragma once

#include <cstdint>

namespace mainsvrt {

// CInitItem +50/+48/+60. These belong to every definition, including reagents.
struct ItemEnforceMixDefinition {
    std::int32_t baseLevel = 0;
    std::int32_t subtype = 0;
    std::int32_t classLimit = -1;
};

} // namespace mainsvrt
