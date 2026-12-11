#include "mainsvrt/world/NormalAttack.h"

#include <cstddef>
#include <initializer_list>

namespace {

using mainsvrt::NormalAttackInput;
using mainsvrt::NormalAttackResult;
using mainsvrt::ResolveNormalAttack;

bool CheckSwing(const NormalAttackInput& input, std::initializer_list<std::uint32_t> dice,
                std::uint32_t nextAction, std::uint32_t hpLoss)
{
    std::size_t used = 0;
    const auto draw = [&] {
        const auto index = used++;
        return index < dice.size() ? dice.begin()[index] : 0u;
    };
    NormalAttackResult result{};
    return ResolveNormalAttack(input, draw, result) &&
        result.nextAction == nextAction && result.hpLoss == hpLoss && used == dice.size();
}

bool CheckNeutralDamage()
{
    NormalAttackInput swing{1000, 0, 1000, 1, 1, 16, 0, 20, 32, 0, 0, 25};
    if (!CheckSwing(swing, {4119671929u, 3023848048u, 1163683244u}, 2000, 20) ||
        !CheckSwing(swing, {66}, 2000, 0) ||
        !CheckSwing(swing, {65, 12, 99}, 2000, 25)) {
        return false;
    }
    swing.minimumAttack = swing.maximumAttack = 20;
    swing.targetHp = 100;
    swing.attackerExtendedMagicState = 0x200;
    if (!CheckSwing(swing, {0, 0}, 2000, 22)) return false;
    swing.attackerExtendedMagicState = 0;
    swing.targetExtendedMagicState = 0x400;
    swing.attackerIsMonster = true;
    if (!CheckSwing(swing, {0, 0}, 2000, 18)) return false;
    swing.attackerIsMonster = false;
    if (!CheckSwing(swing, {0, 0}, 2000, 20)) return false;
    swing.targetExtendedMagicState = 0;
    swing.hit = 0; swing.dodge = 0; swing.attackerExtendedMagicState = 0x4000; swing.targetIsMonster = true;
    if (!CheckSwing(swing, {54, 0}, 2000, 20)) return false;
    swing.targetIsMonster = false;
    if (!CheckSwing(swing, {54}, 2000, 0)) return false;
    swing.hit = 16; swing.attackerExtendedMagicState = 0;
    swing.maximumAttack = 32;
    swing.now = 2000;
    swing.nextAction = 2000;
    swing.targetHp = 5;
    return CheckSwing(swing, {1779187921u, 2037532605u, 1719539981u}, 3000, 5);
}

bool CheckLevelRevisions()
{
    NormalAttackInput swing{1000, 0, 1000, 6, 1, 0, 0, 10, 10, 0, 0, 100};
    if (!CheckSwing(swing, {51, 0}, 2000, 13) || !CheckSwing(swing, {52}, 2000, 0)) return false;

    swing.attackerLevel = 1;
    swing.targetLevel = 6;
    if (!CheckSwing(swing, {47, 99}, 2000, 7) || !CheckSwing(swing, {48}, 2000, 0)) return false;

    swing.attackerLevel = 100;
    swing.targetLevel = 1;
    swing.targetHp = 200;
    if (!CheckSwing(swing, {94, 0}, 2000, 109) || !CheckSwing(swing, {95}, 2000, 0)) return false;

    swing.attackerLevel = 1;
    swing.targetLevel = 100;
    if (!CheckSwing(swing, {4}, 2000, 0)) return false;
    swing.minimumAttack = swing.maximumAttack = 101;
    return CheckSwing(swing, {4, 0}, 2000, 2) && CheckSwing(swing, {5}, 2000, 0);
}

bool CheckPacingAndDefense()
{
    NormalAttackInput swing{1500, 2000, 1000, 1, 1, 16, 0, 21, 21, 2, 25, 25};
    if (!CheckSwing(swing, {0, 0}, 2500, 6)) return false;

    swing.now = 1000;
    swing.defense = 0;
    swing.absorption = 0;
    if (!CheckSwing(swing, {0}, 2000, 0)) return false;

    swing.now = 2000;
    swing.maximumAttack = 10;
    if (!CheckSwing(swing, {0, 0}, 3000, 21)) return false;
    swing.defense = 21;
    if (!CheckSwing(swing, {0}, 3000, 0)) return false;
    swing.defense = 0;
    swing.absorption = 100;
    if (!CheckSwing(swing, {0}, 3000, 0)) return false;

    swing.absorption = 0;
    swing.now = 0xfffffffcu;
    swing.nextAction = 10;
    if (!CheckSwing(swing, {0, 0}, 996, 21)) return false;

    swing.now = 1000;
    swing.nextAction = 1000;
    swing.interval = 4;
    swing.minimumAttack = swing.maximumAttack = 0x40000001;
    return CheckSwing(swing, {0, 0}, 1004, 1);
}

bool CheckUnsupportedInputs()
{
    NormalAttackInput swing{1000, 0, 1000, 1, 101, 16, 0, 20, 32, 0, 0, 25};
    NormalAttackResult result{4, 5};
    unsigned draws = 0;
    const auto draw = [&] { return ++draws; };

    if (ResolveNormalAttack(swing, draw, result)) return false;
    swing.attackerLevel = 101;
    swing.targetLevel = 1;
    if (ResolveNormalAttack(swing, draw, result)) return false;
    swing.attackerLevel = 1;
    swing.targetLevel = 1;
    swing.interval = 0;
    if (ResolveNormalAttack(swing, draw, result)) return false;
    swing.interval = 1000;
    swing.targetHp = 0;
    return !ResolveNormalAttack(swing, draw, result) && result.nextAction == 4 && result.hpLoss == 5 && draws == 0;
}

} // namespace

