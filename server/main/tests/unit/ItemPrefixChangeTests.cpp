#include "mainsvrt/world/ItemPrefixChange.h"
#include "mainsvrt/world/ItemCharming.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemPrefixChange.h"

#include <algorithm>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <vector>

namespace {
using namespace mainsvrt;
using Outcome = ItemPrefixChangeOutcome;
using Family = ItemPrefixChangeRewardFamily;

struct Calls {
    std::uint32_t raw = 0;
    unsigned draws = 0;
    std::vector<std::int32_t> known{7, 8};
    std::vector<std::int32_t> lookups;
    unsigned payouts = 0;
    std::int32_t payoutGrade = 0;
    std::int32_t payout = 0;
};

protocol::InventoryItem Target(bool armor, std::uint8_t endurance = 12, std::uint32_t info = 136)
{
    protocol::InventoryItem item{7110, 60380, 0, info, 1, 145, false};
    if (armor) item.armor = {true, 13, endurance, 1, 2, 3, 4, 1, 6, 0};
    else item.weapon = {true, 13, endurance, 1, 2, 3, 4, 1, 6, 7, 8};
    return item;
}

CItemDefinitions::Definition Definition(bool armor, std::int32_t grade = 1)
{
    CItemDefinitions::Definition definition{};
    definition.kind = armor ? InventoryItemKind::Armor : InventoryItemKind::Weapon;
    definition.protection.grade = grade;
    definition.armor.slot = ArmorSlot::Shield;
    return definition;
}

ItemPrefixChangeRules Rules(std::int32_t selector, std::int32_t firstThreshold = 100,
    std::int32_t firstPrefix = 7, std::int32_t secondThreshold = 100, std::int32_t secondPrefix = 8)
{
    ItemPrefixChangeRules rules;
    rules.selector = selector;
    rules.choices[0] = {firstThreshold, firstPrefix};
    rules.choices[1] = {secondThreshold, secondPrefix};
    return rules;
}

ItemPrefixChangeResult Apply(protocol::InventoryItem& target, const CItemDefinitions::Definition& definition,
    std::int32_t& prefix, const ItemPrefixChangeRules& rules, Calls& calls, std::int32_t prefixLevel = 0)
{
    return BeginItemPrefixChange(target, definition, prefixLevel, prefix, rules,
        [&calls](std::int32_t id) {
            calls.lookups.push_back(id);
            return std::find(calls.known.begin(), calls.known.end(), id) != calls.known.end();
        }, [&calls] { ++calls.draws; return calls.raw; },
        [&calls](const protocol::InventoryItem&, const CItemDefinitions::Definition&, std::int32_t grade) {
            ++calls.payouts; calls.payoutGrade = grade; return calls.payout;
        });
}

bool SelectorsAndGates()
{
    const auto minimum = (std::numeric_limits<std::int32_t>::min)();
    for (const bool armor : {false, true}) {
        for (const std::int32_t selector : {minimum, -257, -1, 0, 1, 2, 256, 257}) {
            const bool accepted = armor ? selector < 0 || selector == 1 : selector <= 0;
            auto item = Target(armor); std::int32_t prefix = 0; Calls calls;
            const auto result = Apply(item, Definition(armor), prefix, Rules(selector), calls);
            if ((result.outcome == Outcome::Changed) != accepted || calls.draws != (accepted ? 1u : 0u) ||
                calls.lookups.size() != (accepted ? 1u : 0u) || prefix != (accepted ? 7 : 0) ||
                item.info != 136 || item.quantity != 1 || calls.payouts) return false;
        }
        for (const std::uint32_t info : {1u, 65u, 137u, 201u, 0xffffffffu}) {
            auto item = Target(armor, 12, info); std::int32_t prefix = 0; Calls calls;
            if (Apply(item, Definition(armor), prefix, Rules(-1), calls).outcome != Outcome::Refused ||
                calls.draws || !calls.lookups.empty() || prefix || item.info != info || calls.payouts) return false;
        }
        // Prefix callbacks have no grade minimum; even signed-negative grades can change.
        for (const std::int32_t grade : {minimum, -1, 0, 1, 39, 40}) {
            auto item = Target(armor, 12, 200); std::int32_t prefix = 0; Calls calls;
            const auto result = Apply(item, Definition(armor, grade), prefix, Rules(-1), calls);
            if (result.outcome != Outcome::Changed || result.priorProtectionMask != 64 || prefix != 7 ||
                calls.draws != 1 || item.info != 200 || result.endurance != 12 || calls.payouts ||
                (armor ? item.armor.protection : item.weapon.protection) != 6) return false;
        }
    }
    protocol::InventoryItem general{7100, 60370, 0, 136, 2, 197, true};
    auto definition = Definition(false); definition.kind = InventoryItemKind::General;
    std::int32_t prefix = 0; Calls calls;
    return Apply(general, definition, prefix, Rules(-1), calls).outcome == Outcome::Refused &&
        !calls.draws && calls.lookups.empty() && general.quantity == 2;
}

bool OrderedSignedThresholds()
{
    struct Edge { std::uint32_t raw; std::int32_t chosen; };
    const Edge edges[] = {{0,7}, {9,7}, {10,8}, {19,8}, {20,0}, {99,0}, {0xffffffffu,0}};
    for (const auto& edge : edges) {
        auto item = Target(false, 12, 200); std::int32_t prefix = 0; Calls calls; calls.raw = edge.raw;
        const auto result = Apply(item, Definition(false), prefix, Rules(0,10,7,20,8), calls);
        if (calls.draws != 1 || prefix != edge.chosen || item.info != 200 ||
            result.outcome != (edge.chosen ? Outcome::Changed : Outcome::ProtectedFailure)) return false;
    }
    const auto minimum = (std::numeric_limits<std::int32_t>::min)();
    const auto maximum = (std::numeric_limits<std::int32_t>::max)();
    struct Bounds { int first; int second; std::uint32_t raw; int expected; };
    const Bounds bounds[] = {{100,100,99,7}, {100,100,0xffffffffu,7}, {0,100,0,8},
        {minimum,maximum,99,8}, {-1,0,0,0}, {80,10,49,7}, {80,10,89,0}, {101,minimum,99,7}};
    for (const auto& bound : bounds) {
        auto item = Target(true, 12, 200); std::int32_t prefix = 0; Calls calls; calls.raw = bound.raw;
        const auto result = Apply(item, Definition(true), prefix, Rules(1,bound.first,7,bound.second,8), calls);
        if (calls.draws != 1 || prefix != bound.expected ||
            result.outcome != (bound.expected ? Outcome::Changed : Outcome::ProtectedFailure)) return false;
    }
    return true;
}

bool FullIdentityAndMissingLookup()
{
    const auto minimum = (std::numeric_limits<std::int32_t>::min)();
    const auto maximum = (std::numeric_limits<std::int32_t>::max)();
    for (const std::int32_t chosen : {minimum, -257, -1, 0, 255, 256, 257, maximum}) {
        auto item = Target(false, 12, 200); std::int32_t prefix = 7; Calls calls; calls.known = {chosen};
        const auto result = Apply(item, Definition(false), prefix, Rules(0,100,chosen), calls);
        if (result.outcome != Outcome::Changed || prefix != chosen || result.selectedPrefixId != chosen ||
            calls.draws != 1 || calls.lookups != std::vector<std::int32_t>{chosen} || item.info != 200 ||
            item.weapon.currentEndurance != 12 || item.weapon.protection != 6) return false;
    }
    // Same low wire BYTE does not imply the same live DWORD identity.
    for (const auto old : {1, 257, -1, 255}) {
        const std::int32_t chosen = old == 1 ? 257 : old == 257 ? 1 : old == -1 ? 255 : -1;
        auto item = Target(false); std::int32_t prefix = old; Calls calls; calls.known = {chosen};
        if (Apply(item, Definition(false), prefix, Rules(0,100,chosen), calls).outcome != Outcome::Changed ||
            prefix != chosen || calls.draws != 1 || calls.lookups != std::vector<std::int32_t>{chosen}) return false;
    }
    for (const bool armor : {false, true}) {
        auto item = Target(armor, 12, 200); std::int32_t prefix = 7; Calls calls; calls.known.clear();
        const auto result = Apply(item, Definition(armor), prefix, Rules(-1,100,minimum), calls);
        if (result.outcome != Outcome::Refused || result.selectedPrefixId != minimum || prefix != 7 ||
            calls.draws != 1 || calls.lookups != std::vector<std::int32_t>{minimum} || calls.payouts ||
            item.info != 200 || item.quantity != 1 || (armor ? item.armor.currentEndurance : item.weapon.currentEndurance) != 12) return false;
        calls = Calls{}; calls.known.clear(); prefix = 7;
        if (Apply(item, Definition(armor), prefix, Rules(-1,100,7), calls).outcome != Outcome::ProtectedFailure ||
            calls.draws != 1 || !calls.lookups.empty() || prefix != 7) return false;
    }
    return true;
}

bool SameResultAndCompensationGate()
{
    for (const bool armor : {false, true}) {
        for (const std::int32_t count : {(std::numeric_limits<std::int32_t>::min)(), 6, 255,
             (std::numeric_limits<std::int32_t>::max)()}) {
            auto item = Target(armor, 1, 200); (armor ? item.armor.protection : item.weapon.protection) = count;
            std::int32_t prefix = 7; Calls calls;
            const auto result = Apply(item, Definition(armor), prefix, Rules(-1,100,7), calls);
            if (result.outcome != Outcome::ProtectedFailure || calls.draws != 1 || !calls.lookups.empty() ||
                result.priorProtectionMask != 64 || item.info != 200 || result.endurance != 1 || calls.payouts ||
                (armor ? item.armor.protection : item.weapon.protection) != count) return false;
        }
        for (const int endurance : {0, 1, 4, 5, 6, 12, 255}) {
            auto item = Target(armor, static_cast<std::uint8_t>(endurance)); std::int32_t prefix = 7; Calls calls;
            const auto result = Apply(item, Definition(armor), prefix, Rules(-1,0,8,-1,8), calls);
            if (result.outcome != (endurance > 5 ? Outcome::EnduranceLoss : Outcome::Destroyed) ||
                result.endurance != endurance-5 || calls.draws != 1 || !calls.lookups.empty() || calls.payouts ||
                prefix != 7 || item.info != 136 || item.quantity != 1 ||
                (armor ? item.armor.currentEndurance : item.weapon.currentEndurance) != (endurance > 5 ? endurance-5 : 0)) return false;
        }
    }
    const auto minimum = (std::numeric_limits<std::int32_t>::min)();
    const auto maximum = (std::numeric_limits<std::int32_t>::max)();
    struct Grade { int base; int level; bool pays; int effective; };
    const Grade grades[] = {{1,1,false,2}, {39,0,false,39}, {39,1,true,40}, {40,0,true,40},
        {maximum,1,false,minimum}, {minimum,-1,true,maximum}};
    for (const auto& grade : grades) {
        for (const bool armor : {false, true}) {
            auto item = Target(armor, 5); std::int32_t prefix = 7; Calls calls; calls.payout = 105;
            const auto result = Apply(item, Definition(armor,grade.base), prefix, Rules(-1,100,7), calls,grade.level);
            if (result.outcome != Outcome::Destroyed || calls.draws != 1 || result.endurance ||
                calls.payouts != (grade.pays ? 1u : 0u) || result.compensationQuantity != (grade.pays ? 105 : 0) ||
                (grade.pays && calls.payoutGrade != grade.effective) || prefix != 7 ||
                result.rewardFamily != (armor ? Family::Defense : Family::Weapon)) return false;
        }
    }
    return true;
}

bool PayoutDelegation()
{
    // Actual shared charm math, with literal expected payouts and no copied tables.
    struct Payment { bool armor; bool wand; ArmorSlot slot; int grade; int prefixLevel;
        int sell; int attack; int magic; int defense; int amount; };
    const Payment payments[] = {{false,false,ArmorSlot::Shield,40,0,0,20,0,0,105},
        {false,true,ArmorSlot::Shield,40,0,0,0,20,0,105},
        {false,false,ArmorSlot::Shield,60,0,0,20,0,0,124},
        {true,false,ArmorSlot::Shield,40,0,0,0,0,10,0},
        {true,false,ArmorSlot::Shield,44,0,0,0,0,10,102},
        {true,false,ArmorSlot::Shield,43,1,0,0,0,10,102},
        {true,false,ArmorSlot::Shield,1000,0,0,0,0,255,104},
        {true,false,ArmorSlot::Helmet,40,0,0,0,0,10,100},
        {true,false,ArmorSlot::Helmet,40,0,9000,0,0,10,101},
        {true,false,ArmorSlot::Helmet,40,0,-11000,0,0,10,99},
        {true,false,ArmorSlot::Helmet,40,0,-11000,0,0,3,0}};
    for (const auto& payment : payments) {
        auto item = Target(payment.armor, 5); std::int32_t prefix = 0; Calls calls;
        auto definition = Definition(payment.armor,payment.grade);
        definition.weapon.subtype = payment.wand ? WeaponSubtype::Wand : WeaponSubtype::Sword;
        definition.armor.slot = payment.slot;
        definition.sell = payment.sell;
        item.weapon.extraAttack = static_cast<std::uint8_t>(payment.attack);
        item.weapon.extraMagic = static_cast<std::uint8_t>(payment.magic);
        item.armor.extraDefense = static_cast<std::uint8_t>(payment.defense);
        const auto result = BeginItemPrefixChange(item,definition,payment.prefixLevel,prefix,Rules(-1,0,7,0,8),
            [&calls](std::int32_t id) { calls.lookups.push_back(id); return false; },
            [&calls] { ++calls.draws; return calls.raw; },
            [&calls](const protocol::InventoryItem& target, const CItemDefinitions::Definition& source, std::int32_t grade) {
                ++calls.payouts; calls.payoutGrade = grade;
                return ItemCharmingCompensation(target,source,grade);
            });
        if (result.outcome != Outcome::Destroyed || calls.draws != 1 || calls.payouts != 1 ||
            !calls.lookups.empty() || calls.payoutGrade != payment.grade+payment.prefixLevel ||
            result.compensationQuantity != payment.amount ||
            result.rewardFamily != (payment.armor ? Family::Defense : Family::Weapon)) return false;
    }
    return true;
}

bool OrnamentPrefixDecisions()
{
    auto item = Target(false);
    item.weapon = {};
    item.ornament = true;
    item.info = 200;
    auto definition = Definition(false);
    definition.kind = InventoryItemKind::Ornament;
    std::int32_t prefix = 0;
    Calls calls;
    auto result = Apply(item,definition,prefix,Rules(2),calls);
    if (result.outcome != Outcome::Changed || prefix != 7 || result.priorProtectionMask ||
        item.info != 200 || calls.draws != 1 || calls.payouts) return false;
    result = Apply(item,definition,prefix,Rules(2),calls);
    if (result.outcome != Outcome::SameOrnamentPrefix || calls.draws != 2 || item.info != 200 ||
        result.priorProtectionMask || result.endurance || calls.payouts) return false;
    for (const auto selector : {0,1,3}) {
        result = Apply(item,definition,prefix,Rules(selector),calls);
        if (result.outcome != Outcome::Refused || calls.draws != 2) return false;
    }
    item.info |= 1;
    result = Apply(item,definition,prefix,Rules(-1),calls);
    if (result.outcome != Outcome::Refused || calls.draws != 2) return false;
    item.info &= ~1u;
    result = Apply(item,definition,prefix,Rules(-1,100,99),calls);
    if (result.outcome != Outcome::Refused || calls.draws != 3 || prefix != 7 || item.info != 200) return false;
    calls.known.push_back(256);
    result = Apply(item,definition,prefix,Rules(-1,100,256),calls);
    if (result.outcome != Outcome::Changed || calls.draws != 4 || prefix != 256) return false;
    result = Apply(item,definition,prefix,Rules(-1,100,256),calls);
    return result.outcome == Outcome::SameOrnamentPrefix && calls.draws == 5 && !calls.payouts;
}

bool LiteralReasonAsymmetry()
{
    using namespace protocol::main_to_db::itemPrefixChange;
    // Weapon and defense delete the target with27, but defense rewards use21.
    // Source consumption remains the existing C2S57 reason21 in its caller.
    return protectedFailure == 255 && targetDestructionReason == 27 &&
        weaponRewardReason == 27 && armorRewardReason == 21;
}
} // namespace

bool RunItemPrefixChangeTests()
{
    return OrnamentPrefixDecisions() && SelectorsAndGates() && OrderedSignedThresholds() && FullIdentityAndMissingLookup() &&
        SameResultAndCompensationGate() && PayoutDelegation() && LiteralReasonAsymmetry();
}
