#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/Monster.h"

#include <cstddef>
#include <initializer_list>

namespace {

bool CheckSkill(mainsvrt::NormalAttackInput input, mainsvrt::PhysicalSkill skill, std::uint8_t rank,
                 std::initializer_list<std::uint32_t> dice, std::uint32_t loss, bool fatal = false)
{
    std::size_t used = 0;
    const auto draw = [&] {
        const auto index = used++;
        return index < dice.size() ? dice.begin()[index] : 0u;
    };
    mainsvrt::NormalAttackResult result{};
    return mainsvrt::ResolvePhysicalSkillAttack(input, skill, rank, draw, result) &&
        result.nextAction == input.now + input.interval && result.hpLoss == loss && result.fatal == fatal &&
        used == dice.size();
}

bool CheckWildBuffModifiers()
{
    using namespace mainsvrt;
    using protocol::StateMarkerType;
    protocol::StateMarkers markers;
    if (!markers.AttachGroupTwoBuff(StateMarkerType::WildAccuracy, 900100, 3) ||
        !markers.AttachGroupTwoBuff(StateMarkerType::WildStrength, 900200, 5) ||
        markers.AttachGroupTwoBuff(StateMarkerType::WildAccuracy, 900300, 10) ||
        markers.At(0).type != StateMarkerType::WildStrength || markers.At(1).remainingSeconds != 900100) return false;

    PlayerModifierState modifiers;
    const auto hit = modifiers.Hit();
    const auto minimum = modifiers.MinimumPhysicalAttack();
    const auto maximum = modifiers.MaximumPhysicalAttack();
    const ItemModifier accuracy{ItemModifierProperty::Hit, 3, 0, 1};
    const ItemModifier strength{ItemModifierProperty::MinimumPhysicalAttack, 5, 0, 1};
    const auto accuracyResult = modifiers.Modify(accuracy, true);
    const auto strengthResult = modifiers.Modify(strength, true);
    if (!accuracyResult.hasNotice || accuracyResult.notice.values[0] != hit + 3 ||
        !strengthResult.hasNotice || strengthResult.notice.values[0] != minimum + 5 ||
        modifiers.MaximumPhysicalAttack() != maximum) return false;

    if (modifiers.Modify(accuracy, false).notice.values[0] != hit ||
        modifiers.Modify(strength, false).notice.values[0] != minimum) return false;
    // Fatal Chance rank2 contributes percent31=7 and absolute hit2; duplicate
    // casts keep the original deadline and magnitude.
    if (!markers.AttachGroupTwoBuff(StateMarkerType::ArcherFatalChance, 900400, 2) ||
        markers.AttachGroupTwoBuff(StateMarkerType::ArcherFatalChance, 900500, 3) ||
        markers.Find(StateMarkerType::ArcherFatalChance)->remainingSeconds != 900400) return false;
    const ItemModifier fatalChance{ItemModifierProperty::Internal31, 7, 0, 0};
    const ItemModifier fatalHit{ItemModifierProperty::Hit, 2, 0, 1};
    modifiers.Modify(fatalChance, true);
    if (modifiers.percentInternal31 != 7 || modifiers.Modify(fatalHit, true).notice.values[0] != hit + 2)
        return false;
    modifiers.Modify(fatalChance, false);
    if (modifiers.percentInternal31 != 0 || modifiers.Modify(fatalHit, false).notice.values[0] != hit) return false;
    NormalAttackInput attack{1000,0,1000,1,1,16,0,20,20,0,0,100};
    attack.fatalChance=7;
    std::size_t draws=0;
    const auto roll=[&] { return draws++ == 0 ? 0u : 6u; }; //hit and fatal roll7
    NormalAttackResult outcome{};
    if (!ResolveNormalAttack(attack,roll,outcome) || !outcome.fatal || outcome.hpLoss!=30 || draws!=2) return false;
    draws=0;
    return ResolvePlayerNormalAttack(attack,2,roll,outcome) && outcome.fatal && outcome.hpLoss==25 && draws==2;
}

bool CheckEnchantWeapon()
{
    using namespace mainsvrt;
    protocol::StateMarkers markers;
    using Marker = protocol::StateMarkerType;
    if (!markers.AttachGroupTwoBuff(Marker::EnchantWeapon, 901000, 24) ||
        markers.AttachGroupTwoBuff(Marker::EnchantWeapon, 902000, 32) ||
        markers.Find(Marker::EnchantWeapon)->remainingSeconds != 901000 ||
        markers.Find(Marker::EnchantWeapon)->magnitude != 24) return false;
    PlayerModifierState modifiers;
    const auto minPhysical = modifiers.MinimumPhysicalAttack();
    const auto maxPhysical = modifiers.MaximumPhysicalAttack();
    const auto minMagic = modifiers.MinimumMagicAttack();
    const auto maxMagic = modifiers.MaximumMagicAttack();
    const ItemModifier physical{ItemModifierProperty::PhysicalAttack, 24, 24, 1};
    const ItemModifier magic{ItemModifierProperty::MagicAttack, 24, 24, 1};
    modifiers.Modify(physical, true);
    modifiers.Modify(magic, true);
    if (modifiers.MinimumPhysicalAttack() != minPhysical + 24 || modifiers.MaximumPhysicalAttack() != maxPhysical + 24 ||
        modifiers.MinimumMagicAttack() != minMagic + 24 || modifiers.MaximumMagicAttack() != maxMagic + 24) return false;
    modifiers.Modify(physical, false);
    modifiers.Modify(magic, false);
    return modifiers.MinimumPhysicalAttack() == minPhysical && modifiers.MaximumPhysicalAttack() == maxPhysical &&
        modifiers.MinimumMagicAttack() == minMagic && modifiers.MaximumMagicAttack() == maxMagic;
}

bool CheckStunArrow()
{
    using namespace mainsvrt;
    PhysicalSkill skill{};
    if (!FindPhysicalSkill(2, archer_skill::stunArrow, skill) || skill != PhysicalSkill::StunArrow ||
        FindPhysicalSkill(1, archer_skill::stunArrow, skill) || PhysicalSkillHitBonus(skill, 2) != 4 ||
        PhysicalSkillContributionPercent(skill) != 50 || StunArrowDurationMs(1) != 1000 ||
        StunArrowDurationMs(2) != 2000 || StunArrowDurationMs(5) != 3000) return false;

    const NormalAttackInput input{1000, 0, 2900, 25, 25, 1000, 0, 120, 122, 0, 0, 549};
    const ArcherShotStats shot{2, 5};
    const std::uint32_t dice[]{1, 0, 99};
    std::size_t used = 0;
    const auto draw = [&] { return dice[used++ % 3]; };
    NormalAttackResult result{};
    if (!ResolvePhysicalSkillAttack(input, skill, 1, draw, result, &shot) ||
        !result.accuracyHit || result.hpLoss != 191 || result.nextAction != 3900 || result.fatal || used != 3) return false;
    used = 0;
    if (!ResolvePlayerStunArrow(input, 1, draw, result, &shot) ||
        !result.accuracyHit || result.hpLoss != 191 || result.fatal || used != 3) return false;
    used = 0;
    if (!ResolvePlayerStunArrow(input, 1, draw, result, nullptr) ||
        !result.accuracyHit || result.hpLoss || used != 2) return false;
    used = 0;
    const ArcherShotStats cappedShot{2, 10000};
    if (!ResolvePhysicalSkillAttack(input, skill, 1, draw, result, &cappedShot) ||
        !result.accuracyHit || result.hpLoss != 473 || used != 3) return false;
    used = 0;
    if (!ResolvePhysicalSkillAttack(input, skill, 1, draw, result) ||
        !result.accuracyHit || result.hpLoss || used != 2) return false;
    used = 0;
    const auto miss = [&] { return used++ ? 99u : 1u; };
    if (!ResolvePhysicalSkillAttack(input, skill, 1, miss, result, &shot) ||
        result.accuracyHit || result.hpLoss || used != 2) return false;

    if (!RollSkillControlEffect(25, 25, [] { return 88u; }) ||
        RollSkillControlEffect(25, 25, [] { return 89u; }) ||
        !RollSkillControlEffect(1, 25, [] { return 2u; }) ||
        RollSkillControlEffect(1, 25, [] { return 3u; }) ||
        !RollSkillControlEffect(25, 24, [] { return 90u; }) ||
        !RollSkillControlEffect(25, 1, [] { return 94u; }) ||
        RollSkillControlEffect(25, 1, [] { return 95u; })) return false;

    Monster monster{};
    monster.chasePath.push_back({});
    monster.nextChasePoint = 1;
    if (monster.AttachStun(1000, 3000) != MonsterEffectChange::Added ||
        monster.stunDeadline != 4000 || monster.nextAction != 4000 || monster.nextMovement != 4000 ||
        !monster.chasePath.empty() || monster.nextChasePoint || monster.MagicState() != 0x100u) return false;
    if (monster.AttachIceSlow(1000, 1) != MonsterEffectChange::Added || monster.MagicState() != 0x102u) return false;
    const std::uint32_t deadlines[]{3250, 2500, 1750, 1300, 1150};
    for (const auto deadline : deadlines) {
        if (monster.AttachStun(1000, 3000) != MonsterEffectChange::Refreshed ||
            monster.stunDeadline != deadline || monster.nextMovement != deadline || monster.nextAction != deadline) return false;
    }
    if (monster.StunExpired(1149) || !monster.StunExpired(1150) ||
        monster.AttachStun(601149, 3000) != MonsterEffectChange::Rejected || monster.stunRefreshes != 5) return false;
    monster.stunActive = false;
    if (monster.MagicState() != 2u || monster.AttachStun(601150, 3000) != MonsterEffectChange::Reactivated ||
        monster.stunRefreshes || monster.stunDeadline != 604150) return false;
    Monster frozen{};
    frozen.nextAction = 333;
    if (frozen.AttachFreeze(1000, 8000) != MonsterEffectChange::Added || frozen.freezeDeadline != 9000 ||
        frozen.nextMovement != 9000 || frozen.nextAction != 333 || frozen.MagicState() != 0x200u ||
        frozen.FreezeExpired(8999) || !frozen.FreezeExpired(9000)) return false;
    if (frozen.AttachStun(1000, 3000) != MonsterEffectChange::Added || frozen.MagicState() != 0x300u ||
        frozen.AttachFreeze(2000, 8000) != MonsterEffectChange::Refreshed || frozen.freezeDeadline != 8000) return false;
    CharacterProfile frozenPlayer{};
    if (!frozenPlayer.AttachFreeze(1000, 8000) || frozenPlayer.magicState != 0x200u ||
        frozenPlayer.ExpireFreeze(8999) || !frozenPlayer.ExpireFreeze(9000) || frozenPlayer.magicState != 0) return false;
    Monster wrap{};
    return wrap.AttachStun(0xfffffff0u, 1000) == MonsterEffectChange::Added &&
        !wrap.StunExpired(983) && wrap.StunExpired(984);
}

bool CheckPlayerIceSlow()
{
    using namespace mainsvrt;
    CharacterProfile player{};
    using Change = CharacterProfile::IceSlowChange;
    if (player.AttachIceSlow(1000, 0) != Change::Rejected ||
        player.AttachIceSlow(1000, 6) != Change::Rejected ||
        player.AttachIceSlow(1000, 1) != Change::Added || player.iceSlowMagnitude != -20 ||
        player.iceSlowDeadline != 4000 || player.IceSlowExpired(3999)) return false;
    if (player.AttachIceSlow(2000, 2) != Change::Refreshed || player.iceSlowMagnitude != -40 ||
        player.iceSlowDeadline != 5000 || !player.IceSlowExpired(5000)) return false;
    player.iceSlowActive = false;
    return player.AttachIceSlow(5001, 1) == Change::Reactivated &&
        player.iceSlowDeadline == 6501 && player.iceSlowMagnitude == -20;
}

bool CheckKnightEdge()
{
    using namespace mainsvrt;
    PhysicalSkill skill{};
    if (!FindPhysicalSkill(0, knight_skill::edge, skill) || skill != PhysicalSkill::KnightEdge ||
        PhysicalSkillHitBonus(skill, 2) != 11 || PhysicalSkillContributionPercent(skill) != 100 ||
        TranscendentalInterval(1000, 4100, 1) != 5000 || TranscendentalInterval(1000, 4100, 3) != 4900) return false;

    NormalAttackInput input{1000, 0, 5000, 25, 25, 0, 0, 120, 122, 0, 0, 549};
    input.fatalChance = 1;
    std::uint32_t dice[]{1, 61, 88, 0};
    std::size_t used = 0;
    const auto draw = [&] { return dice[used++ % 4]; };
    NormalAttackResult result{};
    if (!ResolvePhysicalSkillAttack(input, skill, 2, draw, result) || !result.accuracyHit ||
        !result.controlHit || !result.fatal || result.hpLoss != 286 || result.nextAction != 6000 || used != 4) return false;

    used = 0;
    input.fatalChance = 0;
    input.nextAction = 3500;
    dice[2] = 89;
    if (!ResolvePhysicalSkillAttack(input, skill, 2, draw, result) || !result.accuracyHit ||
        result.controlHit || result.fatal || result.hpLoss != 95 || used != 4) return false;

    used = 0;
    input.defense = 250;
    dice[2] = 88;
    if (!ResolvePhysicalSkillAttack(input, skill, 2, draw, result) || !result.controlHit ||
        result.hpLoss || used != 3) return false;

    used = 0;
    dice[1] = 62;
    return ResolvePhysicalSkillAttack(input, skill, 2, draw, result) && !result.accuracyHit &&
        !result.controlHit && !result.hpLoss && used == 2;
}

bool CheckFatalWound()
{
    using namespace mainsvrt;
    PhysicalSkill skill{};
    if (FindPhysicalSkill(2, knight_skill::fatalWound, skill) ||
        !FindPhysicalSkill(0, knight_skill::fatalWound, skill) || skill != PhysicalSkill::FatalWound ||
        PhysicalSkillHitBonus(skill, 2) != 4 || PhysicalSkillContributionPercent(skill) != 100 ||
        MonsterContribution(249, PhysicalSkillContributionPercent(skill)) != 498) return false;

    NormalAttackInput input{1000, 0, 1200, 25, 25, 0, 0, 120, 122, 0, 0, 549};
    if (!CheckSkill(input, skill, 2, {0, 0, 53, 99}, 248) ||
        !CheckSkill(input, skill, 2, {2, 2, 53, 99}, 252) ||
        !CheckSkill(input, skill, 2, {2, 2, 54}, 0) ||
        !CheckSkill(input, skill, 0, {1, 0, 99}, 201)) return false;
    input.nextAction = 1600;
    if (!CheckSkill(input, skill, 2, {2, 2, 0, 99}, 126)) return false;
    input.fatalChance = 1;
    input.nextAction = 0;
    if (!CheckSkill(input, skill, 2, {0, 0, 0, 0}, 372, true)) return false;

    input.minimumAttack = input.maximumAttack = 0;
    input.defense = 2;
    input.absorption = 15;
    std::uint32_t dice[]{2, 0, 99};
    std::size_t used = 0;
    const auto draw = [&] { return dice[used++ % 3]; };
    NormalAttackResult result{};
    if (!ResolvePlayerFatalWound(input, 2, draw, result) ||
        result.hpLoss != 141 || result.nextAction != 2200 || result.fatal || used != 3) return false;
    used = 0;
    dice[2] = 0;
    return ResolvePlayerFatalWound(input, 2, draw, result) && result.hpLoss == 176 && result.fatal && used == 3;
}

} // namespace

