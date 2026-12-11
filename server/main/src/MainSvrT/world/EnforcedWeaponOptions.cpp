#include "mainsvrt/world/EnforcedWeaponOptions.h"

#include <initializer_list>

namespace mainsvrt {
namespace {

void General(EnforcedWeaponOptionPlan& plan, std::uint32_t mask, bool enabled) noexcept
{
    auto& command = plan.commands[plan.count++];
    command.action = EnforcedWeaponOptionAction::GeneralState;
    command.generalMask = mask;
    command.enabled = enabled;
}

void Modify(EnforcedWeaponOptionPlan& plan, ItemModifierProperty property,
    bool enabled, int first, int second = 0, bool percent = false) noexcept
{
    auto& command = plan.commands[plan.count++];
    command.action = EnforcedWeaponOptionAction::Modifier;
    command.enabled = enabled;
    command.modifier.property = property;
    command.modifier.first = first;
    command.modifier.second = second;
    command.modifier.absoluteSelector = percent ? 0 : 1;
}

void Attributes(EnforcedWeaponOptionPlan& plan, std::uint32_t option,
    bool enabled, bool secondTier) noexcept
{
    using Property = ItemModifierProperty;
    if (option == 0x100u) {
        Modify(plan, Property::MaximumHp, enabled, secondTier ? 50 : 20);
        for (auto property : {Property::Strength, Property::Intelligence, Property::Dexterity})
            Modify(plan, property, enabled, secondTier ? 3 : 2);
    } else if (option == 0x200u) {
        Modify(plan, Property::MaximumMp, enabled, secondTier ? 50 : 20);
        Modify(plan, Property::Wisdom, enabled, secondTier ? 5 : 2);
        Modify(plan, Property::Health, enabled, secondTier ? 5 : 2);
    }
}

} // namespace

EnforcedWeaponOptionPlan PlanEnforcedWeaponOptions(std::uint32_t itemInfo,
    std::uint32_t currentGeneralState, EnforcedWeaponOptionOperation operation) noexcept
{
    using namespace enforced_weapon_options;
    using Property = ItemModifierProperty;
    EnforcedWeaponOptionPlan plan;
    auto option = itemInfo & optionMask;
    if (!option || operation == EnforcedWeaponOptionOperation::LoadedWear) return plan;

    const bool wear = operation != EnforcedWeaponOptionOperation::Remove;
    const bool tier1 = (itemInfo & firstTier) != 0;
    const bool tier2 = (itemInfo & secondTier) != 0;
    if (wear && tier2) General(plan, secondTierGeneral, true);
    if (!wear) option &= 0u - option; // Original low-to-high bit-test removal chain.

    // Unlike removal, the original wear switch ignores a multi-option mask.
    if ((option & (option - 1u)) == 0) {
        General(plan, option << 12, wear);
        const bool removeTier2 = (currentGeneralState & secondTierGeneral) != 0;
        if (option == 0x100u || option == 0x200u) {
            if (!wear || tier1 || tier2) Attributes(plan, option, wear,
                wear ? (!tier1 && tier2) : removeTier2);
        } else if (option == 0x8000u || option == 0x10000u) {
            if (!wear || tier1 || tier2) {
                const bool higher = wear ? (!tier1 && tier2) : removeTier2;
                const bool hpIncrease = option == 0x8000u;
                Modify(plan, Property::MaximumHp, wear ? hpIncrease : !hpIncrease,
                    higher ? (hpIncrease ? 20 : 10) : (hpIncrease ? 10 : 5), 0, true);
                Modify(plan, Property::MaximumMp, wear ? !hpIncrease : hpIncrease,
                    higher ? (hpIncrease ? 10 : 20) : (hpIncrease ? 5 : 10), 0, true);
            }
        } else if (option == 0x20000u) {
            Modify(plan, Property::PhysicalAttack, wear, 50, 50);
            Modify(plan, Property::MagicAttack, wear, 50, 50);
        } else if (option == 0x40000u) {
            Modify(plan, Property::MaximumHp, wear, 50);
            Modify(plan, Property::MaximumMp, wear, 50);
            for (auto property : {Property::Strength, Property::Intelligence, Property::Dexterity})
                Modify(plan, property, wear, 6);
            Modify(plan, Property::Wisdom, wear, 10);
            Modify(plan, Property::Health, wear, 10);
        }
    }
    if (!wear && tier2) General(plan, secondTierGeneral, false);
    if (operation == EnforcedWeaponOptionOperation::LoadedPrepass) {
        for (std::size_t i = 0; i < plan.count; ++i) {
            if (plan.commands[i].action == EnforcedWeaponOptionAction::GeneralState)
                plan.commands[i].broadcastState = false;
        }
    }
    return plan;
}

} // namespace mainsvrt
