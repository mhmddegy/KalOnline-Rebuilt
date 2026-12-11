#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>

namespace {
using namespace mainsvrt;
using Property=ItemModifierProperty;
using Attribute=PlayerAttribute;

bool Check(bool value,const char* message)
{
    if(!value)std::fprintf(stderr,"Player modifier profile: %s\n",message);
    return value;
}
CharacterProfile Seed(std::uint8_t characterClass=0)
{
    CharacterProfile player;
    player.characterClass=characterClass;
    auto& p=player.properties;
    p.level=2;p.strength=60;p.health=5;p.intelligence=4;p.wisdom=7;p.dexterity=9;
    p.currentHp=200;p.currentMp=300;p.specialty=1;
    player.weapon.hit=10;
    player.weapon.minimumAttack=20;player.weapon.maximumAttack=30;
    player.weapon.minimumMagic=7;player.weapon.maximumMagic=11;
    player.weapon.attackSpeed=1000;
    player.armor.dodge=4;player.armor.defense={{5,9}};player.armor.absorption=3;
    player.skills={{2,4}};
    return player;
}
std::array<std::uint8_t,8> Saved(const CharacterProfile& player)
{
    const auto& p=player.properties;
    return {{player.characterClass,p.level,p.specialty,p.strength,p.health,p.intelligence,p.wisdom,p.dexterity}};
}
bool Apply(CharacterProfile& player,Property property,int first,int second=0,int mode=1,bool apply=true)
{
    player.RefreshModifierSources();
    return player.modifiers.Modify({property,first,second,mode},apply).handled;
}

bool NeutralAndInitializeOnce()
{
    auto player=Seed();
    const auto saved=Saved(player);
    const auto physical=player.PhysicalAttack();
    const auto magic=player.MagicAttack();
    if(!Check(!player.modifiersActive && physical.hit==29 && physical.dodge==7 &&
        physical.minimumAttack==44 && physical.maximumAttack==67 && magic.minimumMagic==5 &&
        magic.maximumMagic==12 && player.MaximumHp()==154 && player.MaximumMp()==170 &&
        player.PhysicalDefense(0)==5 && player.PhysicalDefense(1)==9 &&
        player.PhysicalAbsorption()==3 && player.AttackSpeed()==1000,"legacy neutral getters"))return false;
    if(!Check(player.EnsureModifierState() && player.modifiersActive &&
        player.modifiers.CurrentHp()==200 && player.modifiers.CurrentMp()==300 &&
        player.PhysicalAttack().hit==physical.hit && player.PhysicalAttack().minimumAttack==physical.minimumAttack &&
        player.PhysicalAttack().maximumAttack==physical.maximumAttack &&
        player.MaximumHp()==154 && player.MaximumMp()==170,"initial channels seed base plus external once"))return false;
    if(!Apply(player,Property::Strength,10))return false;
    const auto effective=player.EffectiveAttribute(Attribute::Strength);
    const auto minimum=player.PhysicalAttack().minimumAttack;
    // Ensure is idempotent. Vitals synchronization belongs to the effect owner,
    // rather than an implicit reinitialization from persisted/base fields.
    player.modifiers.SetCurrentVitals(111,222);
    if(!Check(player.EnsureModifierState() && player.modifiers.CurrentHp()==111 &&
        player.modifiers.CurrentMp()==222 && player.EffectiveAttribute(Attribute::Strength)==effective &&
        player.PhysicalAttack().minimumAttack==minimum && Saved(player)==saved,"ensure preserves live effects and vitals"))return false;
    player.RefreshModifierSources();player.RefreshModifierSources();
    if(!Check(player.PhysicalAttack().minimumAttack==minimum,"external refresh never accumulates twice"))return false;
    auto noWeapon=Seed();noWeapon.weapon.attackSpeed=0;
    return Check(noWeapon.AttackSpeed()==(std::numeric_limits<std::int32_t>::max)() &&
        !noWeapon.modifiersActive,"zero speed getter sentinel without initializing modifiers");
}

bool EffectiveAttributesAndResistances()
{
    auto player=Seed(1);player.properties.strength=250;
    const auto saved=Saved(player);
    if(!player.EnsureModifierState() || !Apply(player,Property::Strength,20) ||
       !Apply(player,Property::Intelligence,23) || !Apply(player,Property::Wisdom,11) ||
       !Apply(player,Property::Health,22) || !Apply(player,Property::Dexterity,9))return false;
    const CharacterProfile& view=player;
    const auto physical=view.PhysicalAttack();
    const auto magic=view.MagicAttack();
    return Check(Saved(player)==saved && view.EffectiveAttribute(Attribute::Strength)==270 &&
        view.EffectiveAttribute(Attribute::Health)==27 && view.EffectiveAttribute(Attribute::Intelligence)==27 &&
        view.EffectiveAttribute(Attribute::Wisdom)==18 && view.EffectiveAttribute(Attribute::Dexterity)==18 &&
        physical.hit==87 && physical.dodge==10 && physical.minimumAttack==119 && physical.maximumAttack==178 &&
        magic.minimumMagic==20 && magic.maximumMagic==28 &&
        view.ElementalResistance(0)==3 && view.ElementalResistance(1)==3 &&
        view.ElementalResistance(2)==3 && view.ElementalResistance(3)==2 &&
        view.ElementalResistance(4)==3 && view.ElementalResistance(5)==0 &&
        view.MaximumHp()==253 && view.MaximumMp()==238,
        "effective signed channels feed combat/resources/resistances; saved BYTEs unchanged");
}

bool SharedGearAndKnightPercent()
{
    auto player=Seed();
    if(!player.EnsureModifierState() || !Apply(player,Property::Hit,50,0,0) ||
       !Apply(player,Property::PhysicalAttack,50,25,0) ||
       !Apply(player,Property::MagicAttack,20,50,0) ||
       !Apply(player,Property::Defense,50,25,0) ||
       !Apply(player,Property::Absorption,50,0,0) ||
       !Apply(player,Property::AttackSpeed,25,0,0))return false;
    auto physical=player.PhysicalAttack();auto magic=player.MagicAttack();
    if(!Check(physical.hit==43 && physical.minimumAttack==66 && physical.maximumAttack==83 &&
        magic.minimumMagic==6 && magic.maximumMagic==18 && player.PhysicalDefense(0)==7 &&
        player.PhysicalDefense(1)==11 && player.PhysicalAbsorption()==4 && player.AttackSpeed()==800,
        "percent includes current gear and knight passive before scaling"))return false;
    player.weapon.hit=30;player.weapon.minimumAttack=40;player.weapon.maximumAttack=50;
    player.weapon.minimumMagic=9;player.weapon.maximumMagic=13;player.weapon.attackSpeed=1200;
    player.armor.dodge=6;player.armor.defense={{7,11}};player.armor.absorption=5;
    player.skills={{2,6}};
    player.RefreshModifierSources();
    physical=player.PhysicalAttack();magic=player.MagicAttack();
    if(!Check(physical.hit==75 && physical.dodge==9 && physical.minimumAttack==97 &&
        physical.maximumAttack==110 && magic.minimumMagic==8 && magic.maximumMagic==21 &&
        player.PhysicalDefense(0)==10 && player.PhysicalDefense(1)==13 &&
        player.PhysicalAbsorption()==7 && player.AttackSpeed()==960,
        "explicit gear/passive refresh replaces external projection under existing percent"))return false;
    if(!Apply(player,Property::Hit,50,0,0,false) ||
       !Apply(player,Property::PhysicalAttack,50,25,0,false) ||
       !Apply(player,Property::MagicAttack,20,50,0,false) ||
       !Apply(player,Property::Defense,50,25,0,false) ||
       !Apply(player,Property::Absorption,50,0,0,false) ||
       !Apply(player,Property::AttackSpeed,25,0,0,false))return false;
    physical=player.PhysicalAttack();magic=player.MagicAttack();
    return Check(physical.hit==50 && physical.minimumAttack==65 && physical.maximumAttack==88 &&
        magic.minimumMagic==7 && magic.maximumMagic==14 &&
        player.PhysicalDefense(0)==7 && player.PhysicalDefense(1)==11 &&
        player.PhysicalAbsorption()==5 && player.AttackSpeed()==1200,
        "removing one owner's percent leaves live gear/passive channels intact");
}

bool ArcherPercent()
{
    auto player=Seed(2);player.skills={{2,6}};
    if(!player.EnsureModifierState() || !Apply(player,Property::PhysicalAttack,50,25,0))return false;
    auto attack=player.PhysicalAttack();
    if(!Check(attack.minimumAttack==66 && attack.maximumAttack==87 && attack.hit==27,
        "archer asymmetric rank6 contribution is inside percent"))return false;
    player.skills={{2,8}};player.RefreshModifierSources();
    attack=player.PhysicalAttack();
    return Check(attack.minimumAttack==67 && attack.maximumAttack==90 &&
        player.modifiers.external.combat.minimumPhysical==24 &&
        player.modifiers.external.combat.maximumPhysical==38,
        "archer refresh uses its own final skill rank without knight bonus");
}

bool VitalityOutsideMaximumPercent()
{
    auto player=Seed();player.properties.health=20;player.skills={{30,1}};
    if(!Check(player.MaximumHp()==248 && player.EnsureModifierState() &&
        player.modifiers.external.flatMaximumHp==19 && player.MaximumHp()==248,
        "fixed-rank vitality neutral contribution seeds outside base channel"))return false;
    if(!Apply(player,Property::MaximumHp,50,0,0))return false;
    player.RefreshModifierSources();
    // This asserts fixed-rank raw-health vitality plus direct HP percentage only.
    // Health-buff + allocation/passive-upgrade Original composition stays open.
    return Check(player.MaximumHp()==362 && player.modifiers.external.flatMaximumHp==19 &&
        player.properties.health==20,"HP percent excludes fixed existing vitality flat bonus");
}

bool RebaseWithoutReset()
{
    auto player=Seed();player.properties.strength=250;
    if(!player.EnsureModifierState() || !Apply(player,Property::Strength,20) ||
       !Apply(player,Property::Strength,50,0,0))return false;
    if(!Check(player.EffectiveAttribute(Attribute::Strength)==405,"uncapped effective attribute exceeds BYTE"))return false;
    player.properties.strength=251;
    player.RebaseModifierAttribute(protocol::character_property::strength);
    if(!Check(player.EffectiveAttribute(Attribute::Strength)==406 &&
        player.modifiers.absoluteAttributes.strength==20 && player.modifiers.percentAttributes.strength==50 &&
        player.modifiers.base.attributes.strength==251 && player.properties.strength==251,
        "allocation rebase preserves absolute/percent channels"))return false;
    const auto hp=player.MaximumHp(),mp=player.MaximumMp();
    const auto physical=player.PhysicalAttack();
    player.properties.level=3;player.RebaseModifierLevel();
    if(!Check(player.MaximumHp()==hp+18 && player.MaximumMp()==mp+8 &&
        player.PhysicalAttack().minimumAttack==physical.minimumAttack+1 &&
        player.PhysicalAttack().maximumAttack==physical.maximumAttack+1 &&
        player.EffectiveAttribute(Attribute::Strength)==406 && player.modifiers.base.level==3,
        "level rebase adjusts only level terms and preserves effects/external producers"))return false;
    player.RebaseModifierAttribute(255);
    return Check(player.EffectiveAttribute(Attribute::Strength)==406 &&
        player.modifiers.CurrentHp()==200 && player.modifiers.CurrentMp()==300,
        "invalid selector and silent rebases do not refill/clamp live resources");
}

bool FullWidthMpAndUnsupportedClass()
{
    auto player=Seed();player.properties.currentMp=90000;
    if(!player.EnsureModifierState() || !Apply(player,Property::MaximumMp,70000))return false;
    if(!Check(player.MaximumMp()==70170 && player.modifiers.CurrentMp()==90000 &&
        player.properties.currentMp==90000,"full DWORD MP getter and independent current-MP owner"))return false;
    if(!Apply(player,Property::MaximumMp,70000,0,1,false))return false;
    if(!Check(player.MaximumMp()==170 && player.modifiers.CurrentMp()==170 &&
        player.properties.currentMp==90000,"model clamp is explicit for caller to copy; no hidden base-profile write"))return false;
    auto unsupported=Seed(3);
    const auto saved=Saved(unsupported);
    return Check(!unsupported.EnsureModifierState() && !unsupported.modifiersActive &&
        Saved(unsupported)==saved,"unrecovered class does not invent modifier initialization");
}
} // namespace

bool RunPlayerModifierProfileTests()
{
    return NeutralAndInitializeOnce() && EffectiveAttributesAndResistances() &&
        SharedGearAndKnightPercent() && ArcherPercent() && VitalityOutsideMaximumPercent() &&
        RebaseWithoutReset() && FullWidthMpAndUnsupportedClass();
}