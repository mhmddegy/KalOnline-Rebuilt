#include "mainsvrt/world/ItemExchange.h"
#include "mainsvrt/protocol/PrivateShop.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <algorithm>
#include <array>

bool RunItemExchangeTests()
{
    using namespace mainsvrt;
    protocol::InventoryItem weapon{0x12345678u,60090,0,0,1,197,false};
    weapon.weapon={true,100,99,1,2,3,4,1,6,7,8};
    for(const auto kind:{InventoryItemKind::Weapon,InventoryItemKind::Armor}) {
        auto item=weapon;
        if(kind==InventoryItemKind::Armor){item.weapon={};item.armor={true,4,3,1,2,3,4,1,6,0};}
        if(!CanOfferItem(item,kind,1,0)||CanOfferItem(item,kind,0,0)||CanOfferItem(item,kind,2,0))return false;
        item.info=1;
        if(CanOfferItem(item,kind,1,0)||CanOfferItem(item,kind,1,2))return false;
        item.info=0x88;
        if(CanOfferItem(item,kind,1,0)||!CanOfferItem(item,kind,1,2))return false;
        item.info=4;
        if(!CanOfferItem(item,kind,1,0))return false;
        //Unsupported malformed nonstackable counts never become a General split/merge object.
        item.quantity=2;if(CanOfferItem(item,kind,1,2))return false;
    }
    auto general=weapon;general.weapon={};general.info=1;
    if(!CanOfferItem(general,InventoryItemKind::General,1,0)||
       !CanOfferItem(general,InventoryItemKind::Currency,1,0)||SupportsItemExchange(InventoryItemKind::Missing))return false;

    std::array<std::uint8_t,26> row{};
    constexpr std::array<std::uint8_t,26> expected{{
        0x78,0x56,0x34,0x12,0xba,0xea,0,0,0,0,0,1,0,0,0,100,99,197,1,2,3,4,1,6,7,8}};
    if(protocol::EncodeClientInventoryRow(weapon,row.data(),row.size())!=26||row!=expected||
       protocol::EncodeClientInventoryRow(weapon,row.data(),25))return false;
    const auto insertion=protocol::EncodeClientItemInsertion(weapon);
    if(insertion.size()!=29||insertion[0]!=29||insertion[1]||insertion[2]!=7||
       !std::equal(expected.begin(),expected.end(),insertion.begin()+3))return false;
    const auto listing=protocol::MakeShopListing(weapon,1,0x12345678);
    if(!std::equal(expected.begin(),expected.end(),listing.begin())||protocol::ReadU32(listing.data()+26)!=0x12345678)return false;
    auto armor=weapon;armor.weapon={};armor.armor={true,4,3,1,2,3,4,1,6,0};
    auto armorExpected=expected;armorExpected[15]=4;armorExpected[16]=3;armorExpected[24]=armorExpected[25]=0;
    if(protocol::EncodeClientInventoryRow(armor,row.data(),26)!=26||row!=armorExpected)return false;
    auto simple=weapon;simple.weapon={};
    const auto simplePacket=protocol::EncodeClientItemInsertion(simple);
    if(simplePacket.size()!=18||!std::equal(expected.begin(),expected.begin()+15,simplePacket.begin()+3))return false;
    std::vector<protocol::InventoryItem> signedItems{weapon,weapon};signedItems[0].id=0x80000001u;signedItems[1].id=1;
    const auto& immutable=signedItems;
    return protocol::FindInventoryPosition(signedItems,1)==signedItems.begin()+1&&
        protocol::FindInventoryPosition(immutable,0x80000001u)==immutable.begin();
}
