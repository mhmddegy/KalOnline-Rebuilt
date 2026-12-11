#include "mainsvrt/protocol/ItemPrefixChange.h"
#include "mainsvrt/protocol/ItemProtection.h"
#include "mainsvrt/protocol/CharacterInventory.h"

bool RunItemPrefixChangePacketTests()
{
    using namespace mainsvrt::protocol;
    const std::array<std::uint8_t,13> positive{{13,0,19,0x78,0x56,0x34,0x12,0xef,0xcd,0xab,0x90,7,64}};
    const std::array<std::uint8_t,17> clear{{17,0,21,0x78,0x56,0x34,0x12,0xef,0xcd,0xab,0x90,64,0,0,0,0,255}};
    if(EncodeItemPrefixWrite(0x12345678,0x90abcdef,7,64)!=positive ||
       EncodeItemProtectionClearWrite(0x12345678,0x90abcdef,main_to_db::itemPrefixChange::protectedFailure)!=clear)return false;
    InventoryItem ornament{0x12345678,60450,7,200,1,145,false};
    ornament.ornament=true;
    const std::vector<std::uint8_t> ornamentNotice{18,0,92,0x78,0x56,0x34,0x12,0x22,0xec,7,200,0,0,0,1,0,0,0};
    if(EncodeItemPrefixNotice(ornament)!=ornamentNotice)return false;
    ornament.ornament=false;
    ornament.weapon.present=true;
    if(EncodeItemPrefixNotice(ornament).size()!=29)return false;
    auto wide=positive;wide[11]=0;wide[12]=0;
    if(EncodeItemPrefixWrite(0x12345678,0x90abcdef,256,0)!=wide)return false;
    wide[11]=255;
    return EncodeItemPrefixWrite(0x12345678,0x90abcdef,-1,0)==wide;
}
