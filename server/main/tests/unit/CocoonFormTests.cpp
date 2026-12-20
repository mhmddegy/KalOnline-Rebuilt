#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/CocoonTransformPackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/CocoonForm.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/Monster.h"

namespace {

bool TestFury()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    std::uint32_t remaining = 42;
    if (TryDebitCocoonSkillRage(4799, 4800, remaining) || remaining != 42 ||
        !TryDebitCocoonSkillRage(400000, 4800, remaining) || remaining != 395200 ||
        !TryDebitCocoonSkillRage(4800, 4800, remaining) || remaining != 0 ||
        TryDebitCocoonSkillRage(0xffffffffu, 0, remaining) ||
        !TryDebitCocoonSkillRage(0x7fffffffu, -1, remaining) || remaining != 0) return false;

    constexpr auto skill = client_to_main::cocoon_transform::furySkill;
    const std::uint8_t request[]{CClientHandshake::EncodeByte(7, skill), CClientHandshake::EncodeByte(7, 255)};
    std::uint8_t slot = 0;
    if (DecodeCocoonSkill(7, request, 0, slot) ||
        !DecodeCocoonSkill(7, request, sizeof request, slot) || slot != skill ||
        EncodeSupportSkillResult(slot, 0x12345678, 0x12345678, 0) !=
            std::array<std::uint8_t, 14>{{14, 0, 63, 69, 0x78, 0x56, 0x34, 0x12, 0x78, 0x56, 0x34, 0x12, 0, 0}}) return false;

    StateMarkers markers;
    const auto fury = StateMarkerType::CocoonFury;
    if (!markers.AttachGroupTwoBuff(StateMarkerType::KnightProtect, 12, 3) ||
        !markers.AttachGroupTwoBuff(fury, 15000, 0) || markers.At(0).type != fury ||
        markers.AttachGroupTwoBuff(fury, 20000, 0) || markers.Find(fury)->remainingSeconds != 15000 ||
        markers.Size() != 2) return false;

    NormalAttackInput input{1000, 0, 1000, 10, 10, 0, 1000, 50, 50, 0, 0, 100};
    unsigned draws = 0;
    const auto draw = [&] { ++draws; return 99u; };
    NormalAttackResult result{};
    if (!ResolveNormalAttack(input, draw, result) || result.hpLoss || draws != 1) return false;
    input.forcedHit = true;
    draws = 0;
    if (!ResolveNormalAttack(input, draw, result) || result.hpLoss != 50 || draws != 1 ||
        result.nextAction != 2000) return false; // Fatal still rolls.
    input.targetRangeProtected = true;
    draws = 0;
    return ResolvePlayerNormalAttack(input, 2, draw, result) && !result.hpLoss &&
        result.rangeProtectionConsumed && draws == 0;
}

bool TestFatalBlow()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    constexpr auto skill = client_to_main::cocoon_transform::fatalBlowSkill;
    const auto target = std::uint32_t{0x89abcdef};
    std::uint8_t bytes[]{skill, 1, 0xef, 0xcd, 0xab, 0x89};
    for (auto& byte : bytes) byte = CClientHandshake::EncodeByte(7, byte);
    ActiveSkillRequest request{};
    if (DecodeActiveSkillRequest(7, bytes, sizeof bytes - 1, request) ||
        !DecodeActiveSkillRequest(7, bytes, sizeof bytes, request) || request.index != skill ||
        request.targetKind != client_to_main::AttackTargetKind::Monster || request.targetId != target) return false;
    if (EncodeSkillAttackResult(skill, 0x12345678, target, 0, 187, 0, main_to_client::AttackResultFlag::Damage) !=
        std::array<std::uint8_t, 19>{{19, 0, 63, 67, 0x78, 0x56, 0x34, 0x12, 0xef, 0xcd, 0xab, 0x89, 1, 0, 187, 0, 0, 0, 1}})
        return false;

    NormalAttackInput input{2000, 0, 1400, 40, 40, 0, 1000, 50, 51, 10, 20, 500};
    unsigned draws = 0;
    const auto draw = [&] { return (++draws == 1) ? 0u : 99u; };
    NormalAttackResult result{};
    // Base draw occurs before the physical hit roll, even on a miss.
    if (!ResolveCocoonPhysicalSkill(input, CocoonPhysicalSkill::FatalBlow, 60, draw, result) || draws != 2 || result.hpLoss ||
        result.nextAction != 3400) return false;
    input.forcedHit = true;
    draws = 0;
    if (!ResolveCocoonPhysicalSkill(input, CocoonPhysicalSkill::FatalBlow, 60, draw, result) ||
        draws != 2 || result.hpLoss != 136 || result.fatal) return false;
    input.nextAction = 2700;
    draws = 0;
    if (!ResolveCocoonPhysicalSkill(input, CocoonPhysicalSkill::FatalBlow, 60, draw, result) ||
        draws != 2 || result.hpLoss != 64) return false;
    input.targetHp = 25;
    input.fatalChance = 100;
    draws = 0;
    return ResolveCocoonPhysicalSkill(input, CocoonPhysicalSkill::FatalBlow, 60, draw, result) &&
        draws == 2 && result.hpLoss == 25 && result.fatal;
}