bool RunPhysicalSkillTests()
{
    using mainsvrt::PhysicalSkill;
    mainsvrt::NormalAttackInput hit{1000, 0, 1000, 25, 25, 1000, 0, 121, 121, 0, 0, 549};
    PhysicalSkill upperSmash{};
    if (!mainsvrt::FindPhysicalSkill(0, mainsvrt::knight_skill::upperSmash, upperSmash) ||
        upperSmash != PhysicalSkill::UpperSmash || mainsvrt::UpperSmashAttack(121,1)!=287 ||
        mainsvrt::UpperSmashAttack(121,2)!=302 || mainsvrt::PhysicalSkillHitBonus(upperSmash,1)!=10 ||
        !CheckSkill(hit, upperSmash, 1, {0,99}, 287)) return false;
    mainsvrt::protocol::StateMarkers reinforceMarkers;
    using Marker = mainsvrt::protocol::StateMarkerType;
    if (!reinforceMarkers.AttachGroupTwoBuff(Marker::ReinforceDefense, 1201000, 1) ||
        reinforceMarkers.AttachGroupTwoBuff(Marker::ReinforceDefense, 1202000, 2) ||
        reinforceMarkers.Find(Marker::ReinforceDefense)->magnitude != 1) return false;
    mainsvrt::PlayerModifierState reinforceModifiers;
    const mainsvrt::ItemModifier reinforce{mainsvrt::ItemModifierProperty::Defense, 21, 17, 0};
    reinforceModifiers.Modify(reinforce, true);
    if (reinforceModifiers.percentCombat.defense[0] != 21 || reinforceModifiers.percentCombat.defense[1] != 17) return false;
    reinforceModifiers.Modify(reinforce, false);
    if (reinforceModifiers.percentCombat.defense[0] || reinforceModifiers.percentCombat.defense[1]) return false;
    mainsvrt::protocol::StateMarkers auraMarkers;
    if (!auraMarkers.AttachGroupTwoBuff(Marker::AuraDefense, 601000, 1) ||
        auraMarkers.AttachGroupTwoBuff(Marker::AuraDefense, 602000, 2) ||
        auraMarkers.Find(Marker::AuraDefense)->remainingSeconds != 601000) return false;
    mainsvrt::PlayerModifierState auraModifiers;
    const mainsvrt::ItemModifier aura{mainsvrt::ItemModifierProperty::Defense,35,25,1};
    auraModifiers.Modify(aura,true);
    if (auraModifiers.Defense(0)!=35 || auraModifiers.Defense(1)!=25) return false;
    auraModifiers.Modify(aura,false);
    if (auraModifiers.Defense(0) || auraModifiers.Defense(1)) return false;
    mainsvrt::protocol::StateMarkers resilienceMarkers;
    if (!resilienceMarkers.AttachGroupTwoBuff(Marker::ShieldResilience, 16000, 350) ||
        resilienceMarkers.AttachGroupTwoBuff(Marker::ShieldResilience, 17000, 350) ||
        resilienceMarkers.Find(Marker::ShieldResilience)->remainingSeconds != 16000) return false;
    mainsvrt::PlayerModifierState resilienceModifiers;
    const mainsvrt::ItemModifier resilience{mainsvrt::ItemModifierProperty::Defense,350,300,1};
    resilienceModifiers.Modify(resilience,true);
    if (resilienceModifiers.Defense(0)!=350 || resilienceModifiers.Defense(1)!=300) return false;
    resilienceModifiers.Modify(resilience,false);
    if (resilienceModifiers.Defense(0) || resilienceModifiers.Defense(1)) return false;
    mainsvrt::protocol::StateMarkers berserkMarkers;
    if (!berserkMarkers.AttachGroupTwoBuff(Marker::Berserk, 61000, 1) ||
        berserkMarkers.AttachGroupTwoBuff(Marker::Berserk, 62000, 2) ||
        berserkMarkers.Find(Marker::Berserk)->remainingSeconds != 61000) return false;
    mainsvrt::PlayerModifierState berserkModifiers;
    const mainsvrt::ItemModifier berserkAttack{mainsvrt::ItemModifierProperty::PhysicalAttack, 11, 11, 0};
    const mainsvrt::ItemModifier berserkDefense{mainsvrt::ItemModifierProperty::Defense, -5, -5, 0};
    berserkModifiers.Modify(berserkAttack,true);berserkModifiers.Modify(berserkDefense,true);
    if (berserkModifiers.percentCombat.minimumPhysical!=11 || berserkModifiers.percentCombat.maximumPhysical!=11 ||
        berserkModifiers.percentCombat.defense[0]!=-5 || berserkModifiers.percentCombat.defense[1]!=-5) return false;
    berserkModifiers.Modify(berserkAttack,false);berserkModifiers.Modify(berserkDefense,false);
    if (berserkModifiers.percentCombat.minimumPhysical || berserkModifiers.percentCombat.maximumPhysical ||
        berserkModifiers.percentCombat.defense[0] || berserkModifiers.percentCombat.defense[1]) return false;
    mainsvrt::protocol::StateMarkers chantMarkers;
    if (!chantMarkers.Attach(Marker::ChantProtect, 0) || chantMarkers.Attach(Marker::ChantProtect, 0)) return false;
    if (!chantMarkers.Attach(Marker::ChantHealing, 4000) ||
        chantMarkers.Find(Marker::ChantHealing)->remainingSeconds != 4000) return false;
    chantMarkers.Remove(Marker::ChantProtect);
    if (chantMarkers.Find(Marker::ChantProtect) || !chantMarkers.Find(Marker::ChantHealing)) return false;
    chantMarkers.Remove(Marker::ChantHealing);
    if (!chantMarkers.Empty()) return false;
    if (!mainsvrt::protocol::IsChant(Marker::ChantLightning) ||
        !mainsvrt::protocol::IsChant(Marker::ChantIce) || !mainsvrt::protocol::IsChant(Marker::ChantFire)) return false;
    mainsvrt::PlayerModifierState elementalModifiers;
    const mainsvrt::ItemModifier lightning{mainsvrt::ItemModifierProperty::LightningResistance, 5, 0, 1};
    elementalModifiers.Modify(lightning, true);
    if (elementalModifiers.Resistance(2) != 5) return false;
    elementalModifiers.Modify(lightning, false);
    if (elementalModifiers.Resistance(2) != 0) return false;
    if (!mainsvrt::protocol::IsChant(Marker::ChantAccuracy) || !mainsvrt::protocol::IsChant(Marker::ChantBattle)) return false;
    const auto priorHit=elementalModifiers.Hit(), priorMax=elementalModifiers.MaximumPhysicalAttack();
    const mainsvrt::ItemModifier accuracyChant{mainsvrt::ItemModifierProperty::Hit, 10, 0, 1};
    const mainsvrt::ItemModifier battleChant{mainsvrt::ItemModifierProperty::MaximumPhysicalAttack, 50, 0, 1};
    elementalModifiers.Modify(accuracyChant,true);elementalModifiers.Modify(battleChant,true);
    if (elementalModifiers.Hit()!=priorHit+10 || elementalModifiers.MaximumPhysicalAttack()!=priorMax+50) return false;
    elementalModifiers.Modify(accuracyChant,false);elementalModifiers.Modify(battleChant,false);
    if (elementalModifiers.Hit()!=priorHit || elementalModifiers.MaximumPhysicalAttack()!=priorMax) return false;
    mainsvrt::PlayerModifierState chantModifiers;
    const mainsvrt::ItemModifier chant{mainsvrt::ItemModifierProperty::Defense, 16, 12, 0};
    chantModifiers.Modify(chant, true);
    if (chantModifiers.percentCombat.defense[0] != 16 || chantModifiers.percentCombat.defense[1] != 12) return false;
    chantModifiers.Modify(chant, false);
    if (chantModifiers.percentCombat.defense[0] || chantModifiers.percentCombat.defense[1]) return false;
    const auto vitality=mainsvrt::PlanKnightChangeVitality(213,100,2);
    if (vitality.threshold!=21 || vitality.heal!=400) return false;
    const auto sacrifice1=mainsvrt::PlanKnightSacrifice(271,1);
    const auto sacrifice2=mainsvrt::PlanKnightSacrifice(271,2);
    if (sacrifice1.cost!=27 || sacrifice1.heal!=20 || sacrifice2.cost!=40 || sacrifice2.heal!=40) return false;
    PhysicalSkill shieldAttack{};
    if (!mainsvrt::FindPhysicalSkill(0, mainsvrt::knight_skill::shieldAttack, shieldAttack) ||
        shieldAttack != PhysicalSkill::ShieldAttack || mainsvrt::ShieldAttackPower(121,1)!=205 ||
        mainsvrt::ShieldAttackPower(400,2)!=600 || mainsvrt::PhysicalSkillHitBonus(shieldAttack,1)!=0 ||
        !CheckSkill(hit, shieldAttack, 1, {0,0,99}, 205)) return false;
    PhysicalSkill infernal{};
    if (!mainsvrt::FindPhysicalSkill(0, mainsvrt::knight_skill::infernal, infernal) ||
        infernal != PhysicalSkill::Infernal || mainsvrt::InfernalAttack(121,1,1)!=273 ||
        mainsvrt::InfernalAttack(121,2,3)!=435 || mainsvrt::PhysicalSkillHitBonus(infernal,1)!=10) return false;
    std::size_t infernalDraws=0;
    const auto infernalDraw=[&] { return infernalDraws++ ? 99u : 0u; };
    mainsvrt::NormalAttackResult infernalResult{};
    if (!mainsvrt::ResolvePhysicalSkillAttack(hit,infernal,1,infernalDraw,infernalResult,nullptr,1) ||
        infernalResult.hpLoss!=273 || infernalDraws!=2) return false;
    PhysicalSkill negative{};
    if (!mainsvrt::FindPhysicalSkill(2, mainsvrt::archer_skill::negative, negative) ||
        negative != PhysicalSkill::Negative || mainsvrt::FindPhysicalSkill(1, mainsvrt::archer_skill::negative, negative) ||
        mainsvrt::PhysicalSkillHitBonus(PhysicalSkill::Negative, 2) != 0 ||
        mainsvrt::PhysicalSkillContributionPercent(PhysicalSkill::Negative, 2) != -12 ||
        mainsvrt::MonsterContribution(121, -12) != 107 ||
        !CheckSkill(hit, PhysicalSkill::Negative, 2, {0, 99}, 121)) return false;
    if (!CheckSkill(hit, PhysicalSkill::UpperSlash, 2, {0, 0, 99}, 221) ||
        !CheckSkill(hit, PhysicalSkill::UpperSlash, 2, {2, 94, 99}, 223) ||
        !CheckSkill(hit, PhysicalSkill::UpperSlash, 2, {1, 95}, 0) ||
        !CheckSkill(hit, PhysicalSkill::UpperSlash, 0, {0, 99}, 181) ||
        !CheckSkill(hit, PhysicalSkill::Thunder, 5, {0, 99}, 161)) return false;

    hit.minimumAttack = 120; hit.maximumAttack = 122;
    // Physical range draw precedes the UpperSlash bonus, hit and fatal draws.
    if (!CheckSkill(hit, PhysicalSkill::UpperSlash, 2, {2, 0, 0, 99}, 222)) return false;
    hit.minimumAttack = hit.maximumAttack = 121;
    hit.now = 1500; hit.nextAction = 2000;
    if (!CheckSkill(hit, PhysicalSkill::UpperSlash, 2, {0, 0, 99}, 110)) return false;
    hit.now = 1000;
    if (!CheckSkill(hit, PhysicalSkill::UpperSlash, 2, {0, 0}, 0)) return false;
    hit.nextAction = 0; hit.targetHp = 7;
    if (!CheckSkill(hit, PhysicalSkill::UpperSlash, 2, {0, 0, 99}, 7)) return false;

    // UpperSlash's hit bonus3 differs from Thunder's bonus1 at rank2.
    hit.targetHp = 549; hit.hit = 0;
    if (!CheckSkill(hit, PhysicalSkill::UpperSlash, 2, {0, 53, 99}, 221) ||
        !CheckSkill(hit, PhysicalSkill::UpperSlash, 2, {0, 54}, 0) ||
        !CheckSkill(hit, PhysicalSkill::Thunder, 2, {52}, 0)) return false;

    // Shot rolls physical power before hit; its dexterity bonus is capped independently.
    hit.hit = 1000;
    std::size_t shotDraws = 0;
    const auto shotDraw = [&shotDraws] { return shotDraws++ == 0 ? 0u : 99u; };
    mainsvrt::NormalAttackResult shot{};
    if (!mainsvrt::ResolveArcherShot(hit, 2, 40, shotDraw, shot) || shot.hpLoss != 241 || shotDraws != 2)
        return false;
    shotDraws = 0;
    if (!mainsvrt::ResolveArcherShot(hit, 2, 10000, shotDraw, shot) || shot.hpLoss != 461 || shotDraws != 2)
        return false;

    hit.hit = 0;
    hit.interval = mainsvrt::FlameArrowInterval(800, 0);
    if (hit.interval != 800 || mainsvrt::FlameArrowInterval(0, 0) != 1 ||
        mainsvrt::FlameArrowInterval(800, 100) != 900 ||
        !CheckSkill(hit, PhysicalSkill::FlameArrow, 2, {53, 99}, 145) ||
        !CheckSkill(hit, PhysicalSkill::FlameArrow, 2, {54}, 0)) return false;
    hit.nextAction = hit.now + 400;
    if (!CheckSkill(hit, PhysicalSkill::FlameArrow, 2, {0, 99}, 72)) return false;

    mainsvrt::NormalAttackInput transcendental{1000, 0, 4800, 25, 25, 1000, 0, 121, 121, 0, 0, 600};
    if (mainsvrt::TranscendentalInterval(1000, 3900, 1) != 4800 ||
        mainsvrt::TranscendentalInterval(1000, 3900, 3) != 4700 ||
        !CheckSkill(transcendental, PhysicalSkill::Transcendental, 1, {0, 4}, 481, true) ||
        !CheckSkill(transcendental, PhysicalSkill::Transcendental, 1, {0, 5}, 321) ||
        !CheckSkill(transcendental, PhysicalSkill::Transcendental, 1, {95}, 0)) return false;
    transcendental.fatalChance = 3;
    transcendental.fatalPower = 10;
    if (!CheckSkill(transcendental, PhysicalSkill::Transcendental, 1, {0, 7}, 545, true)) return false;
    transcendental.targetHp = 200;
    transcendental.forcedFatal = true;
    if (!CheckSkill(transcendental, PhysicalSkill::Transcendental, 1, {0, 99}, 200, true)) return false;

    PhysicalSkill skill{};
    const auto protect = mainsvrt::PlanKnightProtect(25, 1);
    const auto maxProtect = mainsvrt::PlanKnightProtect(25, 3);
    const auto enrageOne = mainsvrt::PlanKnightTaunt(mainsvrt::knight_skill::enrage, 24, 1);
    const auto enrageTwo = mainsvrt::PlanKnightTaunt(mainsvrt::knight_skill::enrage, 24, 2);
    const auto enrageThree = mainsvrt::PlanKnightTaunt(mainsvrt::knight_skill::enrage, 24, 3);
    const auto mockOne = mainsvrt::PlanKnightTaunt(mainsvrt::knight_skill::mock, 10, 1);
    if (enrageOne.threat != 1000 || enrageOne.mpCost != 28 || enrageTwo.threat != 1200 || enrageTwo.mpCost != 32 ||
        enrageThree.threat != 1400 || enrageThree.mpCost != 36 || mockOne.threat != 200 || mockOne.mpCost != 11 ||
        mainsvrt::PlanKnightTaunt(mainsvrt::knight_skill::mock, 10, 0).threat != 50 ||
        mainsvrt::PlanKnightTaunt(mainsvrt::knight_skill::mock, 10, 5).threat != 800) return false;
    mainsvrt::CharacterProfile protectedPlayer;
    mainsvrt::CharacterProfile stunnedPlayer;
    if (!stunnedPlayer.AttachStun(1000, 3000) || stunnedPlayer.stunDeadline != 4000 ||
        stunnedPlayer.ExpireStun(3999) ||
        stunnedPlayer.AttachStun(2000, 3000) || stunnedPlayer.stunDeadline != 4250 ||
        stunnedPlayer.ExpireStun(4249) || !stunnedPlayer.ExpireStun(4250) ||
        !stunnedPlayer.AttachStun(5000, 3000) || stunnedPlayer.stunDeadline != 6500 ||
        stunnedPlayer.stunRefreshes != 2) return false;
    for (std::uint32_t i = 0; i < 3; ++i) stunnedPlayer.AttachStun(6000 + i, 3000);
    const auto previousDeadline = stunnedPlayer.stunDeadline;
    if (stunnedPlayer.stunRefreshes != 5 || stunnedPlayer.AttachStun(6100, 3000) ||
        stunnedPlayer.stunDeadline != previousDeadline ||
        !stunnedPlayer.ExpireStun(previousDeadline) ||
        !stunnedPlayer.AttachStun(previousDeadline + 600000, 3000) || stunnedPlayer.stunRefreshes != 0) return false;
    protectedPlayer.modifiers.percentInternal37 = -50;
    if (protect.durationMs != 600000 || protect.threatPercent != -50 || protect.mpCost != 50 ||
        maxProtect.durationMs != 1200000 || maxProtect.threatPercent != -70 || maxProtect.mpCost != 100 ||
        protectedPlayer.MonsterHostilityPercent() != 0) return false;
    using mainsvrt::protocol::StateMarkerType;
    if (!protectedPlayer.stateMarkers.AttachGroupTwoBuff(StateMarkerType::KnightProtect, 600001, protect.threatPercent) ||
        protectedPlayer.stateMarkers.AttachGroupTwoBuff(StateMarkerType::KnightProtect, 1200002, maxProtect.threatPercent) ||
        !CheckWildBuffModifiers() || !CheckEnchantWeapon() || !CheckStunArrow() || !CheckPlayerIceSlow() || !CheckKnightEdge() || !CheckFatalWound()) return false;
    const auto* marker = protectedPlayer.stateMarkers.Find(StateMarkerType::KnightProtect);
    if (!marker || marker->remainingSeconds != 600001 || marker->magnitude != -50) return false;
    protectedPlayer.magicState = mainsvrt::protocol::knightProtectMagicMask;
    if (protectedPlayer.MonsterHostilityPercent() != -50 ||
        mainsvrt::MonsterContribution(221, 50, protectedPlayer.MonsterHostilityPercent()) != 221 ||
        mainsvrt::MonsterContribution(200, 0, protectedPlayer.MonsterHostilityPercent()) != 100) return false;

    return mainsvrt::FindPhysicalSkill(0, 7, skill) && skill == PhysicalSkill::UpperSlash &&
        mainsvrt::PhysicalSkillContributionPercent(skill) == 50 &&
        mainsvrt::FindPhysicalSkill(0, 5, skill) && skill == PhysicalSkill::Transcendental &&
        mainsvrt::PhysicalSkillContributionPercent(skill) == 200 &&
        mainsvrt::MonsterContribution(321, 200) == 963 &&
        !mainsvrt::FindPhysicalSkill(2, 5, skill) &&
        !mainsvrt::FindPhysicalSkill(0, mainsvrt::archer_skill::flameArrow, skill) &&
        mainsvrt::FindPhysicalSkill(2, mainsvrt::archer_skill::flameArrow, skill) && skill == PhysicalSkill::FlameArrow &&
        mainsvrt::PhysicalSkillContributionPercent(skill) == 0 &&
        mainsvrt::MonsterContribution(221, 50) == 331 &&
        mainsvrt::MonsterContribution(110, 50) == 165 &&
        mainsvrt::MonsterContribution(218, 50) == 327 &&
        mainsvrt::MonsterContribution(221, 0) == 221 &&
        mainsvrt::MonsterContribution(221, -50) == 111 &&
        mainsvrt::MonsterContribution(221, -101) == 0 &&
        mainsvrt::MonsterContribution(0x40000001u, 4) == 0x40000001u &&
        mainsvrt::MonsterContribution(enrageTwo.threat, 0, -50) == 600;
}
