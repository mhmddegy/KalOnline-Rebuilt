#include "mainsvrt/world/EnforcedWeaponOptions.h"
#include "mainsvrt/world/PlayerModifiers.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <cstdio>
#include <initializer_list>
#include <vector>

namespace {
using namespace mainsvrt;
using Operation = EnforcedWeaponOptionOperation;
using Action = EnforcedWeaponOptionAction;
using Property = ItemModifierProperty;

bool Check(bool value, const char* message)
{
    if (!value) std::fprintf(stderr, "FAIL enforced weapon options: %s\n", message);
    return value;
}
bool General(const EnforcedWeaponOptionCommand& c, unsigned mask, bool enabled)
{
    return c.action == Action::GeneralState && c.generalMask == mask && c.enabled == enabled;
}
bool Modifier(const EnforcedWeaponOptionCommand& c, Property property, bool enabled,
    int first, int second = 0, int absolute = 1)
{
    return c.action == Action::Modifier && c.modifier.property == property && c.enabled == enabled &&
        c.modifier.first == first && c.modifier.second == second && c.modifier.absoluteSelector == absolute;
}

bool LiteralCommands()
{
    auto plan = PlanEnforcedWeaponOptions(0x80100u, 0, Operation::ManualWear);
    if (!Check(plan.count == 5 && General(plan.commands[0], 0x100000u, true) &&
        Modifier(plan.commands[1], Property::MaximumHp, true, 20) &&
        Modifier(plan.commands[2], Property::Strength, true, 2) &&
        Modifier(plan.commands[3], Property::Intelligence, true, 2) &&
        Modifier(plan.commands[4], Property::Dexterity, true, 2), "tier1 exact ordered HP/STR/INT/DEX")) return false;
    plan = PlanEnforcedWeaponOptions(0x100100u, 0, Operation::ManualWear);
    if (!Check(plan.count == 6 && General(plan.commands[0], 0x80000000u, true) &&
        General(plan.commands[1], 0x100000u, true) && Modifier(plan.commands[2], Property::MaximumHp, true, 50) &&
        Modifier(plan.commands[3], Property::Strength, true, 3), "tier2 marker is first")) return false;
    plan = PlanEnforcedWeaponOptions(0x180200u, 0, Operation::ManualWear);
    if (!Check(plan.count == 5 && General(plan.commands[0], 0x80000000u, true) &&
        Modifier(plan.commands[2], Property::MaximumMp, true, 20) &&
        Modifier(plan.commands[3], Property::Wisdom, true, 2) &&
        Modifier(plan.commands[4], Property::Health, true, 2), "mixed tier flags select tier1 amounts but add tier2 marker")) return false;
    plan = PlanEnforcedWeaponOptions(0x100100u, 0, Operation::Remove);
    if (!Check(plan.count == 6 && General(plan.commands[0], 0x100000u, false) &&
        Modifier(plan.commands[1], Property::MaximumHp, false, 20) &&
        General(plan.commands[5], 0x80000000u, false), "remove after load uses live marker, not item tier2")) return false;
    plan = PlanEnforcedWeaponOptions(0x80100u, 0x80000000u, Operation::Remove);
    if (!Check(plan.count == 5 && Modifier(plan.commands[1], Property::MaximumHp, false, 50),
        "live tier2 marker overrides tier1 item on removal and is not cleared without item tier2")) return false;
    for (unsigned option = 0x400u; option <= 0x4000u; option <<= 1) {
        plan = PlanEnforcedWeaponOptions(option, 0, Operation::ManualWear);
        if (!Check(plan.count == 1 && General(plan.commands[0], option << 12, true), "marker-only options")) return false;
    }
    plan = PlanEnforcedWeaponOptions(0x120000u, 0, Operation::ManualWear);
    if (!Check(plan.count == 4 && General(plan.commands[1], 0x20000000u, true) &&
        Modifier(plan.commands[2], Property::PhysicalAttack, true, 50, 50) &&
        Modifier(plan.commands[3], Property::MagicAttack, true, 50, 50), "special attack min/max pairs")) return false;
    plan = PlanEnforcedWeaponOptions(0x140000u, 0, Operation::ManualWear);
    if (!Check(plan.count == 9 && General(plan.commands[1], 0x40000000u, true) &&
        Modifier(plan.commands[2], Property::MaximumHp, true, 50) && Modifier(plan.commands[3], Property::MaximumMp, true, 50) &&
        Modifier(plan.commands[4], Property::Strength, true, 6) && Modifier(plan.commands[5], Property::Intelligence, true, 6) &&
        Modifier(plan.commands[6], Property::Dexterity, true, 6) && Modifier(plan.commands[7], Property::Wisdom, true, 10) &&
        Modifier(plan.commands[8], Property::Health, true, 10), "maximum command count and special attribute order")) return false;
    return true;
}

bool PercentAndSelection()
{
    for (const unsigned option : {0x8000u, 0x10000u}) for (const bool higher : {false, true}) {
        const bool hpIncrease = option == 0x8000u;
        const auto wear = PlanEnforcedWeaponOptions(option | (higher ? 0x100000u : 0x80000u), 0, Operation::ManualWear);
        const std::size_t offset = higher ? 2 : 1;
        if (!Check(Modifier(wear.commands[offset], Property::MaximumHp, hpIncrease,
            higher ? (hpIncrease ? 20 : 10) : (hpIncrease ? 10 : 5), 0, 0) &&
            Modifier(wear.commands[offset + 1], Property::MaximumMp, !hpIncrease,
            higher ? (hpIncrease ? 10 : 20) : (hpIncrease ? 5 : 10), 0, 0), "percent apply selectors and exact values")) return false;
        const auto remove = PlanEnforcedWeaponOptions(option, higher ? 0x80000000u : 0, Operation::Remove);
        if (!Check(remove.count == 3 && Modifier(remove.commands[1], Property::MaximumHp, !hpIncrease,
            higher ? (hpIncrease ? 20 : 10) : (hpIncrease ? 10 : 5), 0, 0) &&
            Modifier(remove.commands[2], Property::MaximumMp, hpIncrease,
            higher ? (hpIncrease ? 10 : 20) : (hpIncrease ? 5 : 10), 0, 0), "percent removal retains explicit asymmetric selectors")) return false;
    }
    if (!Check(PlanEnforcedWeaponOptions(0xffffffffu, 0xffffffffu, Operation::LoadedWear).count == 0 &&
        PlanEnforcedWeaponOptions(0x100000u, 0, Operation::ManualWear).count == 0 &&
        PlanEnforcedWeaponOptions(0x100000u, 0x80000000u, Operation::Remove).count == 0, "loaded and empty option masks are quiet")) return false;
    const auto wear = PlanEnforcedWeaponOptions(0x100300u, 0, Operation::ManualWear);
    const auto remove = PlanEnforcedWeaponOptions(0x100300u, 0x80000000u, Operation::Remove);
    return Check(wear.count == 1 && General(wear.commands[0], 0x80000000u, true) &&
        remove.count == 6 && General(remove.commands[0], 0x100000u, false) &&
        Modifier(remove.commands[1], Property::MaximumHp, false, 50) && General(remove.commands[5], 0x80000000u, false),
        "multi-bit wear matches no option; removal chooses first bit");
}

bool SharedModifierRoundTrip()
{
    PlayerModifierState state;
    PlayerModifierBase input;input.level = 2;input.characterClass = 0;
    input.attributes = {60, 1, 1, 1, 5};input.currentHp = 1;input.currentMp = 1;
    if (!state.Initialize(input)) return false;
    const auto baselineHp = state.MaximumHp();const auto baselineMp = state.MaximumMp();
    unsigned general = 0;
    const auto run = [&](const EnforcedWeaponOptionPlan& plan) {
        for (std::size_t i = 0; i < plan.count; ++i) {
            const auto& c = plan.commands[i];
            if (c.action == Action::GeneralState) general = c.enabled ? general | c.generalMask : general & ~c.generalMask;
            else if (!state.Modify(c.modifier, c.enabled).handled) return false;
        }
        return true;
    };
    if (!run(PlanEnforcedWeaponOptions(0x80100u, general, Operation::ManualWear)) ||
        !Check(state.Attribute(PlayerAttribute::Strength) == 62 && state.MaximumHp() == baselineHp + 20,
            "shared modifier owner handles option property IDs")) return false;
    if (!run(PlanEnforcedWeaponOptions(0x80100u, general, Operation::Remove))) return false;
    return Check(general == 0 && state.Attribute(PlayerAttribute::Strength) == 60 &&
        state.MaximumHp() == baselineHp && state.MaximumMp() == baselineMp, "manual tier1 state/property round trip");
}

bool LoadedPrepassAndWireOrder()
{
    //427AA0 alone remains ordinary activation. Its complete456C40 caller has
    //a distinct earlier option prepass, with the same properties but no46.
    const auto manual = PlanEnforcedWeaponOptions(0x100100u, 0, Operation::ManualWear);
    const auto loaded = PlanEnforcedWeaponOptions(0x100100u, 0, Operation::LoadedPrepass);
    if (!Check(loaded.count == manual.count && loaded.count == 6, "loaded prepass applies all option commands")) return false;
    for (std::size_t i = 0; i < loaded.count; ++i) {
        const auto& a = manual.commands[i];const auto& b = loaded.commands[i];
        if (!Check(a.action == b.action && a.enabled == b.enabled && a.generalMask == b.generalMask &&
            a.modifier.property == b.modifier.property && a.modifier.first == b.modifier.first &&
            a.modifier.second == b.modifier.second && a.modifier.absoluteSelector == b.modifier.absoluteSelector &&
            a.broadcastState && (b.broadcastState == (b.action != Action::GeneralState)),
            "prepass differs only in silent General behavior")) return false;
    }
    CItemDefinitions definitions;
    CItemDefinitions::Weapon sword;
    CItemDefinitions::Weapon twoHanded;twoHanded.subtype = WeaponSubtype::Sword2h;
    ArmorDefinition armor;armor.slot = ArmorSlot::UpperArmor;
    OrnamentDefinition ornament;ornament.subtype = OrnamentSubtype::Ring;
    if (!definitions.RegisterWeapon(61000, 2, sword) || !definitions.RegisterWeapon(61001, 2, twoHanded) ||
        !definitions.RegisterArmor(61002, 2, armor) || !definitions.RegisterOrnament(61003, 2, ornament) ||
        !definitions.Register(61004, InventoryItemKind::General, 2, true) ||
        !definitions.Register(31, InventoryItemKind::Currency, 2, true)) return false;
    struct Row { std::uint16_t index;std::uint32_t id,info; };
    const Row rows[]{
        {61000, 90, 0x80101u}, {61004, 30, 0x100201u}, {61000, 90, 0x88001u},
        {31, 20, 0x100101u}, {61002, 50, 0x80101u}, {61001, 40, 0x80101u}, {61003, 60, 0x80101u},
        {61000, 70, 0x80100u}, {61999, 80, 0x80101u}
    };
    std::vector<std::uint8_t> bytes(1 + sizeof(rows) / sizeof(rows[0]) * 26);
    bytes[0] = static_cast<std::uint8_t>(sizeof(rows) / sizeof(rows[0]));
    for (std::size_t i = 0; i < bytes[0]; ++i) {
        auto* row = bytes.data() + 1 + i * 26;
        protocol::WriteU16(row, rows[i].index);protocol::WriteU32(row + 2, rows[i].id);
        protocol::WriteU32(row + 7, rows[i].info);protocol::WriteU32(row + 11, 1);
        row[15] = row[16] = 100;
    }
    const auto* cursor = bytes.data();std::vector<protocol::InventoryItem> inventory;
    std::vector<std::uint32_t> infos;std::uint32_t currency = 0;
    if (!Check(protocol::DecodeCharacterInventory(cursor, bytes.data() + bytes.size(), definitions, 1,
        inventory, &currency, nullptr, &infos), "equipped options decode for every known family")) return false;
    const std::vector<std::uint32_t> expected{0x80101u,0x100201u,0x88001u,0x100101u,0x80101u,0x80101u,0x80101u};
    if (!Check(infos == expected && inventory.size() == 7 && inventory[0].id == 20 && inventory.back().id == 90 &&
        inventory.back().info == 0x80101u && currency == 20 && cursor == bytes.data() + bytes.size(),
        "wire-order DTO preserves duplicate effects before signed-IID sorted first-registration map")) return false;
    //The callback is before later class/level/slot activation validation.
    const auto refusedLater = PlanEnforcedWeaponOptions(infos[0], 0, Operation::LoadedPrepass);
    return Check(refusedLater.count == 5 && Modifier(refusedLater.commands[1], Property::MaximumHp, true, 20),
        "prepass has no ordinary activation requirement gate");
}
} // namespace

bool RunEnforcedWeaponOptionsTests()
{
    return LiteralCommands() && PercentAndSelection() && SharedModifierRoundTrip() && LoadedPrepassAndWireOrder();
}