bool TestCocoonShadowFang()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    std::uint8_t bytes[]{71, 1, 0x78, 0x56, 0x34, 0x12, 0xe0, 10, 0xfb};
    for (auto& byte : bytes) byte = CClientHandshake::EncodeByte(7, byte);
    ShadowFangRequest request{};
    if (DecodeShadowFangRequest(7, bytes, sizeof bytes - 1, request) ||
        !DecodeShadowFangRequest(7, bytes, sizeof bytes, request) ||
        request.targetKind != 1 || request.targetId != 0x12345678 || request.delta.x != -32 ||
        request.delta.y != 10 || request.delta.z != -5) return false;

    Monster monster{};
    if (monster.AttachShadowFangMarker(1000, false) != MonsterEffectChange::Added || monster.MagicState() != 0x800000 ||
        monster.AttachShadowFangMarker(1000, true) != MonsterEffectChange::Added || monster.MagicState() != 0x1800000 ||
        monster.ExpireShadowFangMarker(10999, true) || !monster.ExpireShadowFangMarker(11000, true) ||
        monster.MagicState() != 0x800000 || !monster.ExpireShadowFangMarker(11000, false) ||
        monster.MagicState() != 0) return false;

    return monster.AttachShadowFangMarker(11000, false) == MonsterEffectChange::Reactivated &&
        !monster.ExpireShadowFangMarker(18499, false) && monster.ExpireShadowFangMarker(18500, false);
}

bool TestCocoonTempest()
{
    using namespace mainsvrt;
    NormalAttackInput input{2000, 0, 1500, 40, 40, 0, 0, 6, 6, 0, 0, 400};
    unsigned draws = 0;
    const auto draw = [&] { ++draws; return 99u; };
    NormalAttackResult result{};
    if (!ResolveCocoonTempest(input, 1, 0, draw, result) || result.hpLoss != 4 || draws != 1) return false;
    input.nextAction = 2750;
    if (!ResolveCocoonTempest(input, 9, 25, draw, result) || result.hpLoss != 4 || draws != 2) return false;
    if (!ResolveCocoonTempest(input, 9, 100, draw, result) || result.hpLoss || draws != 2) return false;

    Monster monster{};
    if (monster.AttachMovementSlow(1000, 8000, -50) != MonsterEffectChange::Added ||
        monster.MagicState() != 2 || monster.MovementInterval(1000) != 1500 ||
        monster.AttachTempestMarker(1000) != MonsterEffectChange::Added || monster.MagicState() != 0x400002 ||
        monster.TempestMarkerExpired(8999) || !monster.TempestMarkerExpired(9000) ||
        monster.IceSlowExpired(8999) || !monster.IceSlowExpired(9000)) return false;
    if (monster.AttachTempestMarker(2000) != MonsterEffectChange::Refreshed ||
        !monster.TempestMarkerExpired(8000) || monster.IceSlowExpired(8000)) return false;
    monster.tempestMarkerActive = false;
    return monster.MagicState() == 2 && monster.MovementInterval(1000) == 1500;
}

bool TestCocoonLightning()
{
    using namespace mainsvrt;
    NormalAttackInput input{2000, 0, 1500, 40, 40, 0, 0, 6, 6, 0, 0, 400};
    unsigned draws = 0;
    const auto draw = [&] { ++draws; return 99u; };
    NormalAttackResult result{};
    if (!ResolveCocoonLightningBlast(input, 1, 0, draw, result) || result.hpLoss != 9 ||
        result.nextAction != 3500 || result.fatal || draws != 1) return false;
    input.nextAction = 2750;
    input.maximumAttack = 7;
    // Draw99 selects 7. Power 7+1+12 = 20, 20% resist then half interval.
    if (!ResolveCocoonLightningBlast(input, 6, 20, draw, result) || result.hpLoss != 8 || draws != 3) return false;
    input.forcedFatal = true;
    input.targetHp = 10;
    if (!ResolveCocoonLightningBlast(input, 6, 20, draw, result) || result.hpLoss != 10 ||
        !result.fatal || draws != 5) return false;
    input.interval = 0;
    return !ResolveCocoonLightningBlast(input, 6, 20, draw, result) && draws == 5;
}

