#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mainsvrt { namespace protocol {
struct InventoryItem;

namespace client_to_main { namespace itemEnforceMix {
enum class Mode : std::uint8_t { Enforce = 0, Mix = 1, AlternateEnforce = 2 };
} }
namespace main_to_client { namespace itemEnforceMix {
constexpr std::uint8_t resultMessage = 138;
enum class Result : std::uint8_t { Refused = 0, Failed = 1 };
} }
namespace main_to_db { namespace itemEnforceMix {
constexpr std::uint8_t consumeReason = 9;
constexpr std::uint8_t rewardReason = 2;
constexpr std::uint8_t clearReason = 39;
constexpr std::uint8_t setInfo = 1;
constexpr std::uint8_t clearInfo = 0;
enum class UpgradeField : std::uint8_t { Scale = 1, Special = 2 };
enum class CharmField : std::uint8_t { Hit = 9, Defense = 15, Attack = 27, Magic = 28 };
} }
namespace item_enforce_info {
constexpr std::uint32_t options = 0x7ff00;
constexpr std::uint32_t level1 = 0x80000;
constexpr std::uint32_t level2 = 0x100000;
constexpr std::uint32_t option904 = 0x20000;
constexpr std::uint32_t option905 = 0x40000;
}

struct ItemEnforceMixRequest {
    client_to_main::itemEnforceMix::Mode mode{};
    // Target, reagent, armor, optionA, optional optionB, in their wire order.
    std::array<std::uint32_t, 5> items{};
};
enum class ItemEnforceMixDecode { Complete, IgnoredMode, Malformed };
ItemEnforceMixDecode DecodeItemEnforceMixRequest(std::uint8_t row, const std::uint8_t* data,
    std::size_t size, ItemEnforceMixRequest& request);

enum class MixMetadataField { PrefixAddress, Special, Scale, Attack, Defense, Hit, Magic };
struct MixMetadataWrite {
    MixMetadataField field{};
    std::uint32_t itemId = 0;
    std::uint32_t value = 0;
};
struct MixMetadataFrame {
    std::array<std::uint8_t, 14> bytes{};
    std::size_t size = 0;
};

std::array<std::uint8_t, 5> EncodeItemEnforceMixResult(main_to_client::itemEnforceMix::Result result);
std::array<std::uint8_t, 17> EncodeEnforceInfoClear(std::uint32_t itemId, std::uint32_t ownerId,
    std::uint32_t mask);
// Enforce/Mix use the explicit weapon-offset packing, even when the virtual row writer differs.
std::array<std::uint8_t, 27> EncodeEnforceInfoSet(const InventoryItem& item, std::uint32_t ownerId);
std::vector<std::uint8_t> EncodeEnforceItemNotice(const InventoryItem& item);
MixMetadataFrame EncodeMixMetadataWrite(const MixMetadataWrite& write, std::uint32_t ownerId);
} } // namespace mainsvrt::protocol
