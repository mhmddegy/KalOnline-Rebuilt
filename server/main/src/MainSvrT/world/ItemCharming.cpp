#include "mainsvrt/world/ItemCharming.h"
#include "mainsvrt/protocol/CharacterInventory.h"

#include <algorithm>
#include <array>
#include <cstring>

namespace mainsvrt {
namespace {
using Property = protocol::main_to_db::itemCharming::Property;

// Matching Original tables4D5B88,4D5BE8,4D5C48.
constexpr std::array<std::uint32_t,20> attackRate{{
    10000000,10000000,10000000,10000000,9200000,8200000,7000000,5600000,4000000,3200000,
    1200000,600000,400000,100000,50000,10000,1000,100,10,10}};
constexpr std::array<std::uint32_t,10> defenseRate{{
    10000000,8900000,5300000,3700000,1900000,1400000,800000,300000,50000,10000}};
constexpr std::array<std::uint32_t,20> hitRate{{
    10000000,6700000,3800000,1500000,900000,50000,10000,10,10,10,
    10,10,10,10,10,10,10,10,10,10}};
// Matching Original compensation tables4D5F38,4D5F90,4D5FE8,4D603C.
constexpr std::array<std::int32_t,21> weaponGradeCompensation{{
    5,6,6,7,7,8,8,9,10,11,13,15,18,21,24,24,24,24,24,24,24}};
constexpr std::array<std::int32_t,21> weaponStatCompensation{{
    0,0,0,1,1,2,2,3,4,5,6,10,18,29,74,100,100,100,100,100,100}};
constexpr std::array<std::int32_t,21> shieldGradeCompensation{{
    0,0,0,0,2,2,2,2,3,3,3,3,4,4,4,4,4,4,4,4,4}};
constexpr std::array<std::int32_t,11> defenseStatCompensation{{0,0,0,1,3,5,8,14,29,50,100}};

std::int32_t AddDword(std::int32_t left, std::int32_t right) noexcept
{
    const std::uint32_t bits = static_cast<std::uint32_t>(left) + static_cast<std::uint32_t>(right);
    std::int32_t result;
    std::memcpy(&result,&bits,sizeof(result));
    return result;
}

std::uint32_t Roll(std::uint32_t maximum, const ItemCharmingDraw& draw)
{
    //406E10(1,maximum): unsigned modulo of the same stream used by the world.
    return 1u + draw() % maximum;
}

std::int32_t Compensation(const protocol::InventoryItem& item,
    const CItemDefinitions::Definition& definition, std::int32_t grade) noexcept
{
    const auto gradeIndex = static_cast<std::size_t>((std::min)(grade-40,20));
    if (item.weapon.present) {
        const auto stat = definition.weapon.subtype == WeaponSubtype::Wand ?
            item.weapon.extraMagic : item.weapon.extraAttack;
        return weaponGradeCompensation[gradeIndex] + weaponStatCompensation[(std::min)(int(stat),20)];
    }
    const auto stat = defenseStatCompensation[(std::min)(int(item.armor.extraDefense),10)];
    if (definition.armor.slot == ArmorSlot::Shield) {
        return grade >= 44 ? shieldGradeCompensation[gradeIndex] + stat : 0;
    }
    // Original ADD wraps before signed IDIV, which truncates toward zero.
    const auto quantity = stat + AddDword(definition.sell,1000) / 10000;
    return quantity > 0 ? quantity : 0;
}
} // namespace

std::int32_t ItemCharmingCompensation(const protocol::InventoryItem& target,
    const CItemDefinitions::Definition& definition,std::int32_t effectiveGrade) noexcept
{
    return effectiveGrade >= 40 ? Compensation(target,definition,effectiveGrade) : 0;
}

ItemCharmingResult BeginItemCharming(protocol::InventoryItem& target,
    const CItemDefinitions::Definition& definition, int prefixLevel,
    Property property, const ItemCharmingDraw& draw)
{
    ItemCharmingResult result;
    const auto grade = AddDword(definition.protection.grade,prefixLevel);
    if (grade < 40 || (target.info & protocol::item_info::equipped)) return result;

    std::uint8_t* stat = nullptr;
    std::uint8_t* endurance = nullptr;
    std::uint32_t threshold = 0;
    int cap = 0;
    if (target.weapon.present && definition.kind == InventoryItemKind::Weapon) {
        endurance = &target.weapon.currentEndurance;
        switch (property) {
        case Property::attack: stat = &target.weapon.extraAttack; cap = 20; break;
        case Property::magic:
            if (definition.weapon.subtype != WeaponSubtype::Wand) return result;
            stat = &target.weapon.extraMagic; cap = 20; break;
        case Property::hit: stat = &target.weapon.extraHit; cap = 20; break;
        default: return result;
        }
        if (*stat < cap) threshold = property == Property::hit ? hitRate[*stat] : attackRate[*stat];
    } else if (target.armor.present && definition.kind == InventoryItemKind::Armor) {
        endurance = &target.armor.currentEndurance;
        switch (property) {
        case Property::defense: stat = &target.armor.extraDefense; cap = 10; break;
        case Property::dodge: stat = &target.armor.extraDodge; cap = 1; break;
        default: return result;
        }
        if (*stat < cap) threshold = property == Property::dodge ? hitRate[*stat] : defenseRate[*stat];
    } else return result;

    result.priorProtectionMask = static_cast<std::uint8_t>(target.info &
        protocol::main_to_db::itemCharming::protectionFlag);
    result.endurance = *endurance;
    if (*stat < cap && threshold >= Roll(10000000,draw)) {
        result.newValue = ++*stat;
        result.outcome = ItemCharmingOutcome::Success;
    } else if (result.priorProtectionMask) {
        result.outcome = ItemCharmingOutcome::ProtectedFailure;
    } else {
        if (Roll(100,draw) > 90) result.endurance = 0;
        else {
            const auto damageRoll = Roll(100,draw);
            result.endurance -= damageRoll <= 20 ? 3 : damageRoll <= 50 ? 2 : 1;
        }
        if (result.endurance <= 0) {
            *endurance = 0;
            result.outcome = ItemCharmingOutcome::Destroyed;
            result.compensationQuantity = ItemCharmingCompensation(target,definition,grade);
        } else {
            *endurance = static_cast<std::uint8_t>(result.endurance);
            result.outcome = ItemCharmingOutcome::EnduranceLoss;
        }
    }
    return result;
}
} // namespace mainsvrt