bool TestDexterityAndCritical()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    using namespace client_to_main::cocoon_transform;
    StateMarkers markers;
    const auto critical = StateMarkerType::CocoonSureCritical;
    if (!markers.AttachGroupTwoBuff(StateMarkerType::CocoonFury, 9000, 0) ||
        !markers.AttachGroupTwoBuff(critical, 15000, 0) || markers.At(0).type != critical ||
        markers.AttachGroupTwoBuff(critical, 20000, 0) || markers.Find(critical)->remainingSeconds != 15000) return false;
    markers.Remove(critical);
    if (!markers.Find(StateMarkerType::CocoonFury) || markers.Find(critical)) return false;
    const auto support = EncodeSupportSkillResult(sureCriticalSkill, 17, 17, 0);
    if (support[2] != 63 || support[3] != 72 || support[13] != 0) return false;

    CharacterProfile caster;
    caster.properties.strength = 60;
    caster.properties.dexterity = 30;
    caster.magicState = cocoonFuryMagicMask | cocoonSureCriticalMagicMask;
    caster.cocoonPhysicalDeadlines[0] = 2800;
    caster.cocoonPhysicalDeadlines[1] = 2900;
    NormalAttackInput input{2000, caster.cocoonPhysicalDeadlines[2], 1400, 40, 40, 0, 1000, 50, 51, 0, 0, 500};
    input.forcedHit = (caster.magicState & cocoonFuryMagicMask) != 0;
    input.forcedFatal = (caster.magicState & cocoonSureCriticalMagicMask) != 0;
    unsigned draws = 0;
    const auto draw = [&] { return ++draws == 1 ? 0u : 99u; };
    NormalAttackResult result{};
    if (!ResolveCocoonPhysicalSkill(input, CocoonPhysicalSkill::FatalBlow, caster.properties.dexterity,
                                    draw, result) || !result.fatal || result.hpLoss != 180 || draws != 2) return false;
    caster.cocoonPhysicalDeadlines[2] = result.nextAction;
    const auto packet = EncodeSkillAttackResult(dexterityStrikeSkill, 1, 2, 0,
        static_cast<std::uint16_t>(result.hpLoss), 0, main_to_client::AttackResultFlag::Fatal);
    return packet[3] == 70 && packet[14] == 180 && caster.cocoonPhysicalDeadlines[0] == 2800 &&
        caster.cocoonPhysicalDeadlines[1] == 2900 && caster.cocoonPhysicalDeadlines[2] == 3400;
}

bool TestDemolition()
{
    using namespace mainsvrt;
    constexpr auto skill = CocoonPhysicalSkill::Demolition;
    NormalAttackInput input{2000, 0, 16200, 40, 37, 0, 1000, 56, 57, 0, 0, 400};
    unsigned draws = 0;
    unsigned secondDraw = 99;
    const auto draw = [&] {
        ++draws;
        return draws == 1 ? 0u : draws == 2 ? secondDraw : 99u;
    };
    NormalAttackResult result{};
    if (!ResolveCocoonPhysicalSkill(input, skill, 60, draw, result) || draws != 2 || result.hpLoss ||
        result.accuracyHit || result.controlHit || result.nextAction != 18200) return false;

    input.forcedHit = true;
    secondDraw = 94;
    draws = 0;
    if (!ResolveCocoonPhysicalSkill(input, skill, 60, draw, result) || draws != 3 || result.hpLoss != 137 ||
        !result.accuracyHit || !result.controlHit || result.fatal) return false;
    secondDraw = 95;
    draws = 0;
    if (!ResolveCocoonPhysicalSkill(input, skill, 60, draw, result) || draws != 3 || result.hpLoss != 137 ||
        !result.accuracyHit || result.controlHit || result.fatal) return false;

    input.defense = 200;
    secondDraw = 94;
    draws = 0;
    return ResolveCocoonPhysicalSkill(input, skill, 60, draw, result) && draws == 2 && !result.hpLoss &&
        result.accuracyHit && result.controlHit && !result.fatal;
}

