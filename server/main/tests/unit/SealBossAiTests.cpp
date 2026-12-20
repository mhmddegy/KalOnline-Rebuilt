#include "mainsvrt/world/SealBossAi.h"
#include "mainsvrt/world/Monster.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include <cstdio>
#include <vector>

bool RunSealBossAiTests()
{
    using mainsvrt::CSealBossSkillSchedule;
    const auto check = [](bool ok, const char* message) {
        if (!ok) std::fprintf(stderr, "Seal boss selection: %s\n", message);
        return ok;
    };
    CSealBossSkillSchedule schedule;
    unsigned calls = 0;
    auto passing = [&] { ++calls; return 1u; };
    schedule.Reset(1000);
    if (!check(schedule.Select(1000, 70, 100, passing) == 5 && calls == 0,
               "70 percent selects spirit and suppresses lower RNG") ||
        !check(schedule.Select(1001, 70, 100, passing) == -1 && calls == 0,
               "all applicable deadlines advanced despite higher choice") ||
        !check(schedule.Select(6000, 70, 100, passing) == 13 && calls == 1,
               "overrun becomes eligible at five seconds")) return false;

    schedule.Reset(1000); calls = 0;
    const std::vector<std::uint32_t> draws{91, 81, 50};
    auto sequence = [&] { return draws.at(calls++); };
    if (!check(schedule.Select(1000, 50, 100, sequence) == 5 && calls == 0,
               "spirit wins at half health") ||
        !check(schedule.Select(43000, 50, 100, sequence) == 5 && calls == 0,
               "spirit repeats at its deadline")) return false;
    schedule.Reset(1000); calls = 0;
    if (!check(schedule.Select(1000, 100, 100, sequence) == 13 && calls == 3,
               "ground and rage failures reach overrun")) return false;

    schedule.Reset(0); calls = 0;
    if (!check(schedule.Select(3600000, 10, 100, passing) == 8 && calls == 0,
               "one-hour ascension takes priority")) return false;
    schedule.Reset(0xfffffff0u); calls = 0;
    if (!check(schedule.Select(0xfffffff1u, 100, 100, passing) == 8 && calls == 0,
               "original unsigned deadline comparison across wrap")) return false;

    using SkillRuntime = mainsvrt::CSealBossSkillRuntime;
    SkillRuntime skills;
    skills.Register(2, 1);
    skills.Register(2, 7); // Original map retains first duplicate.
    if (!check(!skills.Select(3, 100) && skills.Select(2, 100) && skills.Rank() == 1,
               "selection requires a configured skill and retains first rank") ||
        !check(!skills.Select(2, 100) && skills.Advance(99, 100, 50) == SkillRuntime::Step::None,
               "active selection and action deadline gate preparation") ||
        !check(skills.Advance(100, 100, 50) == SkillRuntime::Step::Prepare &&
               skills.Advance(149, 100, 50) == SkillRuntime::Step::None &&
               skills.Advance(150, 100, 50) == SkillRuntime::Step::Ready &&
               skills.Advance(150, 100, 50) == SkillRuntime::Step::Execute,
               "preparation packet, deadline and later execution are distinct visits")) return false;
    skills.Finish(150, 250);
    if (!check(!skills.Active() && !skills.Select(2, 399) && skills.Select(2, 400),
               "execution clears selection and sets its configured cooldown")) return false;
    skills.Cancel();
    if (!check(skills.Select(2, 400), "cancel does not impose a new cooldown")) return false;
    SkillRuntime reactiveSkills;
    reactiveSkills.Register(mainsvrt::seal_boss_skill::physicalReaction, 1);
    reactiveSkills.Register(mainsvrt::seal_boss_skill::magicReaction, 1);
    unsigned reactiveDraws = 0;
    const auto reactiveRoll = [&] { ++reactiveDraws; return 79u; };
    if (!check(!reactiveSkills.SelectReactive(99, true, 1000, reactiveRoll) && reactiveDraws == 0 &&
               reactiveSkills.SelectReactive(100, true, 1000, reactiveRoll) && reactiveDraws == 1 &&
               reactiveSkills.Selected() == mainsvrt::seal_boss_skill::physicalReaction &&
               !reactiveSkills.SelectReactive(200, false, 1000, reactiveRoll) && reactiveDraws == 1,
               "reactive selection gates damage, preserves draw order and chooses physical skill")) return false;
    reactiveSkills.Cancel();
    if (!check(reactiveSkills.SelectReactive(100, false, 1000, reactiveRoll) &&
               reactiveSkills.Selected() == mainsvrt::seal_boss_skill::magicReaction && reactiveDraws == 2,
               "nonphysical damage selects the other reactive skill")) return false;
    const auto region = mainsvrt::ChooseSealBossTeleportCenter(6);
    const auto destination = mainsvrt::ChooseSealBossTeleportPoint(region, 0, 192);
    if (!check(region.x == 55370 && region.y == 9801 && destination.x == 55274 && destination.y == 9897,
               "teleport region draw and inclusive coordinate bounds")) return false;
    const std::array<std::uint8_t, 17> overrunFrame{{17,0,10,22,13,1,0,0,0,2,0,0,0,3,0,0,0}};
    if (!check(mainsvrt::protocol::EncodeAreaSkillDamage(mainsvrt::seal_boss_skill::overrun, 1, 2, 3, 0,
               mainsvrt::protocol::main_to_client::skill_effect::Form::SealBossOverrun) == overrunFrame,
               "overrun damage result encodes the recovered effect form")) return false;
    unsigned areaDraws = 0;
    const auto areaDraw = [&] { ++areaDraws; return 0u; };
    if (!check(mainsvrt::RollSealBossAreaPower(mainsvrt::seal_boss_skill::area0, 95, 70, 50, 0, 0, areaDraw) == 503 &&
               mainsvrt::RollSealBossAreaPower(mainsvrt::seal_boss_skill::area1, 95, 70, 50, 0, 0, areaDraw) == 668 &&
               areaDraws == 2, "area skills derive magic range and use their distinct power formulas")) return false;
    if (!check(mainsvrt::SealBossGroundPower(95, 350) == 1208,
               "ground power preserves original multiplication and division order")) return false;
    const auto ascensionPower = mainsvrt::RollSealBossAscensionPower(false, 95, 350, 70, 50, 0, 0, areaDraw);
    const auto ascensionFinal = mainsvrt::RollSealBossAscensionPower(true, 95, 350, 70, 50, 0, 0, areaDraw);
    if (!check(ascensionPower == 320 && ascensionFinal == 4420 && areaDraws == 3,
               "ascension phase powers consume the magic roll only in phase zero")) return false;
    const std::array<std::uint8_t, 17> groundFrame{{17,0,10,15,3,1,0,0,0,2,0,0,0,3,0,0,0}};
    if (!check(mainsvrt::protocol::EncodeAreaSkillDamage(mainsvrt::seal_boss_skill::ground, 1, 2, 3, 0,
               mainsvrt::protocol::main_to_client::skill_effect::Form::SealBossGround) == groundFrame,
               "ground damage encodes its distinct skill and shared effect form")) return false;
    const auto twice = mainsvrt::ApplySealBossAliasedDamage(100, 30);
    const auto clipped = mainsvrt::ApplySealBossAliasedDamage(50, 30);
    const auto lethal = mainsvrt::ApplySealBossAliasedDamage(20, 30);
    if (!check(twice.remainingHp == 40 && twice.sharedOutput == 30 &&
               clipped.remainingHp == 0 && clipped.sharedOutput == 20 &&
               lethal.remainingHp == 0 && lethal.sharedOutput == 0,
               "absorption aliases primary, fatal and secondary output storage")) return false;

    using Summons = mainsvrt::CSealBossSummons;
    Summons summons;
    if (!check(summons.Add(290, 20, 90, 36, 1000, 2000), "add summon generator")) return false;
    const std::vector<std::uint32_t> offsets{0, 1280, 640, 640, 1280, 0};
    std::size_t offset = 0;
    std::vector<std::pair<std::int32_t, std::int32_t>> positions;
    summons.Visit(1000, 2000, [&] { return offsets.at(offset++); },
        [&](int index, std::int32_t x, std::int32_t y) {
            if (index != 290) return Summons::SpawnResult::Failed;
            positions.emplace_back(x, y);
            return Summons::SpawnResult::Created;
        });
    if (!check(positions == std::vector<std::pair<std::int32_t, std::int32_t>>{{360, 2640}, {1000, 2000}, {1640, 1360}}, "summon bounds and three creations per visit") ||
        !check(summons.Records()[0].live == 3 && summons.RetainedChildren() == 3, "created summons retain boss") ||
        !check(summons.Add(290, 99, 90, 60, 0, 0) && summons.Records()[0].desired == 90 && summons.Records()[0].radius == 20, "existing generator preserves radius and clamps desired")) return false;
    summons.RetireChild(290);
    if (!check(summons.Records()[0].desired == 89 && summons.Records()[0].live == 2 && summons.RetainedChildren() == 2, "live child retirement decrements counts")) return false;
    summons.RetireBoss();
    summons.RetireChild(290);
    if (!check(summons.Records()[0].desired == 89 && summons.Records()[0].live == 2 && summons.RetainedChildren() == 1, "retired boss persists until child references drain")) return false;
    summons.RetireChild(290);
    if (!check(summons.RetainedChildren() == 0, "last child releases retired boss")) return false;

    Summons phantom;
    if (!check(phantom.Add(331, 0, 0, 4, 77, 88), "new generator accepts uncapped desired count")) return false;
    unsigned coordinateDraws = 0;
    phantom.Visit(1000, 2000, [&] { ++coordinateDraws; return 0u; },
        [&](int index, std::int32_t x, std::int32_t y) {
            if (index != 331 || x != 77 || y != 88) return Summons::SpawnResult::Failed;
            return Summons::SpawnResult::CountOnly;
        });
    if (!check(coordinateDraws == 0 && phantom.Records()[0].live == 3 && phantom.RetainedChildren() == 0, "zero-radius phantom spawns count without references or RNG")) return false;
    phantom.Visit(1000, 2000, [&] { ++coordinateDraws; return 0u; },
        [](int, std::int32_t, std::int32_t) { return Summons::SpawnResult::Created; });
    phantom.RetireChild(331);
    if (!check(phantom.Records()[0].desired == 4 && phantom.Records()[0].live == 4 && phantom.RetainedChildren() == 0, "index 331 releases without decrementing generator counts")) return false;

    mainsvrt::Monster boss{55, 3, 57367, 8931, 13769761, 13769761, 95, 213, 0, 255, 1};
    boss.InitializeSealBoss(1000);
    mainsvrt::Monster reactive{56, 3, 57367, 8931, 100, 100, 95, 213, 0, 255, 1};
    reactive.InitializeSealBoss(1000);
    if (!check(reactive.AttachSealReactiveEffect(mainsvrt::seal_boss_skill::physicalReaction, 1000) &&
               !reactive.AttachSealReactiveEffect(mainsvrt::seal_boss_skill::physicalReaction, 1100) &&
               reactive.AttachSealReactiveEffect(mainsvrt::seal_boss_skill::magicReaction, 1000) &&
               reactive.MagicState() == 0xc00000000000ULL && !reactive.ExpireSealReactiveEffect(180999),
               "reactive effects attach distinct masks and ignore duplicates")) return false;
    if (!check(reactive.ExpireSealReactiveEffect(181000) && reactive.MagicState() == 0x400000000000ULL &&
               reactive.ExpireSealReactiveEffect(181000) && reactive.MagicState() == 0 &&
               !reactive.ExpireSealReactiveEffect(181000), "simultaneous reactive expiry follows newest-first order")) return false;
    SkillRuntime ascension;
    ascension.Register(mainsvrt::seal_boss_skill::ascension, 1);
    mainsvrt::Monster ascending{57, 3, 57367, 8931, 100, 100, 95, 213, 0, 255, 1};
    ascending.InitializeSealBoss(0);
    if (!check(ascension.Select(mainsvrt::seal_boss_skill::ascension, 10000) &&
               ascension.Advance(10000, 10000, 60000) == SkillRuntime::Step::Prepare,
               "ascension begins the manager preparation deadline")) return false;
    unsigned pulses = 0;
    for (std::uint32_t now = 10001; now < 70000; now += 1000) {
        if (ascension.Advance(now, 10000, 60000) == SkillRuntime::Step::None &&
            ascension.Preparing() && ascending.AdvanceSealAscension(now)) ++pulses;
    }
    if (!check(pulses == 12 && !ascending.sealAscensionFinalPhase && (ascending.sealBossState & 0x4000u) &&
               ascension.Advance(70000, 10000, 60000) == SkillRuntime::Step::Ready,
               "60-second manager deadline stops callbacks before an unconditional final phase")) return false;
    SkillRuntime extendedAscension;
    extendedAscension.Register(mainsvrt::seal_boss_skill::ascension, 1);
    mainsvrt::Monster extended{58, 3, 57367, 8931, 100, 100, 95, 213, 0, 255, 1};
    extended.InitializeSealBoss(0);
    if (!check(extendedAscension.Select(mainsvrt::seal_boss_skill::ascension, 10000) &&
               extendedAscension.Advance(10000, 10000, 70000) == SkillRuntime::Step::Prepare,
               "long ascension begins preparation")) return false;
    pulses = 0;
    for (std::uint32_t now = 10001; now < 80000; now += 1000) {
        if (extendedAscension.Advance(now, 10000, 70000) == SkillRuntime::Step::None &&
            extendedAscension.Preparing() && extended.AdvanceSealAscension(now)) ++pulses;
    }
    if (!check(pulses == 13 && extended.sealAscensionFinalPhase &&
               extendedAscension.Advance(80000, 10000, 70000) == SkillRuntime::Step::Ready,
               "long preparation reaches phase one after thirteen pulses")) return false;
    mainsvrt::Monster recovering{77, 3, 57367, 8931, 25, 100, 95, 213, 0, 255, 1};
    recovering.InitializeSealBoss(1000);
    recovering.recoveryDeadline = 3000;
    recovering.hostility[88] = 75;
    recovering.totalDamage = 75;
    recovering.targetWorldId = 88;
    if (!check(!recovering.RecoveryDue(2999) && recovering.RecoveryDue(3000) &&
               recovering.currentHp == 25 && !recovering.hostility.empty(), "recovery honors its deadline")) return false;
    recovering.currentHp = recovering.maximumHp;
    recovering.ClearRecoveryContributions();
    if (!check(!recovering.RecoveryDue(3000) && recovering.hostility.empty() && recovering.totalDamage == 0 &&
               recovering.targetWorldId == 88, "recovery clears contributions while retaining target")) return false;
    mainsvrt::Monster egg{26, 0, 132, 130, 6328, 6328, 70, 312, 0, 1, 7};
    egg.eggRole = mainsvrt::MonsterEggRole::Egg;
    const auto eggScene = mainsvrt::protocol::EncodeMonsterCreated(egg);
    if (!check(eggScene[27] == 0 && eggScene[28] == 0x20 && eggScene[29] == 0 &&
               eggScene[30] == 0 && eggScene[40] == 7, "egg spawn serializes its original general state")) return false;
    const std::array<std::uint8_t, 46> originalScene{{
        0x2e,0x00,0x33,0xd5,0x00,0x37,0x00,0x00,0x00,0x17,0xe0,0x00,0x00,0xe3,0x22,0x00,
        0x00,0xff,0x00,0x21,0x1c,0xd2,0x00,0x21,0x1c,0xd2,0x00,0x00,0x20,0x00,0x00,0x00,
        0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x81,0x00,0x00,0x00,0x00,0x00}};
    return check(mainsvrt::protocol::EncodeMonsterCreated(boss) == originalScene,
                 "initial boss scene matches matching-original spawn") &&
        check(boss.nextAction == 11000 && boss.nextMovement == 11000 && !boss.SealBossInitialStateExpired(10999) &&
              boss.SealBossInitialStateExpired(11000), "initial state persists until the observed deadline");
}

