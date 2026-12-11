#pragma once

#include <cstdint>

namespace mainsvrt {

class CItemDefinitions;
namespace protocol { struct InventoryItem; }

// 426110 passes DWORD operands to the family initializer. In particular, a
// generated prefix is resolved before its index is projected to a wire BYTE.
struct GeneratedItemRequest {
    std::int32_t index = 0;
    std::int32_t prefix = 0;
    std::int32_t quantity = 0;
    std::int32_t version = -1;
};

enum class GeneratedItemStatus {
    Created,
    InvalidParameters,
    MissingDefinition,
    UnsupportedDefinition,
    UnsupportedPrefixEffects,
    UnsupportedEndurance,
    UnsupportedVersion
};

// Creates unowned, IID-zero state. The caller performs ordinary insertion and
// persistence. Failure leaves result unchanged. Wide original endurance/version
// DWORDs that the current live DTO cannot represent are explicitly unsupported.
GeneratedItemStatus CreateGeneratedItem(const CItemDefinitions& definitions, int country,
                                       std::int32_t currentItemVersion, const GeneratedItemRequest& request,
                                       protocol::InventoryItem& result, bool allowCarriedGeneral = false);

} // namespace mainsvrt
