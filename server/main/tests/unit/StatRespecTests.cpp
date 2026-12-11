#include "mainsvrt/world/StatRespec.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/OwnedItemConsumption.h"
#include "mainsvrt/protocol/StatRespec.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include <cstdio>

namespace {
using namespace mainsvrt;
bool Check(bool value,const char* message){if(!value)std::fprintf(stderr,"Stat respec: %s\n",message);return value;}
protocol::InventoryItem Scroll(std::uint32_t id,std::uint16_t index,std::uint32_t quantity,bool plural=true)
{
    protocol::InventoryItem item{};item.id=id;item.index=index;item.quantity=quantity;item.stackable=plural;return item;
}
CharacterProfile Profile(std::uint8_t characterClass=0)
{
    CharacterProfile profile;profile.name="RespecFixture";profile.characterClass=characterClass;
    profile.properties.level=2;profile.properties.strength=60;profile.properties.health=1;profile.properties.intelligence=1;
    profile.properties.wisdom=1;profile.properties.dexterity=5;profile.properties.currentHp=149;profile.properties.currentMp=157;
    profile.properties.propertyPoints=99;profile.properties.skillPoints=17;profile.properties.combatRole=255;
    profile.properties.experience=123;profile.properties.rage=9;profile.guildId=8371;
    return profile;
}
}

