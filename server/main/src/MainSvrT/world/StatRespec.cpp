#include "mainsvrt/world/StatRespec.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/KnightPhysicalPassive.h"
#include "mainsvrt/world/ArcherPhysicalPassive.h"

#include <cstring>

namespace mainsvrt {
namespace {
using I=std::int32_t;
using U=std::uint32_t;
I Signed(U bits) noexcept {I value;std::memcpy(&value,&bits,sizeof value);return value;}
I Add(I a,I b) noexcept {return Signed(static_cast<U>(a)+static_cast<U>(b));}
I Sub(I a,I b) noexcept {return Signed(static_cast<U>(a)-static_cast<U>(b));}
I Mul(I a,I b) noexcept {return Signed(static_cast<U>(a)*static_cast<U>(b));}
PlayerModifierNotice Words(ItemModifierProperty property,I first,I second=0,std::size_t count=1) noexcept
{
    PlayerModifierNotice result;result.property=property;result.shape=PlayerModifierNoticeShape::Words;
    result.values[0]=first;result.values[1]=second;result.count=count;return result;
}
}

bool SelectStatRespecScroll(const std::vector<protocol::InventoryItem>& inventory,StatRespecScroll& selected) noexcept
{
    for(const auto index:{stat_respec::primaryScroll,stat_respec::alternateScroll}) {
        const protocol::InventoryItem* first=nullptr;
        for(const auto& item:inventory) {
            if(item.SupportsGenericItemOperations()&&item.index==index&&Signed(item.quantity)>=1&&
                (!first||Signed(item.id)<Signed(first->id)))first=&item;
        }
        if(first){selected={first->id,index};return true;}
    }
    selected={};return false;
}

bool RetainStatRespecEffect(std::uint32_t type) noexcept {return (type&~stat_respec::retainedEffectBits)==0;}
bool StatRespecBaseAttributes(std::uint8_t characterClass,PlayerAttributeValues& result) noexcept
{
    constexpr I rows[3][5]{{18,16,8,8,10},{8,10,18,16,8},{14,10,8,10,18}};
    if(characterClass>=3)return false;
    const auto& row=rows[characterClass];result={row[0],row[1],row[2],row[3],row[4]};return true;
}

bool ClearStatRespecChannels(CharacterProfile& profile) noexcept
{
    PlayerAttributeValues attributes;
    if(!StatRespecBaseAttributes(profile.characterClass,attributes))return false;
    auto& p=profile.properties;
    p.strength=static_cast<std::uint8_t>(attributes.strength);p.health=static_cast<std::uint8_t>(attributes.health);
    p.intelligence=static_cast<std::uint8_t>(attributes.intelligence);p.wisdom=static_cast<std::uint8_t>(attributes.wisdom);p.dexterity=static_cast<std::uint8_t>(attributes.dexterity);
    p.propertyPoints=0;
    profile.statRespec.auxiliary.fill(0);profile.statRespec.passiveSources=0;profile.skillResetAdjustment={};
    profile.modifiers={};profile.modifiers.base={attributes,p.level,profile.characterClass,Signed(p.currentHp),Signed(p.currentMp)};
    profile.modifiers.SetCurrentVitals(Signed(p.currentHp),Signed(p.currentMp));profile.modifiersActive=true;
    profile.weapon.hit=profile.weapon.minimumAttack=profile.weapon.maximumAttack=0;
    profile.weapon.minimumMagic=profile.weapon.maximumMagic=profile.weapon.attackSpeed=0;
    profile.armor.defense={{0,0}};profile.armor.dodge=profile.armor.absorption=0;profile.blocking=0;
    // Occupancy, appearance, range, equipped Info and owning IDs are not reset.
    profile.RefreshModifierSources();return true;
}

void AddStatRespecBaseChannels(CharacterProfile& profile) noexcept
{
    auto& state=profile.modifiers;const auto& raw=state.base.attributes;
    constexpr I hpDivisors[]{10,14,13},mpDivisors[]{13,10,12};
    const auto characterClass=state.base.characterClass;
    const I level=state.base.level,strength=state.Attribute(PlayerAttribute::Strength),health=state.Attribute(PlayerAttribute::Health),
        intelligence=state.Attribute(PlayerAttribute::Intelligence),wisdom=state.Attribute(PlayerAttribute::Wisdom),dexterity=state.Attribute(PlayerAttribute::Dexterity);
    PlayerDerivedChannels delta;
    //451D20 HP/MP use raw saved H/W after40AE20 effective combat arithmetic.
    delta.maximumHp=Add(Add(Mul(52,level)/3,115),Mul(Mul(2,raw.health),raw.health)/hpDivisors[characterClass]);
    delta.maximumMp=Add(Add(Mul(8,level),140),Add(raw.wisdom,Mul(Mul(2,raw.wisdom),raw.wisdom)/mpDivisors[characterClass]));
    auto& combat=delta.combat;
    combat.hit=Add(dexterity/8,Mul(15,strength)/54);combat.dodge=dexterity/3;
    combat.minimumPhysical=Add(Add(Add(Sub(dexterity,5)/11,Sub(Mul(11,strength),80)/30),Mul(7,level)/10),1);
    combat.maximumPhysical=Add(Add(Mul(18,dexterity)/77,Sub(Mul(8,strength),25)/15),level);
    combat.minimumMagic=Sub(Add(wisdom/7,Sub(Mul(7,intelligence),20)/12),3);
    combat.maximumMagic=Sub(Add(Mul(14,wisdom)/45,Mul(7,intelligence)/12),3);
    combat.resistances={{intelligence/9,intelligence/9,intelligence/9,wisdom/9,health/9}};
    state.AddDerivedChannels(delta);
}

StatRespecPassiveResult ReapplyStatRespecPassive(CharacterProfile& profile,std::uint8_t index) noexcept
{
    StatRespecPassiveResult result;
    const auto slot=protocol::FindPersistedSkillSlot(profile.skills,index);
    if(slot==profile.skills.size())return result;
    const auto rank=profile.skills[slot].level;
    if(index==knight_skill::physicalPassive&&profile.characterClass==0) {
        profile.statRespec.passiveSources|=stat_respec::knightSource;profile.RefreshModifierSources();
        const auto stats=profile.PhysicalAttack();
        result.notices[0]=Words(ItemModifierProperty::Hit,stats.hit);
        result.notices[1]=Words(ItemModifierProperty::MaximumPhysicalAttack,stats.maximumAttack);
        result.notices[2]=Words(ItemModifierProperty::MinimumPhysicalAttack,stats.minimumAttack);result.count=3;
    } else if(index==archer_skill::physicalPassive&&profile.characterClass==2) {
        profile.statRespec.passiveSources|=stat_respec::archerSource;profile.RefreshModifierSources();
        const auto stats=profile.PhysicalAttack();result.notices[0]=Words(ItemModifierProperty::MaximumPhysicalAttack,stats.maximumAttack);
        result.notices[1]=Words(ItemModifierProperty::MinimumPhysicalAttack,stats.minimumAttack);result.count=2;
    } else if(profile.characterClass==2&&index==5) {
        profile.statRespec.passiveSources|=stat_respec::archerHitSource;profile.RefreshModifierSources();
        result.notices[0]=Words(ItemModifierProperty::Hit,profile.PhysicalAttack().hit);result.count=1;
    } else if(index==protocol::passive_skill::reinforceVitality) {
        profile.statRespec.passiveSources|=stat_respec::vitalitySource;profile.RefreshModifierSources();
        result.notices[0]=Words(ItemModifierProperty::MaximumHp,Signed(profile.properties.currentHp),Signed(profile.MaximumHp()),2);
        result.count=1;result.partyHpChanged=true;
    }
    if(profile.characterClass==0&&index==6)profile.blocking=Add(profile.blocking,rank);
    if(profile.characterClass==2&&(index==8||index==20))profile.blocking=Add(profile.blocking,index==8?Add(rank,7):rank);
    return result;
}

void AssignStatRespecPoints(CharacterProfile& profile) noexcept
{
    profile.properties.propertyPoints=Mul(5,profile.properties.level);
}
void FinalizeStatRespec(CharacterProfile& profile) noexcept
{
    profile.statRespec.passiveSources=stat_respec::allPassiveSources;profile.RefreshModifierSources();
    profile.properties.currentMp=static_cast<U>(profile.modifiers.MaximumMp());
    profile.properties.currentHp=static_cast<U>(profile.modifiers.MaximumHp());
    profile.modifiers.SetCurrentVitals(Signed(profile.properties.currentHp),Signed(profile.properties.currentMp));
}
}
