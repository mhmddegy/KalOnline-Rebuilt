#include "mainsvrt/world/PlayerModifiers.h"

#include <algorithm>
#include <cstring>
#include <initializer_list>
#include <limits>

namespace mainsvrt {
namespace {
using I = std::int32_t;
using U = std::uint32_t;
using Property = ItemModifierProperty;
using Shape = PlayerModifierNoticeShape;

I Signed(U bits) noexcept
{
    I value;
    std::memcpy(&value,&bits,sizeof(value));
    return value;
}
I Add(I a,I b) noexcept { return Signed(static_cast<U>(a)+static_cast<U>(b)); }
I Sub(I a,I b) noexcept { return Signed(static_cast<U>(a)-static_cast<U>(b)); }
I Mul(I a,I b) noexcept { return Signed(static_cast<U>(a)*static_cast<U>(b)); }
I Div(I value,I divisor) noexcept { return value/divisor; }
I Scale(I value,I percent) noexcept { return Add(value,Div(Mul(percent,value),100)); }
void Change(I& value,I delta,bool apply) noexcept { value=apply?Add(value,delta):Sub(value,delta); }

I& AttributeChannel(PlayerAttributeValues& values,PlayerAttribute attribute) noexcept
{
    switch(attribute) {
    case PlayerAttribute::Strength:return values.strength;
    case PlayerAttribute::Health:return values.health;
    case PlayerAttribute::Intelligence:return values.intelligence;
    case PlayerAttribute::Wisdom:return values.wisdom;
    default:return values.dexterity;
    }
}
I AttributeChannel(const PlayerAttributeValues& values,PlayerAttribute attribute) noexcept
{
    switch(attribute) {
    case PlayerAttribute::Strength:return values.strength;
    case PlayerAttribute::Health:return values.health;
    case PlayerAttribute::Intelligence:return values.intelligence;
    case PlayerAttribute::Wisdom:return values.wisdom;
    default:return values.dexterity;
    }
}

void Contribute(PlayerModifierState& state,PlayerAttribute attribute,I value,bool apply) noexcept
{
    auto& combat=state.derived.combat;
    switch(attribute) {
    case PlayerAttribute::Strength:
        Change(combat.hit,Div(Mul(15,value),54),apply);
        Change(combat.minimumPhysical,Div(Sub(Mul(11,value),80),30),apply);
        Change(combat.maximumPhysical,Div(Sub(Mul(8,value),25),15),apply);
        break;
    case PlayerAttribute::Health: {
        constexpr I divisors[]{10,14,13};
        Change(state.derived.maximumHp,Div(Mul(Mul(2,value),value),divisors[state.base.characterClass]),apply);
        Change(combat.resistances[4],Div(value,9),apply);
        break;
    }
    case PlayerAttribute::Intelligence:
        Change(combat.minimumMagic,Div(Sub(Mul(7,value),20),12),apply);
        Change(combat.maximumMagic,Div(Mul(7,value),12),apply);
        for(std::size_t i=0;i<3;++i) Change(combat.resistances[i],Div(value,9),apply);
        break;
    case PlayerAttribute::Wisdom: {
        constexpr I divisors[]{13,10,12};
        Change(state.derived.maximumMp,Add(value,Div(Mul(Mul(2,value),value),divisors[state.base.characterClass])),apply);
        Change(combat.minimumMagic,Div(value,7),apply);
        Change(combat.maximumMagic,Div(Mul(14,value),45),apply);
        Change(combat.resistances[3],Div(value,9),apply);
        break;
    }
    case PlayerAttribute::Dexterity:
        Change(combat.hit,Div(value,8),apply);
        Change(combat.dodge,Div(value,3),apply);
        Change(combat.minimumPhysical,Div(Sub(value,5),11),apply);
        Change(combat.maximumPhysical,Div(Mul(18,value),77),apply);
        break;
    }
}

PlayerModifierResult Notice(Property property,Shape shape,std::initializer_list<I> values) noexcept
{
    PlayerModifierResult result;
    result.handled=true;
    result.hasNotice=true;
    result.notice.property=property;
    result.notice.shape=shape;
    result.notice.count=values.size();
    std::copy(values.begin(),values.end(),result.notice.values.begin());
    return result;
}

PlayerModifierResult AttributeNotice(const PlayerModifierState& state,PlayerAttribute attribute) noexcept
{
    const auto property=static_cast<Property>(static_cast<I>(attribute));
    const auto value=state.Attribute(attribute);
    switch(attribute) {
    case PlayerAttribute::Strength:
        return Notice(property,Shape::AttributeAndWords,{value,state.Hit(),state.MinimumPhysicalAttack(),state.MaximumPhysicalAttack()});
    case PlayerAttribute::Health: {
        auto result=Notice(property,Shape::AttributeAndWords,{value,state.currentHp,state.MaximumHp(),state.Resistance(4)});
        result.partyHpChanged=true;
        return result;
    }
    case PlayerAttribute::Intelligence:
        return Notice(property,Shape::AttributeAndWords,{value,state.MinimumMagicAttack(),state.MaximumMagicAttack(),state.Resistance(0),state.Resistance(1),state.Resistance(2)});
    case PlayerAttribute::Wisdom:
        return Notice(property,Shape::AttributeAndWords,{value,state.currentMp,state.MaximumMp(),state.Resistance(3)});
    case PlayerAttribute::Dexterity:
        return Notice(property,Shape::AttributeAndWords,{value,state.Hit(),state.Dodge(),state.MinimumPhysicalAttack(),state.MaximumPhysicalAttack()});
    }
    return {};
}
} // namespace

bool PlayerModifierState::Initialize(const PlayerModifierBase& input) noexcept
{
    if(input.characterClass<0 || input.characterClass>=3) return false;
    *this=PlayerModifierState{};
    base=input;
    currentHp=input.currentHp;
    currentMp=input.currentMp;
    derived.maximumHp=Add(Div(Mul(52,input.level),3),115);
    derived.maximumMp=Add(Mul(8,input.level),140);
    derived.combat.minimumPhysical=Add(Div(Mul(7,input.level),10),1);
    derived.combat.maximumPhysical=input.level;
    derived.combat.minimumMagic=-3;
    derived.combat.maximumMagic=-3;
    for(std::uint8_t i=0;i<5;++i) {
        const auto attribute=static_cast<PlayerAttribute>(i);
        Contribute(*this,attribute,Attribute(attribute),true);
    }
    return true;
}

void PlayerModifierState::RebaseAttribute(PlayerAttribute attribute,I newSavedValue) noexcept
{
    Contribute(*this,attribute,Attribute(attribute),false);
    AttributeChannel(base.attributes,attribute)=newSavedValue;
    Contribute(*this,attribute,Attribute(attribute),true);
}

void PlayerModifierState::RebaseLevel(I newLevel) noexcept
{
    const auto oldLevel=base.level;
    derived.maximumHp=Add(Sub(derived.maximumHp,Div(Mul(52,oldLevel),3)),Div(Mul(52,newLevel),3));
    derived.maximumMp=Add(Sub(derived.maximumMp,Mul(8,oldLevel)),Mul(8,newLevel));
    derived.combat.minimumPhysical=Add(Sub(derived.combat.minimumPhysical,Div(Mul(7,oldLevel),10)),Div(Mul(7,newLevel),10));
    derived.combat.maximumPhysical=Add(Sub(derived.combat.maximumPhysical,oldLevel),newLevel);
    base.level=newLevel;
}

I PlayerModifierState::Attribute(PlayerAttribute attribute) const noexcept
{
    return Scale(Add(AttributeChannel(base.attributes,attribute),AttributeChannel(absoluteAttributes,attribute)),AttributeChannel(percentAttributes,attribute));
}
I PlayerModifierState::MaximumHp() const noexcept { return Add(Add(flatMaximumHp,external.flatMaximumHp),Scale(derived.maximumHp,percentMaximumHp)); }
I PlayerModifierState::MaximumMp() const noexcept { return Add(Add(flatMaximumMp,external.flatMaximumMp),Scale(derived.maximumMp,percentMaximumMp)); }
I PlayerModifierState::Hit() const noexcept { return Scale(Add(derived.combat.hit,external.combat.hit),percentCombat.hit); }
I PlayerModifierState::Dodge() const noexcept { return Scale(Add(derived.combat.dodge,external.combat.dodge),percentCombat.dodge); }
I PlayerModifierState::MinimumPhysicalAttack() const noexcept { return Scale(Add(derived.combat.minimumPhysical,external.combat.minimumPhysical),percentCombat.minimumPhysical); }
I PlayerModifierState::MaximumPhysicalAttack() const noexcept { return Scale(Add(derived.combat.maximumPhysical,external.combat.maximumPhysical),percentCombat.maximumPhysical); }
I PlayerModifierState::MinimumMagicAttack() const noexcept { return Scale(Add(derived.combat.minimumMagic,external.combat.minimumMagic),percentCombat.minimumMagic); }
I PlayerModifierState::MaximumMagicAttack() const noexcept { return Scale(Add(derived.combat.maximumMagic,external.combat.maximumMagic),percentCombat.maximumMagic); }
I PlayerModifierState::Defense(std::size_t channel) const noexcept { return channel<2?Scale(Add(derived.combat.defense[channel],external.combat.defense[channel]),percentCombat.defense[channel]):0; }
I PlayerModifierState::Absorption() const noexcept { return Scale(Add(derived.combat.absorption,external.combat.absorption),percentCombat.absorption); }
I PlayerModifierState::Resistance(std::size_t channel) const noexcept { return channel<5?Add(derived.combat.resistances[channel],external.combat.resistances[channel]):0; }
I PlayerModifierState::AttackSpeed() const noexcept
{
    const auto speed=Add(derived.combat.attackSpeed,external.combat.attackSpeed);
    const auto percent=percentCombat.attackSpeed;
    if(!speed) return (std::numeric_limits<I>::max)();
    if(!percent) return speed;
    if(percent>0) return Div(Mul(100,speed),Add(percent,100));
    const auto magnitude=percent<0?Sub(0,percent):percent;
    return Div(Mul(speed,Add(magnitude,100)),100);
}

void PlayerModifierState::SetExternalChannels(const PlayerModifierExternalChannels& input) noexcept { external=input; }
void PlayerModifierState::SetCurrentVitals(I hp,I mp) noexcept { currentHp=hp;currentMp=mp; }

void PlayerModifierState::AddDerivedChannels(const PlayerDerivedChannels& delta) noexcept
{
    derived.maximumHp=Add(derived.maximumHp,delta.maximumHp);
    derived.maximumMp=Add(derived.maximumMp,delta.maximumMp);
    auto& target=derived.combat;
    const auto& value=delta.combat;
    target.hit=Add(target.hit,value.hit);
    target.dodge=Add(target.dodge,value.dodge);
    target.minimumPhysical=Add(target.minimumPhysical,value.minimumPhysical);
    target.maximumPhysical=Add(target.maximumPhysical,value.maximumPhysical);
    target.minimumMagic=Add(target.minimumMagic,value.minimumMagic);
    target.maximumMagic=Add(target.maximumMagic,value.maximumMagic);
    for(std::size_t i=0;i<2;++i) target.defense[i]=Add(target.defense[i],value.defense[i]);
    target.absorption=Add(target.absorption,value.absorption);
    target.attackSpeed=Add(target.attackSpeed,value.attackSpeed);
    for(std::size_t i=0;i<5;++i) target.resistances[i]=Add(target.resistances[i],value.resistances[i]);
}

PlayerModifierResult PlayerModifierState::Modify(const ItemModifier& effect,bool apply) noexcept
{
    const bool absolute=effect.absoluteSelector!=0;
    const auto first=effect.first;
    const auto second=effect.second;
    const auto property=effect.property;
    const auto number=static_cast<I>(property);
    if(number>=0 && number<=4) {
        const auto attribute=static_cast<PlayerAttribute>(number);
        Contribute(*this,attribute,Attribute(attribute),false);
        Change(AttributeChannel(absolute?absoluteAttributes:percentAttributes,attribute),first,apply);
        Contribute(*this,attribute,Attribute(attribute),true);
        if((apply && first<0) || (!apply && first>0)) {
            if(attribute==PlayerAttribute::Health) currentHp=(std::min)(currentHp,MaximumHp());
            if(attribute==PlayerAttribute::Wisdom) currentMp=(std::min)(currentMp,MaximumMp());
        }
        return AttributeNotice(*this,attribute);
    }
    auto& combat=derived.combat;
    auto& percent=percentCombat;
    switch(property) {
    case Property::MaximumHp: {
        Change(absolute?flatMaximumHp:percentMaximumHp,first,apply);
        if(!apply) currentHp=(std::min)(currentHp,MaximumHp());
        auto result=Notice(property,Shape::Words,{currentHp,MaximumHp()});
        result.partyHpChanged=true;
        return result;
    }
    case Property::MaximumMp: {
        Change(absolute?flatMaximumMp:percentMaximumMp,first,apply);
        if(!apply) currentMp=(std::min)(currentMp,MaximumMp());
        auto result=Notice(property,Shape::Words,{currentMp,MaximumMp()});
        result.partyLookupOnly=!absolute;
        return result;
    }
    case Property::Hit:
        Change(absolute?combat.hit:percent.hit,first,apply);
        return Notice(property,Shape::Words,{Hit()});
    case Property::Dodge:
        Change(absolute?combat.dodge:percent.dodge,first,apply);
        return Notice(property,Shape::Words,{Dodge()});
    case Property::MinimumPhysicalAttack:
        Change(absolute?combat.minimumPhysical:percent.minimumPhysical,first,apply);
        return Notice(property,Shape::Words,{MinimumPhysicalAttack()});
    case Property::MaximumPhysicalAttack:
        Change(absolute?combat.maximumPhysical:percent.maximumPhysical,first,apply);
        return Notice(property,Shape::Words,{MaximumPhysicalAttack()});
    case Property::MinimumMagicAttack:
        Change(absolute?combat.minimumMagic:percent.minimumMagic,first,apply);
        return Notice(property,Shape::Words,{MinimumMagicAttack()});
    case Property::MaximumMagicAttack:
        Change(absolute?combat.maximumMagic:percent.maximumMagic,first,apply);
        //459840 absolute14 changes max magic but publishes13/min magic.
        return Notice(absolute?Property::MinimumMagicAttack:property,Shape::Words,
            {absolute?MinimumMagicAttack():MaximumMagicAttack()});
    case Property::Defense:
        Change(absolute?combat.defense[0]:percent.defense[0],first,apply);
        Change(absolute?combat.defense[1]:percent.defense[1],second,apply);
        return Notice(property,Shape::Words,{Defense(0)});
    case Property::Absorption:
        Change(absolute?combat.absorption:percent.absorption,first,apply);
        return Notice(property,Shape::Words,{Absorption()});
    case Property::AttackSpeed:
        Change(absolute?combat.attackSpeed:percent.attackSpeed,first,apply);
        return Notice(property,Shape::Words,{absolute?AttackSpeed():percent.attackSpeed});
    case Property::PhysicalAttack:
        Change(absolute?combat.minimumPhysical:percent.minimumPhysical,first,apply);
        Change(absolute?combat.maximumPhysical:percent.maximumPhysical,second,apply);
        return Notice(property,Shape::Words,{MinimumPhysicalAttack(),MaximumPhysicalAttack()});
    case Property::MagicAttack:
        Change(absolute?combat.minimumMagic:percent.minimumMagic,first,apply);
        Change(absolute?combat.maximumMagic:percent.maximumMagic,second,apply);
        return Notice(property,Shape::Words,{MinimumMagicAttack(),MaximumMagicAttack()});
    case Property::FireResistance:case Property::IceResistance:case Property::LightningResistance:
    case Property::CurseResistance:case Property::PalsyResistance: {
        if(!absolute) return {};
        const auto channel=static_cast<std::size_t>(number-static_cast<I>(Property::FireResistance));
        Change(combat.resistances[channel],first,apply);
        return Notice(property,Shape::Words,{Resistance(channel)});
    }
    case Property::AllResistances:
        if(!absolute) return {};
        for(auto& value:combat.resistances) Change(value,first,apply);
        return Notice(property,Shape::Words,{Resistance(0),Resistance(1),Resistance(2),Resistance(3),Resistance(4)});
    case Property::Internal31:
        Change(absolute?absoluteInternal31:percentInternal31,first,apply);
        break;
    case Property::MovementSpeed: {
        if(absolute) return {};
        Change(percentMovementSpeed,first,apply);
        auto result=Notice(property,Shape::Movement,{percentMovementSpeed});
        result.notice.audience=PlayerModifierAudience::Sight;
        return result;
    }
    case Property::Internal33:
        if(absolute) return {};
        Change(percentInternal33,first,apply);
        break;
    case Property::Internal36:
        if(!absolute) return {};
        Change(absoluteInternal36,first,apply);
        return Notice(property,Shape::Words,{absoluteInternal36});
    case Property::Internal37:
        if(absolute) return {};
        Change(percentInternal37,first,apply);
        break;
    default:return {};
    }
    PlayerModifierResult result;
    result.handled=true;
    return result;
}

} // namespace mainsvrt
