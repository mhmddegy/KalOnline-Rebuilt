#include "mainsvrt/protocol/ItemPrefixChange.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt { namespace protocol {
std::vector<std::uint8_t> EncodeItemPrefixNotice(const InventoryItem& item)
{
    auto frame = EncodeClientItemInsertion(item);
    if (!frame.empty()) frame[2] = main_to_client::itemProtectionChanged;
    return frame;
}
std::array<std::uint8_t,13> EncodeItemPrefixWrite(std::uint32_t itemId,std::uint32_t ownerId,
    std::int32_t prefixId,std::uint8_t priorProtectionMask)
{
    std::array<std::uint8_t,13> frame{{13,0,main_to_db::updateItemPrefix}};
    auto* output=WriteU32(frame.data()+3,itemId);
    output=WriteU32(output,ownerId);
    *output++=static_cast<std::uint8_t>(prefixId);
    *output=priorProtectionMask;
    return frame;
}
} }