bool CheckMonsterMagicDamage()
{
    mainsvrt::MonsterMagicDamageInput input{};
    input.attackerLevel = input.targetLevel = 100;
    input.skillPower = 3000;
    input.targetHp = 5000;
    unsigned draws = 0;
    const auto draw = [&] { ++draws; return 99u; };
    auto result = mainsvrt::PrepareMonsterMagicDamage(input);
    if (!result.positiveDamage || result.scaledPower != 3000 || result.computedDamage != 3000 || draws) return false;
    mainsvrt::FinishMonsterMagicDamage(input, draw, result);
    if (result.hpLoss != 3000 || result.fatal || draws != 1) return false;

    input.resistance = 500;
    input.attackerLevel = 98;
    input.targetExtendedState = 0x200u | 0x400u;
    input.targetHp = 1000;
    result = mainsvrt::PrepareMonsterMagicDamage(input);
    // resistance=50 - (-4/6)=50; 1500 + (-4/4)=1499; +10%=1648.
    if (!result.positiveDamage || result.scaledPower != 1500 || result.computedDamage != 1648) return false;
    mainsvrt::FinishMonsterMagicDamage(input, draw, result);
    if (result.hpLoss != 1000 || draws != 2) return false;

    input.attackerLevel = input.targetLevel;
    input.resistance = 0;
    input.targetExtendedState = 0;
    input.targetHp = 5000;
    input.forcedFatal = true;
    result = mainsvrt::PrepareMonsterMagicDamage(input);
    mainsvrt::FinishMonsterMagicDamage(input, draw, result);
    if (!result.fatal || result.hpLoss != 4500 || draws != 3) return false;
    input.bypassFatalAdjustment = true;
    result = mainsvrt::PrepareMonsterMagicDamage(input);
    mainsvrt::FinishMonsterMagicDamage(input, draw, result);
    if (result.fatal || result.hpLoss != 3000 || draws != 3) return false;
    input.targetMagicState = 0x04000000u;
    result = mainsvrt::PrepareMonsterMagicDamage(input);
    mainsvrt::FinishMonsterMagicDamage(input, draw, result);
    if (result.positiveDamage || result.hpLoss || draws != 3) return false;
    input.targetMagicState = 0;
    input.resistance = 1000;
    input.skillPower = 298;
    input.bypassFatalAdjustment = false;
    input.forcedFatal = false;
    result = mainsvrt::PrepareMonsterMagicDamage(input);
    if (result.positiveDamage) return false;
    input.alreadyScaledPower = true;
    result = mainsvrt::PrepareMonsterMagicDamage(input);
    if (!result.positiveDamage || result.scaledPower != 298) return false;
    mainsvrt::FinishMonsterMagicDamage(input, draw, result);
    if (result.hpLoss != 298 || draws != 4) return false;
    input.alreadyScaledPower = false; input.resistance = 0; input.skillPower = 1000;
    input.physicalSkill = true; input.defense = 200; input.absorption = 25; input.forcedFatal = true;
    result = mainsvrt::PrepareMonsterMagicDamage(input);
    if (!result.positiveDamage || result.computedDamage != 600) return false;
    mainsvrt::FinishMonsterMagicDamage(input, draw, result);
    return result.fatal && result.hpLoss == 750 && draws == 5;
}

bool CheckMonsterPlayerSwing()
{
    NormalAttackInput input{1000,1000,1,2,2,0,0,25,25,0,0,100};
    input.attackerIsMonster = true;
    input.forcedHit = true;
    unsigned draws = 0;
    const auto draw = [&] { ++draws; return 99u; };
    mainsvrt::MonsterPlayerSwing swing{};
    if (!mainsvrt::PrepareMonsterPlayerSwing(input, draw, swing) || !swing.positiveDamage || draws || swing.result.hpLoss) return false;
    // Protection can consume the attack between preparation and its fatal draw.
    auto protectedSwing = swing;
    if (protectedSwing.result.hpLoss || draws) return false;
    mainsvrt::FinishMonsterPlayerSwing(input, draw, swing);
    if (swing.result.hpLoss != 25 || draws != 1) return false;
    input.defense = 25;
    if (!mainsvrt::PrepareMonsterPlayerSwing(input, draw, swing) || swing.positiveDamage) return false;
    mainsvrt::FinishMonsterPlayerSwing(input, draw, swing);
    return !swing.result.hpLoss && draws == 1;
}

bool RunNormalAttackTests()
{
    NormalAttackInput direct{1000,1000,1,2,2,0,0,0,0,10,20,100};
    direct.attackerIsMonster = true;
    direct.targetIsMonster = true;
    unsigned draws = 0;
    NormalAttackResult result{};
    if (!mainsvrt::ResolveMonsterDirectDamage(direct, 65535, [&] { ++draws; return 0u; }, result) ||
        result.hpLoss != 100 || result.fatal || draws != 1) return false;
    return CheckNeutralDamage() && CheckLevelRevisions() && CheckPacingAndDefense() && CheckUnsupportedInputs() &&
           CheckMonsterMagicDamage() && CheckMonsterPlayerSwing();
}
