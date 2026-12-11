#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <array>
#include <algorithm>
#include <cstdio>
#include <vector>

bool RunItemPrefixIdentityTests()
{
    using namespace mainsvrt;
    CItemDefinitions definitions;
    if (!definitions.RegisterOrnament(61030,2,{})) return false;
    CItemDefinitions::Prefix zero,seven;
    zero.level=1; seven.level=2;
    zero.attributes.emplace("str",std::vector<std::int32_t>{5});
    seven.attributes.emplace("str",std::vector<std::int32_t>{10});
    zero.modifiers.emplace(ItemModifierSymbol::Strength,ItemModifier{ItemModifierProperty::Strength,5,0,1});
    seven.modifiers.emplace(ItemModifierSymbol::Strength,ItemModifier{ItemModifierProperty::Strength,10,0,1});
    if (!definitions.RegisterPrefix(0,zero) || !definitions.RegisterPrefix(7,seven)) return false;
    // General loaded+50(426810) resolves a prefix BYTE, including registered0.
    // This differs from new General+4C(4268E0), whose null-prefix factory cases
    // remain independently covered by GeneratedItemTests.
    if(!definitions.Register(60020,InventoryItemKind::General,2,true))return false;
    for(const auto input:{std::uint8_t{0},std::uint8_t{7},std::uint8_t{99}}){
        std::array<std::uint8_t,27> packet{};packet[0]=1;
        protocol::WriteU16(packet.data()+1,60020);protocol::WriteU32(packet.data()+3,900339);
        packet[7]=input;protocol::WriteU32(packet.data()+8,136);protocol::WriteU32(packet.data()+12,7);
        const std::array<std::uint8_t,11> extras{{41,37,222,5,6,7,8,9,10,11,12}};
        std::copy(extras.begin(),extras.end(),packet.begin()+16);
        const auto* cursor=packet.data();std::vector<protocol::InventoryItem> items;
        if(!protocol::DecodeCharacterInventory(cursor,packet.data()+packet.size(),definitions,1,items)||
           cursor!=packet.data()+packet.size()||items.size()!=1){
            std::fprintf(stderr,"General prefix load failed prefix%u\n",input);return false;
        }
        const auto& item=items.front();const auto* registered=definitions.FindPrefix(static_cast<std::int32_t>(input));
        const auto projected=input==99?std::uint8_t{0}:input;
        if(item.id!=900339||item.index!=60020||item.info!=136||item.quantity!=7||item.version!=222||
           !item.stackable||item.currency||item.weapon.present||item.armor.present||item.ornament||
           item.prefix!=projected||item.prefixResolved!=(registered!=nullptr)||definitions.FindPrefix(item)!=registered){
            std::fprintf(stderr,"General prefix%u actualID%d resolved%d version%u expectedID%u resolved%d\n",
                         input,item.prefix,item.prefixResolved,item.version,projected,registered!=nullptr);return false;
        }
        const std::array<std::uint8_t,15> expected{{0xf3,0xbc,0x0d,0,0x74,0xea,projected,0x88,0,0,0,7,0,0,0}};
        std::array<std::uint8_t,15> client{};
        if(protocol::EncodeClientInventoryRow(item,client.data(),client.size())!=client.size()||client!=expected){
            std::fprintf(stderr,"General prefix%u full15-byte client row differs\n",input);return false;
        }
        std::array<std::uint8_t,19> inventory{};std::array<std::uint8_t,19> expectedInventory{{19,0,4,1}};
        std::copy(expected.begin(),expected.end(),expectedInventory.begin()+4);
        if(protocol::EncodeCharacterInventory(items,inventory.data(),inventory.size())!=inventory.size()||inventory!=expectedInventory){
            std::fprintf(stderr,"General prefix%u full19-byte inventory projection differs\n",input);return false;
        }
    }
    for (const auto input : {std::uint8_t{0},std::uint8_t{99},std::uint8_t{7}}) {
        std::array<std::uint8_t,27> packet{};
        packet[0]=1;
        protocol::WriteU16(packet.data()+1,61030);
        protocol::WriteU32(packet.data()+3,900010);
        packet[7]=input;
        protocol::WriteU32(packet.data()+8,136);
        protocol::WriteU32(packet.data()+12,1);
        packet[18]=145;
        const auto* cursor=packet.data();
        std::vector<protocol::InventoryItem> items;
        if (!protocol::DecodeCharacterInventory(cursor,packet.data()+packet.size(),definitions,1,items) ||
            cursor!=packet.data()+packet.size() || items.size()!=1) return false;
        const auto& item=items[0];
        const auto* expected=definitions.FindPrefix(static_cast<std::int32_t>(input));
        if (item.prefixResolved!=(expected!=nullptr) || definitions.FindPrefix(item)!=expected ||
            item.prefix!=(input==99 ? 0 : input)) return false;
        std::array<std::uint8_t,15> client{};
        if (protocol::EncodeClientInventoryRow(item,client.data(),client.size())!=15 ||
            client[6]!=(input==99 ? 0 : input)) return false;
    }
    protocol::InventoryItem nullItem{};
    if (definitions.FindPrefix(nullItem)) return false;
    nullItem.prefixResolved=true;
    if (definitions.FindPrefix(nullItem)!=definitions.FindPrefix(0)) return false;
    nullItem.prefix=7;nullItem.prefixResolved=false;
    return definitions.FindPrefix(nullItem)==definitions.FindPrefix(7);
}
