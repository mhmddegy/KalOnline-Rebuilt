#include "mainsvrt/world/PlayerModifiers.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <limits>

namespace {
using namespace mainsvrt;
using I=std::int32_t;
using Property=ItemModifierProperty;
using Shape=PlayerModifierNoticeShape;

PlayerModifierState Baseline()
{
    PlayerModifierBase base;
    base.attributes={60,1,1,1,5};
    base.level=2;
    base.currentHp=149;
    base.currentMp=157;
    PlayerModifierState state;
    state.Initialize(base);
    return state;
}

ItemModifier Effect(Property property,I first,I second=0,I selector=1)
{
    return {property,first,second,selector};
}

bool NoticeIs(const PlayerModifierResult& result,Property property,Shape shape,
    std::initializer_list<I> values,bool party=false,bool lookup=false,
    PlayerModifierAudience audience=PlayerModifierAudience::Owner)
{
    return result.handled && result.hasNotice && result.notice.property==property &&
        result.notice.shape==shape && result.notice.audience==audience &&
        result.notice.count==values.size() &&
        std::equal(values.begin(),values.end(),result.notice.values.begin()) &&
        result.partyHpChanged==party && result.partyLookupOnly==lookup;
}

bool NeutralAndInitialization()
{
    const auto state=Baseline();
    if(state.Attribute(PlayerAttribute::Strength)!=60 || state.MaximumHp()!=149 ||
       state.MaximumMp()!=157 || state.Hit()!=16 || state.Dodge()!=1 ||
       state.MinimumPhysicalAttack()!=21 || state.MaximumPhysicalAttack()!=33 ||
       state.MinimumMagicAttack()!=-4 || state.MaximumMagicAttack()!=-3 ||
       state.AttackSpeed()!=(std::numeric_limits<I>::max)()) return false;
    for(std::size_t i=0;i<5;++i) if(state.Resistance(i)) return false;
    // Literal class divisors from D7: health10/14/13, wisdom13/10/12.
    constexpr I hp[]{169,163,164};
    constexpr I mp[]{181,186,182};
    for(I characterClass=0;characterClass<3;++characterClass) {
        auto input=state.base;
        input.characterClass=characterClass;
        input.attributes.health=10;
        input.attributes.wisdom=10;
        PlayerModifierState different;
        if(!different.Initialize(input) || different.MaximumHp()!=hp[characterClass] ||
           different.MaximumMp()!=mp[characterClass]) return false;
    }
    auto invalid=state.base;
    invalid.characterClass=3;
    auto preserved=state;
    if(preserved.Initialize(invalid) || preserved.MaximumHp()!=149 || preserved.Hit()!=16) return false;
    return true;
}

bool StrengthOriginalVectorsAndForwardRemoval()
{
    auto state=Baseline();
    // D7 first Original str10 profile:69 0B00450046130019002600,
    // remove0B0045003C100015002100. Prefix5 vectors captured statically.
    if(!NoticeIs(state.Modify(Effect(Property::Strength,10),true),Property::Strength,
        Shape::AttributeAndWords,{70,19,25,38})) return false;
    if(!NoticeIs(state.Modify(Effect(Property::Strength,5),true),Property::Strength,
        Shape::AttributeAndWords,{75,20,26,41})) return false;
    // Definition is removed FIRST, despite prefix being applied last.
    if(!NoticeIs(state.Modify(Effect(Property::Strength,10),false),Property::Strength,
        Shape::AttributeAndWords,{65,18,23,36})) return false;
    if(!NoticeIs(state.Modify(Effect(Property::Strength,5),false),Property::Strength,
        Shape::AttributeAndWords,{60,16,21,33})) return false;
    return state.base.attributes.strength==60;
}

bool AttributeContributionsAndResourceClamps()
{
    auto health=Baseline();
    if(!NoticeIs(health.Modify(Effect(Property::Health,10),true),Property::Health,
        Shape::AttributeAndWords,{11,149,173,1},true)) return false;
    health.SetCurrentVitals(173,157);
    if(!NoticeIs(health.Modify(Effect(Property::Health,10),false),Property::Health,
        Shape::AttributeAndWords,{1,149,149,0},true)) return false;
    auto wisdom=Baseline();
    if(!NoticeIs(wisdom.Modify(Effect(Property::Wisdom,10),true),Property::Wisdom,
        Shape::AttributeAndWords,{11,157,185,1})) return false;
    wisdom.SetCurrentVitals(149,185);
    if(!NoticeIs(wisdom.Modify(Effect(Property::Wisdom,10),false),Property::Wisdom,
        Shape::AttributeAndWords,{1,157,157,0})) return false;
    auto intelligence=Baseline();
    if(!NoticeIs(intelligence.Modify(Effect(Property::Intelligence,10),true),Property::Intelligence,
        Shape::AttributeAndWords,{11,1,3,1,1,1})) return false;
    if(!NoticeIs(intelligence.Modify(Effect(Property::Intelligence,10),false),Property::Intelligence,
        Shape::AttributeAndWords,{1,-4,-3,0,0,0})) return false;
    auto dexterity=Baseline();
    if(!NoticeIs(dexterity.Modify(Effect(Property::Dexterity,10),true),Property::Dexterity,
        Shape::AttributeAndWords,{15,17,5,21,35})) return false;
    if(!NoticeIs(dexterity.Modify(Effect(Property::Dexterity,10),false),Property::Dexterity,
        Shape::AttributeAndWords,{5,16,1,21,33})) return false;

    auto negative=Baseline();
    negative.Modify(Effect(Property::Health,9),true);
    negative.SetCurrentVitals(169,157);
    negative.Modify(Effect(Property::Health,-9),true);
    if(negative.CurrentHp()!=149 || negative.MaximumHp()!=149) return false;
    negative.Modify(Effect(Property::Health,-9),false);
    if(negative.CurrentHp()!=149 || negative.MaximumHp()!=169) return false;
    // Direct HP/MP application does NOT clamp a lowered max; removal always does.
    auto direct=Baseline();
    if(!NoticeIs(direct.Modify(Effect(Property::MaximumHp,-100),true),Property::MaximumHp,
        Shape::Words,{149,49},true) || direct.CurrentHp()!=149) return false;
    direct.Modify(Effect(Property::MaximumHp,-100),false);
    direct.SetCurrentVitals(500,500);
    if(!NoticeIs(direct.Modify(Effect(Property::MaximumMp,0,0,0),false),Property::MaximumMp,
        Shape::Words,{157,157},false,true)) return false;
    direct.Modify(Effect(Property::MaximumHp,0),false);
    return direct.CurrentHp()==149 && direct.CurrentMp()==157;
}

bool ExternalCompositionAndPercentRounding()
{
    auto state=Baseline();
    PlayerModifierExternalChannels external;
    external.combat.hit=4;
    external.combat.minimumPhysical=10;
    external.combat.maximumPhysical=20;
    external.combat.defense={{3,7}};
    external.flatMaximumHp=11;
    state.SetExternalChannels(external);
    if(!NoticeIs(state.Modify(Effect(Property::Hit,50,0,0),true),Property::Hit,
        Shape::Words,{30})) return false; // (base16+gear4)*1.5, not16*1.5+4.
    if(!NoticeIs(state.Modify(Effect(Property::PhysicalAttack,50,25,0),true),Property::PhysicalAttack,
        Shape::Words,{46,66})) return false;
    if(!NoticeIs(state.Modify(Effect(Property::Defense,50,50,0),true),Property::Defense,
        Shape::Words,{4}) || state.Defense(1)!=10) return false;
    state.Modify(Effect(Property::MaximumHp,50,0,0),true);
    state.Modify(Effect(Property::MaximumHp,5),true);
    if(state.MaximumHp()!=239) return false; //149+74+flat11+flat5.
    // An attribute change preserves the existing weapon and percentage channels.
    if(!NoticeIs(state.Modify(Effect(Property::Strength,10),true),Property::Strength,
        Shape::AttributeAndWords,{70,34,52,72})) return false;
    state.Modify(Effect(Property::Strength,10),false);
    if(state.Hit()!=30 || state.MinimumPhysicalAttack()!=46 || state.MaximumPhysicalAttack()!=66) return false;
    // Changing a projection replaces it, rather than accumulating it again.
    state.SetExternalChannels(external);
    if(state.Hit()!=30 || state.Defense(1)!=10) return false;
    auto percent=Baseline();
    if(!NoticeIs(percent.Modify(Effect(Property::Strength,50,0,0),true),Property::Strength,
        Shape::AttributeAndWords,{90,25,32,49})) return false;
    if(!NoticeIs(percent.Modify(Effect(Property::Strength,50,0,0),false),Property::Strength,
        Shape::AttributeAndWords,{60,16,21,33})) return false;
    return true;
}

bool FullConsumerCasesAndQuirks()
{
    struct Test { Property property; I first; I second; I expected; };
    const Test single[]{
        {Property::Hit,5,0,21},{Property::Dodge,5,0,6},
        {Property::MinimumPhysicalAttack,5,0,26},{Property::MaximumPhysicalAttack,5,0,38},
        {Property::MinimumMagicAttack,5,0,1},{Property::Absorption,5,0,5},
        {Property::FireResistance,5,0,5},{Property::IceResistance,5,0,5},
        {Property::LightningResistance,5,0,5},{Property::CurseResistance,5,0,5},
        {Property::PalsyResistance,5,0,5},{Property::Internal36,5,0,5}
    };
    for(const auto& test:single) {
        auto state=Baseline();
        if(!NoticeIs(state.Modify(Effect(test.property,test.first,test.second),true),test.property,
            Shape::Words,{test.expected})) return false;
    }
    auto magic=Baseline();
    if(!NoticeIs(magic.Modify(Effect(Property::MaximumMagicAttack,5),true),
        Property::MinimumMagicAttack,Shape::Words,{-4}) || magic.MaximumMagicAttack()!=2) return false;
    if(!NoticeIs(magic.Modify(Effect(Property::MaximumMagicAttack,50,0,0),true),
        Property::MaximumMagicAttack,Shape::Words,{3})) return false;
    auto pair=Baseline();
    if(!NoticeIs(pair.Modify(Effect(Property::MagicAttack,10,20),true),Property::MagicAttack,
        Shape::Words,{6,17})) return false;
    if(!NoticeIs(pair.Modify(Effect(Property::PhysicalAttack,10,20),true),Property::PhysicalAttack,
        Shape::Words,{31,53})) return false;
    if(!NoticeIs(pair.Modify(Effect(Property::Defense,3,7),true),Property::Defense,
        Shape::Words,{3}) || pair.Defense(1)!=7) return false;
    if(!NoticeIs(pair.Modify(Effect(Property::AllResistances,5),true),Property::AllResistances,
        Shape::Words,{5,5,5,5,5})) return false;

    auto speed=Baseline();
    if(!NoticeIs(speed.Modify(Effect(Property::AttackSpeed,100),true),Property::AttackSpeed,
        Shape::Words,{100})) return false;
    if(!NoticeIs(speed.Modify(Effect(Property::AttackSpeed,50,0,0),true),Property::AttackSpeed,
        Shape::Words,{50}) || speed.AttackSpeed()!=66) return false;
    speed.Modify(Effect(Property::AttackSpeed,100,0,0),false);
    if(speed.AttackSpeed()!=150) return false;
    if(!NoticeIs(speed.Modify(Effect(Property::MovementSpeed,7,0,0),true),Property::MovementSpeed,
        Shape::Movement,{7},false,false,PlayerModifierAudience::Sight)) return false;
    for(const auto property:{Property::Internal31,Property::Internal33,Property::Internal37}) {
        const auto result=speed.Modify(Effect(property,5,0,0),true);
        if(!result.handled || result.hasNotice || result.partyHpChanged) return false;
    }
    const auto silent=speed.Modify(Effect(Property::Internal31,9),true);
    return silent.handled && !silent.hasNotice && speed.absoluteInternal31==9 &&
        speed.percentInternal31==5 && speed.percentInternal33==5 && speed.percentInternal37==5;
}

bool RebasingAndSilentProducers()
{
    auto state=Baseline();
    state.Modify(Effect(Property::Strength,10),true);
    state.Modify(Effect(Property::Strength,50,0,0),true);
    // Saved60→62 with absolute10 andpercent50: effective105→108.
    state.RebaseAttribute(PlayerAttribute::Strength,62);
    if(state.Attribute(PlayerAttribute::Strength)!=108 || state.Hit()!=30 ||
       state.MinimumPhysicalAttack()!=38 || state.MaximumPhysicalAttack()!=58) return false;
    state.RebaseAttribute(PlayerAttribute::Strength,60);
    if(state.Attribute(PlayerAttribute::Strength)!=105 || state.Hit()!=29 ||
       state.MinimumPhysicalAttack()!=37 || state.MaximumPhysicalAttack()!=57) return false;
    PlayerDerivedChannels passive;
    passive.maximumHp=7;
    passive.combat.hit=3;
    passive.combat.minimumPhysical=5;
    passive.combat.maximumPhysical=5;
    state.AddDerivedChannels(passive);
    state.Modify(Effect(Property::Hit,50,0,0),true);
    // Rebase LV2→3 keeps passive/ornament channels, and does not refill current.
    state.RebaseLevel(3);
    if(state.MaximumHp()!=174 || state.MaximumMp()!=165 || state.Hit()!=48 ||
       state.MinimumPhysicalAttack()!=43 || state.MaximumPhysicalAttack()!=63 ||
       state.CurrentHp()!=149 || state.CurrentMp()!=157) return false;
    state.RebaseLevel(2);
    if(state.MaximumHp()!=156 || state.MinimumPhysicalAttack()!=42 || state.MaximumPhysicalAttack()!=62) return false;
    state.RebaseAttribute(PlayerAttribute::Strength,1);
    state.RebaseAttribute(PlayerAttribute::Strength,60);
    return state.Hit()==48 && state.MinimumPhysicalAttack()==42 && state.MaximumPhysicalAttack()==62;
}

bool UnsupportedModesAndDwordBoundaries()
{
    constexpr I absoluteIds[]{0,1,2,3,4,5,6,9,10,11,12,13,14,15,16,17,18,19,20,21,22,27,28,29,31,36};
    constexpr I percentIds[]{0,1,2,3,4,5,6,9,10,11,12,13,14,15,16,17,27,28,31,32,33,37};
    for(I number=-1;number<=38;++number) {
        for(bool absolute:{false,true}) {
            auto state=Baseline();
            const auto supported=absolute?std::find(std::begin(absoluteIds),std::end(absoluteIds),number)!=std::end(absoluteIds):
                std::find(std::begin(percentIds),std::end(percentIds),number)!=std::end(percentIds);
            const auto result=state.Modify(Effect(static_cast<Property>(number),0,0,absolute?-17:0),true);
            if(result.handled!=supported) return false;
            if(!supported && (result.hasNotice || state.Hit()!=16 || state.MaximumHp()!=149 ||
                state.absoluteInternal31 || state.percentMovementSpeed)) return false;
        }
    }
    const auto maximum=(std::numeric_limits<I>::max)();
    const auto minimum=(std::numeric_limits<I>::min)();
    auto state=Baseline();
    state.derived.combat.hit=maximum;
    if(!NoticeIs(state.Modify(Effect(Property::Hit,1),true),Property::Hit,Shape::Words,{minimum})) return false;
    if(!NoticeIs(state.Modify(Effect(Property::Hit,1),false),Property::Hit,Shape::Words,{maximum})) return false;
    if(!NoticeIs(state.Modify(Effect(Property::Hit,100,0,0),true),Property::Hit,Shape::Words,{maximum-1})) return false;
    // Two*INT_MAX wraps to-2 BEFORE /100, leaving effective2 (not42949674).
    state.base.attributes.strength=2;
    state.percentAttributes.strength=maximum;
    if(state.Attribute(PlayerAttribute::Strength)!=2) return false;
    state.base.attributes.strength=maximum;
    state.absoluteAttributes.strength=1;
    state.percentAttributes.strength=0;
    if(state.Attribute(PlayerAttribute::Strength)!=minimum) return false;
    // Negative division truncates towardzero; no floor/saturation substitute.
    state.derived.combat.minimumMagic=-3;
    state.percentCombat.minimumMagic=50;
    if(state.MinimumMagicAttack()!=-4) return false;
    state.derived.combat.attackSpeed=100;
    state.percentCombat.attackSpeed=minimum;
    if(state.AttackSpeed()!=100) return false; // abs(INT_MIN) wraps; product wraps to10000.
    return true;
}
} // namespace

bool RunPlayerModifierTests()
{
    return NeutralAndInitialization() && StrengthOriginalVectorsAndForwardRemoval() &&
        AttributeContributionsAndResourceClamps() && ExternalCompositionAndPercentRounding() &&
        FullConsumerCasesAndQuirks() && RebasingAndSilentProducers() && UnsupportedModesAndDwordBoundaries();
}