bool TestGrowth()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    using Source = CocoonGrowthSource;

    const auto prior = PlanCocoonGrowth(178, 1234, 31, 40, Source::Recovery);
    if (prior.publish || prior.recoveryVisits != 179 || prior.experience != 1234 || prior.grade != 31) return false;
    const auto due = PlanCocoonGrowth(prior.recoveryVisits, prior.experience, prior.grade, 40, Source::Recovery);
    if (!due.publish || due.recoveryVisits != 0 || due.experience != 1244 || due.grade != 31) return false;
    const auto capped = PlanCocoonGrowth(179, 468475, 31, 31, Source::Recovery);
    if (capped.publish || capped.recoveryVisits != 0 || capped.experience != 468475 || capped.grade != 31) return false;

    const auto grown = PlanCocoonGrowth(7, 468477, 31, 40, Source::MonsterDefeat);
    if (!grown.publish || grown.recoveryVisits != 7 || grown.experience != 0 || grown.grade != 32 ||
        PlanCocoonGrowth(7, 10, 1, 20, Source::MonsterDefeat).experience != 11 ||
        PlanCocoonGrowth(7, 10, 1, 21, Source::MonsterDefeat).experience != 12 ||
        PlanCocoonGrowth(7, 0xffffffffu, 31, 40, Source::MonsterDefeat).experience != 2 ||
        PlanCocoonGrowth(7, 100, 100, 100, Source::MonsterDefeat).recoveryVisits != 0 ||
        PlanCocoonGrowth(7, 2000000, 31, 40, Source::MonsterDefeat).grade != 32) return false;

    InventoryItem item{};
    item.id = 0x12345678;
    item.index = 60190;
    item.info = 33;
    item.cocoon = {true, grown.grade, grown.experience, grown.recoveryVisits};
    const auto client = EncodeCocoonGrowth(item);
    const auto updated = EncodeCocoonProgress(0xaabbccdd, item, main_to_db::CocoonProgressMode::GradeChanged);
    return client == std::array<std::uint8_t, 29>{{29, 0, 92, 0x78, 0x56, 0x34, 0x12, 0x1e, 0xeb, 0, 33,
                0, 0, 0, 0, 0, 0, 0, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}} &&
        updated == std::array<std::uint8_t, 17>{{17, 0, 20, 0x78, 0x56, 0x34, 0x12, 0xdd, 0xcc, 0xbb, 0xaa,
                0, 0, 0, 0, 32, 1}} &&
        EncodeCocoonProgress(0xaabbccdd, item).back() == 0;
}

bool TestSpecies()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    const auto wear = CocoonWearModifiers(31, 6);
    const auto form = CocoonActivationModifiers(3, 6);
    if (IsCocoonSpecies(-1) || IsCocoonSpecies(9) ||
        wear[0].property != ItemModifierProperty::Health || wear[0].first != 6 ||
        wear[1].property != ItemModifierProperty::Intelligence || wear[1].first != 16 ||
        wear[2].property != ItemModifierProperty::Dexterity || wear[2].first != 8 ||
        form.count != 4 || form.modifiers[0].first != 20 || form.modifiers[1].first != 27 ||
        form.modifiers[1].second != 18 || form.modifiers[2].first != 1 || form.modifiers[3].first != 4) return false;
    const auto speciesEight = CocoonWearModifiers(31, 8);
    if (speciesEight[2].property != ItemModifierProperty::Wisdom || speciesEight[2].first != 6) return false;

    CItemDefinitions definitions;
    if (!definitions.RegisterCocoon(60190, 1u << 1, 6, 0, 0)) return false;
    std::array<std::uint8_t, 27> data{{1, 0x1e, 0xeb, 1}};
    data[8] = 1;
    data[16] = 31;
    const auto* cursor = data.data();
    std::vector<InventoryItem> inventory;
    if (!DecodeCharacterInventory(cursor, data.data() + data.size(), definitions, 1, inventory) ||
        cursor != data.data() + data.size() || inventory.size() != 1 || inventory[0].cocoon.species != 6 ||
        inventory[0].cocoon.grade != 31 || inventory[0].info != 33) return false;

    CharacterProfile profile;
    profile.name = "Species";
    profile.cocoonSpecies = inventory[0].cocoon.species;
    const auto worn = EncodePlayerCreate(5, profile, PlayerCreateAudience::Nearby, 0);
    profile.cocoonTier = 3;
    const auto active = EncodePlayerCreate(5, profile, PlayerCreateAudience::Nearby, 0);
    return worn.size && active.size == worn.size && worn.bytes[worn.size - 5] == 0x60 &&
        active.bytes[active.size - 5] == 0x63 &&
        EncodeCocoonTransformAction(5, main_to_client::cocoon_transform::Action::Activate,
            CocoonAppearance(profile.cocoonSpecies, profile.cocoonTier)).back() == 0x63;
}

} // namespace

