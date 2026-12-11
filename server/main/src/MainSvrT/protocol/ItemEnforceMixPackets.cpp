#include "mainsvrt/protocol/ItemEnforceMix.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt { namespace protocol {
ItemEnforceMixDecode DecodeItemEnforceMixRequest(std::uint8_t row, const std::uint8_t* data,
    std::size_t size, ItemEnforceMixRequest& request)
{
    if (!data || !size) return ItemEnforceMixDecode::Malformed;
    const auto mode=CClientHandshake::DecodeByte(row,data[0]);
    if (mode > static_cast<std::uint8_t>(client_to_main::itemEnforceMix::Mode::AlternateEnforce))
        return ItemEnforceMixDecode::IgnoredMode;
    const std::size_t count=mode == 0 ? 4u : 5u;
    if (size < 1u+4u*count) return ItemEnforceMixDecode::Malformed;
    ItemEnforceMixRequest decoded{};
    decoded.mode=static_cast<client_to_main::itemEnforceMix::Mode>(mode);
    for (std::size_t i=0;i<count;++i) decoded.items[i]=CClientHandshake::DecodeDword(row,data+1+4*i);
    request=decoded;
    return ItemEnforceMixDecode::Complete;
}

std::array<std::uint8_t,5> EncodeItemEnforceMixResult(main_to_client::itemEnforceMix::Result result)
{
    return {{5,0,main_to_client::messageWithValue,main_to_client::itemEnforceMix::resultMessage,
        static_cast<std::uint8_t>(result)}};
}

std::array<std::uint8_t,17> EncodeEnforceInfoClear(std::uint32_t itemId, std::uint32_t ownerId,
    std::uint32_t mask)
{
    std::array<std::uint8_t,17> frame{{17,0,main_to_db::updateItemProtection}};
    auto* output=WriteU32(frame.data()+3,itemId);
    output=WriteU32(output,ownerId);
    output=WriteU32(output,mask);
    *output++=main_to_db::itemEnforceMix::clearInfo;
    *output=main_to_db::itemEnforceMix::clearReason;
    return frame;
}

std::array<std::uint8_t,27> EncodeEnforceInfoSet(const InventoryItem& item, std::uint32_t ownerId)
{
    const bool weapon=item.weapon.present;
    const auto maximum=weapon ? item.weapon.maximumEndurance : item.armor.maximumEndurance;
    const auto attack=weapon ? item.weapon.extraAttack : item.armor.extraAttack;
    const auto magic=weapon ? item.weapon.extraMagic : item.armor.extraMagic;
    const auto hit=weapon ? item.weapon.extraHit : item.armor.extraHit;
    const auto count=weapon ? item.weapon.protection : item.armor.protection;
    const auto first=std::uint32_t{attack} | (std::uint32_t{item.version}<<8) |
        (std::uint32_t{maximum}<<16) | (static_cast<std::uint32_t>(item.prefix)<<24);
    const auto second=(std::uint32_t{hit}<<8) | (std::uint32_t{magic}<<24);
    std::array<std::uint8_t,27> frame{{27,0,main_to_db::updateItemProtection}};
    auto* output=WriteU32(frame.data()+3,item.id);
    output=WriteU32(output,ownerId);
    output=WriteU32(output,item.info);
    *output++=main_to_db::itemEnforceMix::setInfo;
    output=WriteU16(output,item.index);
    output=WriteU32(output,first);
    output=WriteU32(output,second);
    *output=static_cast<std::uint8_t>(count);
    return frame;
}

std::vector<std::uint8_t> EncodeEnforceItemNotice(const InventoryItem& item)
{
    std::vector<std::uint8_t> frame(3+ClientInventoryRowSize(item));
    WriteU16(frame.data(),static_cast<std::uint16_t>(frame.size()));
    frame[2]=main_to_client::itemProtectionChanged;
    EncodeClientInventoryRow(item,frame.data()+3,frame.size()-3);
    return frame;
}

MixMetadataFrame EncodeMixMetadataWrite(const MixMetadataWrite& write, std::uint32_t ownerId)
{
    MixMetadataFrame frame;
    auto* output=WriteU32(frame.bytes.data()+3,write.itemId);
    output=WriteU32(output,ownerId);
    using Field=MixMetadataField;
    if (write.field == Field::PrefixAddress) {
        frame.size=13;
        frame.bytes[2]=main_to_db::updateItemPrefix;
        *output++=static_cast<std::uint8_t>(write.value);
        *output=0;
    } else if (write.field == Field::Special || write.field == Field::Scale) {
        frame.size=13;
        frame.bytes[2]=main_to_db::updateItemUpgrade;
        *output++=static_cast<std::uint8_t>(write.field == Field::Special ?
            main_to_db::itemEnforceMix::UpgradeField::Special : main_to_db::itemEnforceMix::UpgradeField::Scale);
        *output=static_cast<std::uint8_t>(write.value);
    } else {
        frame.size=14;
        frame.bytes[2]=main_to_db::updateItemCharm;
        using Property=main_to_db::itemEnforceMix::CharmField;
        *output++=static_cast<std::uint8_t>(write.field == Field::Attack ? Property::Attack :
            write.field == Field::Defense ? Property::Defense : write.field == Field::Hit ? Property::Hit : Property::Magic);
        *output++=static_cast<std::uint8_t>(write.value);
        *output=0;
    }
    WriteU16(frame.bytes.data(),static_cast<std::uint16_t>(frame.size));
    return frame;
}
} } // namespace mainsvrt::protocol