bool RunStatRespecTests()
{
    using namespace mainsvrt;
    StatRespecScroll selected;
    std::vector<protocol::InventoryItem> inventory;
    if(!Check(!SelectStatRespecScroll(inventory,selected)&&!selected.itemId,"missing scroll has no selected operation"))return false;
    inventory={Scroll(1,501,1),Scroll(3,361,1),Scroll(0xffffffffu,361,2),Scroll(0x80000000u,361,0)};
    if(!Check(SelectStatRespecScroll(inventory,selected)&&selected.itemId==0xffffffffu&&selected.index==361,"361 priority and first signed-IID eligible quantity"))return false;
    inventory[2].quantity=0;inventory[1].quantity=0;
    if(!Check(SelectStatRespecScroll(inventory,selected)&&selected.itemId==1&&selected.index==501,"501 fallback only when no eligible361"))return false;
    inventory={Scroll(2,361,2,false)};
    if(!Check(SelectStatRespecScroll(inventory,selected)&&PlanOwnedItemConsumption(inventory[0],1)==OwnedItemConsumption::Quiet,"nonplural count2 succeeds without quantity callback mutation"))return false;
    inventory[0].quantity=0xffffffffu;
    if(!Check(!SelectStatRespecScroll(inventory,selected),"negative signed stored quantity is not eligible"))return false;
    if(!Check(RetainStatRespecEffect(0)&&RetainStatRespecEffect(0x20)&&RetainStatRespecEffect(0xe0)&&!RetainStatRespecEffect(0x100)&&!RetainStatRespecEffect(0x21),"effect type mask preserves only subsetE0 including zero"))return false;

    auto neutral=Profile();neutral.weapon.itemId=77;neutral.weapon.index=60600;neutral.weapon.range=5;neutral.weapon.hit=999;
    neutral.armor.itemIds[3]=88;neutral.armor.defense={{99,99}};neutral.statRespec.auxiliary.fill(123);
    if(!Check(ClearStatRespecChannels(neutral),"supported class reset"))return false;
    AddStatRespecBaseChannels(neutral);AssignStatRespecPoints(neutral);FinalizeStatRespec(neutral);
    const auto& p=neutral.properties;
    if(!Check(p.strength==18&&p.health==16&&p.intelligence==8&&p.wisdom==8&&p.dexterity==10&&p.currentHp==200&&p.currentMp==173&&p.propertyPoints==10,"literal class0 base/divisors/refill/5LV points"))return false;
    if(!Check(p.skillPoints==17&&p.combatRole==255&&p.experience==123&&p.rage==9&&neutral.guildId==8371&&neutral.weapon.itemId==77&&neutral.weapon.index==60600&&neutral.weapon.range==5&&neutral.armor.itemIds[3]==88&&!neutral.weapon.hit&&!neutral.armor.defense[0]&&!neutral.statRespec.auxiliary[6],"durable roles/skills/equipment ownership preserved; raw caches cleared"))return false;
    if(!Check(protocol::EncodeStatRespecPoints(10)==std::array<std::uint8_t,6>{{6,0,69,23,10,0}}&&protocol::EncodeStatRespecCompleted()==std::array<std::uint8_t,4>{{4,0,67,59}},"independent69/23 and67/59 byte literals"))return false;
    const auto snapshot=protocol::EncodeStatRespecSnapshot(neutral);
    if(!Check(snapshot[0]==57&&snapshot[2]==66&&snapshot[5]==255&&snapshot[8]==18&&snapshot[9]==16&&protocol::ReadU16(snapshot.data()+13)==200&&protocol::ReadU16(snapshot.data()+15)==200&&protocol::ReadU16(snapshot.data()+17)==173&&protocol::ReadU16(snapshot.data()+19)==173&&protocol::ReadU16(snapshot.data()+44)==10,"complete57B snapshot retains raw role and full refilled resources"))return false;

    auto worn=Profile();worn.skills={{2,2}};
    auto rich=Scroll(960101,60600,1,false);rich.prefix=7;rich.prefixResolved=true;rich.info=137;rich.version=222;
    rich.weapon={true,13,12,1,2,3,4,1,6,7,8};worn.inventory.push_back(rich);
    std::array<std::uint8_t,protocol::maxInventoryPacketSize> beforeInventory{},afterInventory{};
    const auto beforeSize=protocol::EncodeCharacterInventory(worn.inventory,beforeInventory.data(),beforeInventory.size());
    if(!ClearStatRespecChannels(worn))return false;
    AddStatRespecBaseChannels(worn);
    const ItemModifier strength{ItemModifierProperty::Strength,5,0,1};
    const auto modifier=worn.modifiers.Modify(strength,true);
    if(!Check(modifier.hasNotice&&worn.EffectiveAttribute(PlayerAttribute::Strength)==23&&worn.PhysicalAttack().hit==7&&worn.PhysicalAttack().minimumAttack==7&&worn.PhysicalAttack().maximumAttack==14,"worn prefix applies once after base and before learned passive"))return false;
    const auto passive=ReapplyStatRespecPassive(worn,2);
    if(!Check(passive.count==3&&passive.notices[0].property==ItemModifierProperty::Hit&&passive.notices[0].values[0]==8&&passive.notices[1].values[0]==16&&passive.notices[2].values[0]==9&&worn.properties.strength==18&&worn.skills[0].level==2,"known knight rank preserved and9/12/11 ordered notices include worn prefix"))return false;
    AssignStatRespecPoints(worn);FinalizeStatRespec(worn);
    const auto afterSize=protocol::EncodeCharacterInventory(worn.inventory,afterInventory.data(),afterInventory.size());
    if(!Check(beforeSize&&beforeSize==afterSize&&beforeInventory==afterInventory,"reset preserves exact rich worn inventory/version/prefix/extensions"))return false;
    if(!ClearStatRespecChannels(worn))return false;AddStatRespecBaseChannels(worn);worn.modifiers.Modify(strength,true);
    ReapplyStatRespecPassive(worn,2);AssignStatRespecPoints(worn);FinalizeStatRespec(worn);
    if(!Check(worn.PhysicalAttack().hit==8&&worn.PhysicalAttack().minimumAttack==9&&worn.PhysicalAttack().maximumAttack==16,"second reset does not retain or double-count first channels"))return false;

    auto retained=Profile();if(!ClearStatRespecChannels(retained))return false;
    retained.modifiers.Modify(strength,true);AddStatRespecBaseChannels(retained);
    if(!Check(retained.PhysicalAttack().hit==8&&retained.PhysicalAttack().minimumAttack==9&&retained.PhysicalAttack().maximumAttack==17,"retained STR callback precedes base initializer, preserving original additive phase"))return false;
    auto vitality=Profile();vitality.skills={{30,1}};if(!ClearStatRespecChannels(vitality))return false;AddStatRespecBaseChannels(vitality);
    const auto hp=ReapplyStatRespecPassive(vitality,30);
    if(!Check(hp.count==1&&hp.partyHpChanged&&hp.notices[0].values[0]==149&&hp.notices[0].values[1]==212,"Vitality replays rawH16 rank1 at slot30 before final refill"))return false;
    AssignStatRespecPoints(vitality);FinalizeStatRespec(vitality);
    if(!Check(vitality.properties.currentHp==212&&vitality.skills[0].level==1,"passive maxHP then final refill without skill mutation"))return false;
    for(const auto characterClass:{1,2}) {
        auto profile=Profile(static_cast<std::uint8_t>(characterClass));if(!ClearStatRespecChannels(profile))return false;
        AddStatRespecBaseChannels(profile);AssignStatRespecPoints(profile);FinalizeStatRespec(profile);
        if(!Check(profile.properties.currentHp==(characterClass==1?163u:164u)&&profile.properties.currentMp==(characterClass==1?223u:182u),"class1/2 literal resource divisors"))return false;
    }
    auto unsupported=Profile(3);
    return Check(!ClearStatRespecChannels(unsupported)&&unsupported.properties.strength==60&&!unsupported.modifiersActive,"unsupported original unchecked class domain does not partially mutate");
}