bool RunCocoonFormTests()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    if (CocoonGradeAllowsTier(10, 1) || !CocoonGradeAllowsTier(11, 1) ||
        CocoonGradeAllowsTier(20, 2) || !CocoonGradeAllowsTier(21, 2) ||
        CocoonGradeAllowsTier(30, 3) || !CocoonGradeAllowsTier(31, 3) ||
        CocoonGradeAllowsTier(100, 4) || HasCocoonRage(34279, 1) || !HasCocoonRage(34280, 1) ||
        !HasCocoonRage(137140, 2) || !HasCocoonRage(308571, 3) || HasCocoonRage(0xffffffffu, 1)) return false;

    const auto wear = CocoonWearModifiers(31);
    if (wear[0].property != ItemModifierProperty::Strength || wear[0].first != 16 ||
        wear[1].property != ItemModifierProperty::Health || wear[1].first != 8 ||
        wear[2].property != ItemModifierProperty::Dexterity || wear[2].first != 6) return false;
    const auto form = CocoonActivationModifiers(3);
    if (CocoonActivationModifiers(0).count || CocoonActivationModifiers(4).count ||
        CocoonActivationModifiers(1).count != 1 || CocoonActivationModifiers(2).count != 2 ||
        form.count != 4 || form.modifiers[0].property != ItemModifierProperty::MovementSpeed ||
        form.modifiers[0].first != 30 || form.modifiers[0].absoluteSelector ||
        form.modifiers[1].property != ItemModifierProperty::Defense || form.modifiers[1].first != 36 ||
        form.modifiers[1].second != 45 || !form.modifiers[1].absoluteSelector ||
        form.modifiers[2].property != ItemModifierProperty::PhysicalAttack || form.modifiers[2].first != 4 ||
        form.modifiers[3].property != ItemModifierProperty::MagicAttack || form.modifiers[3].first != 1) return false;

    using RageAction = CocoonRageVisit::Action;
    const auto tick = PlanCocoonRageVisit(1, 34280, 100, 100);
    const auto emptied = PlanCocoonRageVisit(2, 761, 100, 100);
    if (PlanCocoonRageVisit(2, 617142, 100, 99).action != RageAction::Quiet ||
        tick.action != RageAction::Drain || tick.rage != 33923 || tick.nextDeadline != 5100 ||
        emptied.action != RageAction::Drain || emptied.rage || emptied.nextDeadline != 60100 ||
        PlanCocoonRageVisit(2, 0, 60100, 60099).action != RageAction::Quiet ||
        PlanCocoonRageVisit(2, 0, 60100, 60100).action != RageAction::Exit ||
        PlanCocoonRageVisit(3, 1234, 10, 10).rage != 377 ||
        PlanCocoonRageVisit(3, 1234, 0xfffffff0u, 10).action != RageAction::Quiet ||
        PlanCocoonRageVisit(3, 1234, 0, 0xfffffff0u).nextDeadline != 4984) return false;

    using Mode = client_to_main::cocoon_transform::Mode;
    using Action = main_to_client::cocoon_transform::Action;
    using Refusal = main_to_client::cocoon_transform::Refusal;
    CocoonTransformRequest request{};
    const std::uint8_t wire[]{CClientHandshake::EncodeByte(7, 2), CClientHandshake::EncodeByte(7, 255)};
    if (DecodeCocoonTransformRequest(7, wire, 1, request) ||
        !DecodeCocoonTransformRequest(7, wire, sizeof wire, request) || request.mode != Mode::Exit || request.tier != 255 ||
        EncodeCocoonTransformAction(0x12345678, Action::Activate, 3) !=
            std::array<std::uint8_t, 9>{{9, 0, 61, 0x78, 0x56, 0x34, 0x12, 13, 3}} ||
        EncodeCocoonTransformRefusal(Refusal::InsufficientRage) != std::array<std::uint8_t, 4>{{4, 0, 67, 66}}) return false;

    CharacterProfile profile;
    profile.name = "Cocoon";
    profile.cocoonTier = 3;
    profile.generalState = character_state::transformed;
    const auto scene = EncodePlayerCreate(5, profile, PlayerCreateAudience::Nearby, 0);
    return scene.size && scene.bytes[scene.size - 5] == 3 && TestFury() && TestFatalBlow() && TestCocoonLightning() && TestCocoonTempest() && TestCocoonShadowFang() && TestDexterityAndCritical() && TestDemolition() &&
        TestGrowth() && TestSpecies();
}
