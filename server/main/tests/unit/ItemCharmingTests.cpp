#include "mainsvrt/world/ItemCharming.h"
#include "mainsvrt/protocol/CharacterInventory.h"

#include <array>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <vector>

namespace {
using namespace mainsvrt;
using Property = protocol::main_to_db::itemCharming::Property;
using Outcome = ItemCharmingOutcome;

struct Draws {
    std::vector<std::uint32_t> values;
    std::size_t used = 0;
    Draws(std::initializer_list<std::uint32_t> input) : values(input) {}
    std::uint32_t Next() {
        const auto position = used++;
        return position < values.size() ? values[position] : 0xffffffffu;
    }
};

protocol::InventoryItem Target(bool armor, std::uint32_t info = 136)
{
    protocol::InventoryItem item{6475,60340,0,info,1,145,false};
    if (armor) item.armor = {true,13,12,0,0,0,0,0,6,0};
    else item.weapon = {true,13,12,0,0,0,0,0,6,7,8};
    return item;
}

CItemDefinitions::Definition Definition(bool armor, int grade = 40)
{
    CItemDefinitions::Definition definition{};
    definition.kind = armor ? InventoryItemKind::Armor : InventoryItemKind::Weapon;
    definition.protection.grade = grade;
    definition.weapon.subtype = WeaponSubtype::Sword;
    definition.armor.slot = ArmorSlot::Shield;
    return definition;
}

std::uint8_t& Stat(protocol::InventoryItem& item, Property property)
{
    switch (property) {
    case Property::attack: return item.weapon.extraAttack;
    case Property::magic: return item.weapon.extraMagic;
    case Property::hit: return item.weapon.extraHit;
    case Property::defense: return item.armor.extraDefense;
    default: return item.armor.extraDodge;
    }
}

ItemCharmingResult Charm(protocol::InventoryItem& target,
    const CItemDefinitions::Definition& definition, Property property, Draws& draws, int prefix = 0)
{
    return BeginItemCharming(target,definition,prefix,property,[&draws] { return draws.Next(); });
}

bool RefusalsAndGrade()
{
    const auto minimum = (std::numeric_limits<std::int32_t>::min)();
    const auto maximum = (std::numeric_limits<std::int32_t>::max)();
    struct GradeCase { int base; int prefix; bool accepted; };
    const GradeCase grades[] = {{39,0,false},{40,0,true},{39,1,true},{40,-1,false},
        {maximum,1,false},{minimum,-1,true},{maximum,maximum,false}};
    for (const bool armor : {false,true}) {
        const auto property = armor ? Property::defense : Property::attack;
        for (const auto& test : grades) {
            auto item = Target(armor); Draws draws{9999999};
            const auto result = Charm(item,Definition(armor,test.base),property,draws,test.prefix);
            if ((result.outcome == Outcome::Success) != test.accepted || draws.used != (test.accepted ? 1u : 0u) ||
                Stat(item,property) != (test.accepted ? 1 : 0) || item.info != 136) return false;
        }
        for (const std::uint32_t info : {1u,65u,137u,201u}) {
            auto item = Target(armor,info); Draws draws{};
            if (Charm(item,Definition(armor),property,draws).outcome != Outcome::Refused ||
                draws.used || item.info != info || Stat(item,property)) return false;
        }
        for (const auto unsupported : {static_cast<Property>(0),static_cast<Property>(255),
            armor ? Property::attack : Property::defense,armor ? Property::hit : Property::dodge}) {
            auto item = Target(armor,200); Draws draws{};
            if (Charm(item,Definition(armor),unsupported,draws).outcome != Outcome::Refused ||
                draws.used || item.info != 200 || item.quantity != 1) return false;
        }
        auto item = Target(armor); Draws mismatch{};
        if (Charm(item,Definition(!armor),property,mismatch).outcome != Outcome::Refused || mismatch.used) return false;
    }
    for (const auto subtype : {WeaponSubtype::Sword,WeaponSubtype::Sword2h,WeaponSubtype::Bow}) {
        auto item = Target(false); auto definition = Definition(false); definition.weapon.subtype = subtype;
        Draws draws{};
        if (Charm(item,definition,Property::magic,draws).outcome != Outcome::Refused || draws.used) return false;
    }
    protocol::InventoryItem general{6470,60330,0,136,2,197,true};
    auto definition = Definition(false); definition.kind = InventoryItemKind::General; Draws draws{};
    return Charm(general,definition,Property::attack,draws).outcome == Outcome::Refused &&
        !draws.used && general.quantity == 2 && general.info == 136;
}

bool RatesAndCaps()
{
    // Literal Original thresholds; exercise the inclusive success edge and the
    // immediately following failure value for every supported table entry.
    const std::array<std::uint32_t,20> attack{{10000000,10000000,10000000,10000000,
        9200000,8200000,7000000,5600000,4000000,3200000,1200000,600000,400000,100000,
        50000,10000,1000,100,10,10}};
    const std::array<std::uint32_t,20> hit{{10000000,6700000,3800000,1500000,900000,
        50000,10000,10,10,10,10,10,10,10,10,10,10,10,10,10}};
    const std::array<std::uint32_t,10> defense{{10000000,8900000,5300000,3700000,1900000,
        1400000,800000,300000,50000,10000}};
    for (const auto property : {Property::attack,Property::magic,Property::hit,Property::defense,Property::dodge}) {
        const bool armor = property == Property::defense || property == Property::dodge;
        const int cap = property == Property::dodge ? 1 : armor ? 10 : 20;
        auto definition = Definition(armor); definition.weapon.subtype = WeaponSubtype::Wand;
        for (int value = 0; value < cap; ++value) {
            const auto threshold = property == Property::defense ? defense[value] :
                property == Property::hit || property == Property::dodge ? hit[value] : attack[value];
            auto item = Target(armor,200); Stat(item,property) = static_cast<std::uint8_t>(value);
            Draws success{threshold-1};
            const auto result = Charm(item,definition,property,success);
            if (result.outcome != Outcome::Success || result.priorProtectionMask != 64 ||
                result.newValue != value+1 || Stat(item,property) != value+1 || success.used != 1 ||
                item.info != 200 || result.endurance != 12 || result.compensationQuantity ||
                (armor ? item.armor.protection : item.weapon.protection) != 6) return false;
            if (threshold < 10000000) {
                item = Target(armor,200); Stat(item,property) = static_cast<std::uint8_t>(value);
                Draws failure{threshold};
                const auto failed = Charm(item,definition,property,failure);
                if (failed.outcome != Outcome::ProtectedFailure || failure.used != 1 ||
                    failed.priorProtectionMask != 64 || Stat(item,property) != value ||
                    failed.endurance != 12 || item.info != 200) return false;
            }
        }
        for (const int value : {cap,255}) {
            auto item = Target(armor,200); Stat(item,property) = static_cast<std::uint8_t>(value); Draws none{};
            const auto result = Charm(item,definition,property,none);
            if (result.outcome != Outcome::ProtectedFailure || none.used || result.priorProtectionMask != 64 ||
                Stat(item,property) != value || item.info != 200 || result.endurance != 12) return false;
        }
        // Even a guaranteed threshold draws once, with unsigned modulo semantics.
        auto item = Target(armor); Draws maximum{0xffffffffu};
        const auto result = Charm(item,definition,property,maximum);
        if (result.outcome != Outcome::Success || maximum.used != 1 || result.priorProtectionMask || item.info != 136) return false;
    }
    return true;
}

bool DamageAndDrawChronology()
{
    struct Damage { std::uint32_t raw; int loss; };
    const Damage cases[] = {{0,3},{19,3},{20,2},{49,2},{50,1},{99,1},{0xffffffffu,1}};
    for (const bool armor : {false,true}) {
        const auto property = armor ? Property::defense : Property::attack;
        for (const auto& test : cases) {
            auto item = Target(armor); Stat(item,property) = armor ? 10 : 20;
            Draws draws{89,test.raw}; // roll90 does not immediately destroy.
            const auto result = Charm(item,Definition(armor),property,draws);
            if (result.outcome != Outcome::EnduranceLoss || draws.used != 2 ||
                result.endurance != 12-test.loss || result.compensationQuantity || result.priorProtectionMask ||
                (armor ? item.armor.currentEndurance : item.weapon.currentEndurance) != 12-test.loss ||
                item.info != 136 || item.quantity != 1) return false;
        }
        for (const std::uint32_t raw : {90u,99u,0xffffffffu}) {
            auto item = Target(armor); Stat(item,property) = armor ? 10 : 20; Draws draws{raw};
            const auto result = Charm(item,Definition(armor),property,draws);
            if (result.outcome != Outcome::Destroyed || draws.used != 1 || result.endurance ||
                (armor ? item.armor.currentEndurance : item.weapon.currentEndurance)) return false;
        }
        auto item = Target(armor); Stat(item,property) = armor ? 10 : 20;
        (armor ? item.armor.currentEndurance : item.weapon.currentEndurance) = 1;
        Draws negative{0,19};
        const auto result = Charm(item,Definition(armor),property,negative);
        if (result.outcome != Outcome::Destroyed || result.endurance != -2 || negative.used != 2 ||
            (armor ? item.armor.currentEndurance : item.weapon.currentEndurance)) return false;
    }
    // Uncapped failure first consumes the upgrade draw, then both damage draws.
    auto item = Target(false); item.weapon.extraAttack = 4; Draws draws{9200000,0,49};
    const auto result = Charm(item,Definition(false),Property::attack,draws);
    return result.outcome == Outcome::EnduranceLoss && draws.used == 3 && result.endurance == 10 &&
        item.weapon.extraAttack == 4 && item.weapon.currentEndurance == 10 && item.info == 136;
}

bool CompensationTables()
{
    constexpr std::array<int,21> weaponGrade{{5,6,6,7,7,8,8,9,10,11,13,15,18,21,24,24,24,24,24,24,24}};
    constexpr std::array<int,21> weaponStat{{0,0,0,1,1,2,2,3,4,5,6,10,18,29,74,100,100,100,100,100,100}};
    constexpr std::array<int,21> shieldGrade{{0,0,0,0,2,2,2,2,3,3,3,3,4,4,4,4,4,4,4,4,4}};
    constexpr std::array<int,11> defenseStat{{0,0,0,1,3,5,8,14,29,50,100}};
    for (int gradeIndex = 0; gradeIndex <= 20; ++gradeIndex) {
        for (const auto subtype : {WeaponSubtype::Sword,WeaponSubtype::Wand,WeaponSubtype::Bow,WeaponSubtype::Sword2h}) {
            for (int stat = 0; stat <= 20; ++stat) {
                auto item = Target(false); item.weapon.extraHit = 20;
                item.weapon.extraAttack = static_cast<std::uint8_t>(stat);
                item.weapon.extraMagic = static_cast<std::uint8_t>(20-stat);
                auto definition = Definition(false,40+gradeIndex); definition.weapon.subtype = subtype;
                Draws draws{90}; const auto result = Charm(item,definition,Property::hit,draws);
                const auto selected = subtype == WeaponSubtype::Wand ? 20-stat : stat;
                if (result.outcome != Outcome::Destroyed || result.compensationQuantity != weaponGrade[gradeIndex]+weaponStat[selected] || draws.used != 1) return false;
            }
        }
        for (int stat = 0; stat <= 10; ++stat) {
            auto item = Target(true); item.armor.extraDodge = 1; item.armor.extraDefense = static_cast<std::uint8_t>(stat);
            auto definition = Definition(true,40+gradeIndex); Draws draws{90};
            const auto result = Charm(item,definition,Property::dodge,draws);
            const auto expected = gradeIndex < 4 ? 0 : shieldGrade[gradeIndex]+defenseStat[stat];
            if (result.outcome != Outcome::Destroyed || result.compensationQuantity != expected || draws.used != 1) return false;
        }
    }
    // Index clamps and signed effective-grade/sell arithmetic, with truncation
    // toward zero before suppressing non-positive armor rewards.
    auto weapon = Target(false); weapon.weapon.extraHit = 255; weapon.weapon.extraAttack = 255;
    auto weaponDefinition = Definition(false,1000); Draws weaponDraw{90};
    if (Charm(weapon,weaponDefinition,Property::hit,weaponDraw).compensationQuantity != 124) return false;
    auto shield = Target(true); shield.armor.extraDodge = 1; shield.armor.extraDefense = 255;
    auto shieldDefinition = Definition(true,1000); Draws shieldDraw{90};
    if (Charm(shield,shieldDefinition,Property::dodge,shieldDraw).compensationQuantity != 104) return false;
    struct Sale { int sell; int stat; int expected; };
    const Sale sales[] = {{0,10,100},{8999,10,100},{9000,10,101},{-11000,10,99},
        {-10999,10,100},{-21000,3,0},{-11000,3,0},
        {(std::numeric_limits<std::int32_t>::max)(),10,0},
        {(std::numeric_limits<std::int32_t>::min)(),10,0}};
    for (const auto slot : {ArmorSlot::Helmet,ArmorSlot::UpperArmor,ArmorSlot::LowerArmor,ArmorSlot::Gauntlet,ArmorSlot::Boots}) {
        for (const auto& test : sales) {
            auto item = Target(true); item.armor.extraDodge = 1; item.armor.extraDefense = static_cast<std::uint8_t>(test.stat);
            auto definition = Definition(true); definition.armor.slot = slot; definition.sell = test.sell; Draws draws{90};
            if (Charm(item,definition,Property::dodge,draws).compensationQuantity != test.expected || draws.used != 1) return false;
        }
    }
    // Prefix grade participates in the shield cutoff and weapon table lookup.
    auto item = Target(true); item.armor.extraDefense = 10; Draws prefixDraw{90};
    return Charm(item,Definition(true,43),Property::defense,prefixDraw,1).compensationQuantity == 102 && prefixDraw.used == 1;
}
} // namespace

bool RunItemCharmingTests()
{
    return RefusalsAndGrade() && RatesAndCaps() && DamageAndDrawChronology() && CompensationTables();
}
