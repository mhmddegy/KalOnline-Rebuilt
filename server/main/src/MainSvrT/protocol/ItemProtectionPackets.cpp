#include "mainsvrt/protocol/ItemProtection.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt { namespace protocol {
std::array<std::uint8_t,17> EncodeItemProtectionClearWrite(std::uint32_t itemId,
    std::uint32_t ownerId,std::uint8_t reason)
{
    std::array<std::uint8_t,17> frame{{17,0,main_to_db::updateItemProtection}};
    auto* output=WriteU32(frame.data()+3,itemId);
    output=WriteU32(output,ownerId);
    output=WriteU32(output,main_to_client::itemProtection::infoFlag);
    *output++=0;
    *output=reason;
    return frame;
}
std::array<std::uint8_t, 27> EncodeItemProtectionWrite(const InventoryItem& item, std::uint32_t ownerId)
{
    std::array<std::uint8_t, 27> frame{{27, 0, main_to_db::updateItemProtection}};
    auto* output = WriteU32(frame.data() + 3, item.id);
    output = WriteU32(output, ownerId);
    output = WriteU32(output, main_to_client::itemProtection::infoFlag);
    *output++ = main_to_db::itemProtection::set;
    output = WriteU16(output, item.index);
    // Both original target classes reuse the same first two packed metadata words.
    const auto metadata = MakeItemDestructionMetadata(item);
    output = WriteU32(output, metadata.words[0]);
    output = WriteU32(output, metadata.words[1]);
    *output = static_cast<std::uint8_t>(item.weapon.present ? item.weapon.protection : item.armor.protection);
    return frame;
}

std::array<std::uint8_t, 29> EncodeItemProtectionNotice(const InventoryItem& item)
{
    std::array<std::uint8_t, 29> frame{{29, 0, main_to_client::itemProtectionChanged}};
    EncodeClientInventoryRow(item, frame.data() + 3, frame.size() - 3);
    return frame;
}
} } // namespace mainsvrt::protocol
