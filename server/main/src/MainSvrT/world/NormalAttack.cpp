#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/PhysicalSkill.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>

namespace mainsvrt {
namespace {

// Both tables repeat their final value through the supported level difference of 99.
constexpr std::array<int, 50> levelHitRevision{{
    0, 0, 0, 0, 0, 1, 2, 3, 4, 5,
    6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
    16, 17, 18, 19, 20, 22, 24, 26, 28, 30,
    32, 34, 36, 38, 40, 43, 46, 49, 52, 55,
    58, 61, 64, 67, 70, 74, 78, 82, 86, 90,
}};
constexpr std::array<int, 70> levelDamageRevision{{
    0, 0, 0, 1, 1, 3, 3, 6, 6, 9,
    9, 12, 12, 15, 15, 18, 18, 21, 21, 24,
    24, 27, 27, 30, 30, 33, 33, 36, 36, 39,
    39, 42, 42, 45, 45, 48, 48, 51, 51, 54,
    54, 57, 57, 60, 60, 63, 63, 66, 66, 69,
    69, 72, 72, 75, 75, 78, 78, 81, 81, 84,
    84, 87, 87, 90, 90, 93, 93, 96, 96, 99,
}};
constexpr std::array<int, 42> positiveHitRate{{
    50, 52, 52, 54, 54, 56, 56, 58, 58, 60,
    60, 62, 62, 64, 64, 66, 66, 68, 68, 70,
    70, 72, 72, 74, 74, 76, 76, 78, 78, 80,
    80, 82, 82, 84, 84, 86, 86, 88, 88, 90,
    90, 95,
}};
constexpr int maximumLevelDifference = 99;
constexpr int maximumHitDifference = static_cast<int>(positiveHitRate.size() - 1);

std::int32_t SignedDword(std::uint32_t value)
{
    constexpr std::int64_t dwordRange = std::int64_t{1} << 32;
    constexpr auto maximum = (std::numeric_limits<std::int32_t>::max)();
    return value <= maximum ? static_cast<std::int32_t>(value) :
        static_cast<std::int32_t>(static_cast<std::int64_t>(value) - dwordRange);
}

std::int32_t Roll(std::int32_t minimum, std::int32_t maximum, const NormalAttackDraw& draw)
{
    if (minimum >= maximum) {
        return minimum;
    }

    const auto span = static_cast<std::uint32_t>(maximum) - static_cast<std::uint32_t>(minimum) + 1u;
    const auto value = draw();
    const auto offset = span ? value % span : value;
    return static_cast<std::int32_t>(static_cast<std::int64_t>(minimum) + offset);
}

template <std::size_t Size>
int LevelRevision(const std::array<int, Size>& revisions, int levelDifference)
{
    const int sign = levelDifference < 0 ? -1 : 1;
    const auto distance = static_cast<std::size_t>(sign * levelDifference);
    return sign * revisions[(std::min)(distance, revisions.size() - 1)];
}

int HitRate(const NormalAttackInput& input, int levelDifference, int bonus)
{
    const auto correction = LevelRevision(levelHitRevision, levelDifference);
    auto difference = SignedDword(static_cast<std::uint32_t>(input.hit) +
        static_cast<std::uint32_t>(correction) + static_cast<std::uint32_t>(bonus) -
        static_cast<std::uint32_t>(input.dodge));
    if (input.targetIsMonster && (input.attackerExtendedMagicState & 0x4000u))
        difference = SignedDword(static_cast<std::uint32_t>(difference) + 10u);
    const auto amount = (std::min)((std::max)(difference, -maximumHitDifference), maximumHitDifference);
    return amount < 0 ? 100 - positiveHitRate[static_cast<std::size_t>(-amount)] :
        positiveHitRate[static_cast<std::size_t>(amount)];
}

bool PhysicalHit(const NormalAttackInput& input, int levelDifference, int bonus, const NormalAttackDraw& draw)
{
    return input.forcedHit || HitRate(input, levelDifference, bonus) >= Roll(1, 100, draw);
}

std::int32_t EffectiveDamage(const NormalAttackInput& input, int levelDifference, std::int32_t attack,
                             bool includesMonster)
{
    const auto early = input.now < input.nextAction ? input.nextAction - input.now : 0u;
    const auto elapsed = input.interval - early;
    const auto scaled = elapsed * static_cast<std::uint32_t>(attack) / input.interval;
    const auto correction = includesMonster ? LevelRevision(levelDamageRevision, levelDifference) : 0;
    const auto remaining = SignedDword(scaled + static_cast<std::uint32_t>(correction) -
        static_cast<std::uint32_t>(input.defense));
    if (remaining <= 0) {
        return 0;
    }

    const auto absorbed = SignedDword(static_cast<std::uint32_t>(remaining) *
        static_cast<std::uint32_t>(input.absorption)) / 100;
    auto damage = SignedDword(static_cast<std::uint32_t>(remaining) - static_cast<std::uint32_t>(absorbed));
    if (input.attackerExtendedMagicState & 0x200u)
        damage = SignedDword(static_cast<std::uint32_t>(damage) + static_cast<std::uint32_t>(damage / 10));
    return damage;
}

bool CanResolve(const NormalAttackInput& input, int& difference)
{
    const auto levelDifference = static_cast<std::int64_t>(input.attackerLevel) - input.targetLevel;
    if (!input.interval || SignedDword(input.targetHp) <= 0 ||
        levelDifference < -maximumLevelDifference || levelDifference > maximumLevelDifference) {
        return false;
    }

    difference = static_cast<int>(levelDifference);
    return true;
}

std::int32_t ArcherShotBonus(std::int32_t rank, std::int32_t dexterity)
{
    const auto product = SignedDword(7u * static_cast<std::uint32_t>(rank) * static_cast<std::uint32_t>(dexterity));
    return (std::min)(SignedDword(static_cast<std::uint32_t>((product / 4) / 2) + 50u),
                      SignedDword(70u * static_cast<std::uint32_t>(rank) + 200u));
}

std::int32_t ArcherShotPower(const NormalAttackInput& input, std::int32_t rank, std::int32_t dexterity,
                             const NormalAttackDraw& draw)
{
    const auto roll = Roll(input.minimumAttack, input.maximumAttack, draw);
    const auto bonus = ArcherShotBonus(rank, dexterity);
    return SignedDword(static_cast<std::uint32_t>(roll) + static_cast<std::uint32_t>(bonus));
}

std::uint32_t ApplyNeutralDamage(const NormalAttackInput& input, int difference, std::int32_t attack,
                                 const NormalAttackDraw& draw, bool includesMonster = true, int attackerClass = -1,
                                 bool* fatal = nullptr, bool* rangeProtectionConsumed = nullptr, std::int32_t skillFatalChance = 0)
{
    auto damage = EffectiveDamage(input, difference, attack, includesMonster);
    if (damage <= 0) {
        return 0;
    }
    // 45165E calls the source's ranged-type virtual after positive reduction, before fatal or applied loss.
    if (attackerClass == 2 && input.targetRangeProtected && rangeProtectionConsumed) {
        *rangeProtectionConsumed = true;
        return 0;
    }

    // The fatal check draws even at zero chance, before the target clamps HP loss.
    const auto fatalRoll = Roll(1, 100, draw);
    if (fatal && (input.forcedFatal ||
        SignedDword(static_cast<std::uint32_t>(input.fatalChance) + static_cast<std::uint32_t>(skillFatalChance)) >= fatalRoll)) {
        *fatal = true;
        const auto multiplier = 50u + 2u * static_cast<std::uint32_t>(input.fatalPower);
        const auto fatalBase = includesMonster ? damage : damage / 2;
        const auto bonus = SignedDword(multiplier * static_cast<std::uint32_t>(fatalBase)) / 100;
        damage = SignedDword(static_cast<std::uint32_t>(damage) + static_cast<std::uint32_t>(bonus));
    }
    if (!includesMonster && attackerClass == 0) {
        damage = SignedDword(static_cast<std::uint32_t>(damage) +
            static_cast<std::uint32_t>(SignedDword(30u * static_cast<std::uint32_t>(damage)) / 100));
        const auto percentage = 2 * (std::min)((std::max)(difference, -10), 10);
        damage = SignedDword(static_cast<std::uint32_t>(damage) + static_cast<std::uint32_t>(
            SignedDword(static_cast<std::uint32_t>(percentage) * static_cast<std::uint32_t>(damage)) / 100));
    }
    // 451888 tests the attacker monster virtual before this victim-side bonus.
    if (input.attackerIsMonster && (input.targetExtendedMagicState & 0x400u))
        damage = SignedDword(static_cast<std::uint32_t>(damage) - static_cast<std::uint32_t>(damage / 10));
    return (std::min)(static_cast<std::uint32_t>(damage), input.targetHp);
}

bool ResolvePlayerKnightRolledSkill(const NormalAttackInput& input, PhysicalSkill skill, std::int32_t rank,
                                    const NormalAttackDraw& draw, NormalAttackResult& result, std::int32_t infernalStacks = 0)
{
    int difference = 0;
    if (!CanResolve(input, difference)) return false;
    result = {input.now + input.interval, 0};
    const auto roll = Roll(input.minimumAttack, input.maximumAttack, draw);
    const auto attack = skill == PhysicalSkill::ShieldAttack ? ShieldAttackPower(roll,rank) : skill == PhysicalSkill::Infernal ? InfernalAttack(roll,rank,infernalStacks) : skill == PhysicalSkill::UpperSmash ? UpperSmashAttack(roll,rank) :
        SignedDword(static_cast<std::uint32_t>(roll) + PhysicalSkillAttackBonus(skill, rank, draw));
    if (PhysicalHit(input, difference, PhysicalSkillHitBonus(skill, rank), draw)) {
        if (skill == PhysicalSkill::ShieldAttack)
            result.controlHit = RollSkillControlEffect(input.attackerLevel, input.targetLevel, draw);
        result.hpLoss = ApplyNeutralDamage(input, difference, attack, draw, false, 0,
            skill == PhysicalSkill::FatalWound || skill == PhysicalSkill::UpperSmash || skill == PhysicalSkill::Infernal ||
            skill == PhysicalSkill::ShieldAttack ? &result.fatal : nullptr);
    }
    return true;
}

} // namespace

bool ResolveMonsterDirectDamage(const NormalAttackInput& input, std::int32_t power,
                                const NormalAttackDraw& draw, NormalAttackResult& result)
{
    int difference = 0;
    if (!CanResolve(input, difference)) return false;
    result = {};
    result.hpLoss = ApplyNeutralDamage(input, difference, power, draw, true, -1, &result.fatal);
    return true;
}

MonsterMagicDamageResult PrepareMonsterMagicDamage(const MonsterMagicDamageInput& input)
{
    MonsterMagicDamageResult result{};
    // 451530 checks magic immunity before calling the damage calculator.
    if (input.targetMagicState & 0x04000000u) return result;

    const auto difference = SignedDword(static_cast<std::uint32_t>(input.attackerLevel) -
                                        static_cast<std::uint32_t>(input.targetLevel));
    const auto magnitude = difference < 0 ? 0u - static_cast<std::uint32_t>(difference) :
                                           static_cast<std::uint32_t>(difference);
    const auto square = SignedDword(static_cast<std::uint32_t>(difference) * magnitude);
    const auto resistance = SignedDword(static_cast<std::uint32_t>(input.resistance / 10) -
                                        static_cast<std::uint32_t>(square / 6));
    const auto effectiveResistance = (std::max)(resistance, 0);
    const auto percent = effectiveResistance >= 100 ? 0 : 100 - effectiveResistance;
    result.scaledPower = input.alreadyScaledPower ? input.skillPower :
        SignedDword(static_cast<std::uint32_t>(percent) * static_cast<std::uint32_t>(input.skillPower)) / 100;
    auto computed = input.physicalSkill ? SignedDword(static_cast<std::uint32_t>(result.scaledPower) +
        static_cast<std::uint32_t>(LevelRevision(levelDamageRevision, (std::max)(-99, (std::min)(99, difference)))) -
        static_cast<std::uint32_t>(input.defense)) :
        SignedDword(static_cast<std::uint32_t>(result.scaledPower) + static_cast<std::uint32_t>(square / 4));
    if (input.physicalSkill) {
        if (computed <= 0) return result;
        computed = SignedDword(static_cast<std::uint32_t>(computed) -
            static_cast<std::uint32_t>(SignedDword(static_cast<std::uint32_t>(computed) *
            static_cast<std::uint32_t>(input.absorption)) / 100));
    }
    // 43AD50 reads the target's extended state and uses the first matching bonus.
    if (input.targetExtendedState & 0x200u)
        computed = SignedDword(static_cast<std::uint32_t>(computed) + static_cast<std::uint32_t>(computed / 10));
    else if (input.targetExtendedState & 0x40000000u)
        computed = SignedDword(static_cast<std::uint32_t>(computed) +
                                static_cast<std::uint32_t>(SignedDword(7u * static_cast<std::uint32_t>(computed)) / 100));
    result.computedDamage = computed;
    result.positiveDamage = computed > 0;
    return result;
}

void FinishMonsterMagicDamage(const MonsterMagicDamageInput& input, const NormalAttackDraw& draw,
                              MonsterMagicDamageResult& result)
{
    if (!result.positiveDamage) return;
    auto damage = result.computedDamage;
    if (input.bypassFatalAdjustment) {
        damage = result.scaledPower;
    } else {
        // 43EAC0 consumes a roll even when forced fatal is active.
        const auto roll = Roll(1, 100, draw);
        if (input.fatalChance >= roll || input.forcedFatal) {
            result.fatal = true;
            const auto multiplier = 50u + 2u * static_cast<std::uint32_t>(input.fatalPower);
            damage = SignedDword(static_cast<std::uint32_t>(damage) + static_cast<std::uint32_t>(
                SignedDword(static_cast<std::uint32_t>(input.physicalSkill ? damage / 2 : damage) * multiplier) / 100));
        }
    }
    if (input.targetExtendedState & 0x400u)
        damage = SignedDword(static_cast<std::uint32_t>(damage) - static_cast<std::uint32_t>(damage / 10));
    else if (input.targetExtendedState & 0x80000000u)
        damage = SignedDword(static_cast<std::uint32_t>(damage) -
                              static_cast<std::uint32_t>(SignedDword(7u * static_cast<std::uint32_t>(damage)) / 100));
    result.hpLoss = damage > 0 ? (std::min)(static_cast<std::uint32_t>(damage), input.targetHp) : 0;
}

bool ResolveNormalAttack(const NormalAttackInput& input, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    int difference = 0;
    if (!CanResolve(input, difference)) {
        return false;
    }

    result = {input.now + input.interval, 0};
    if (PhysicalHit(input, difference, 0, draw)) {
        const auto attack = Roll(input.minimumAttack, input.maximumAttack, draw);
        result.hpLoss = ApplyNeutralDamage(input, difference, attack, draw, true, 0, &result.fatal);
    }
    return true;
}

bool PrepareMonsterPlayerSwing(const NormalAttackInput& input, const NormalAttackDraw& draw, MonsterPlayerSwing& swing)
{
    int difference = 0;
    if (!CanResolve(input, difference)) return false;
    swing = {};
    swing.result.nextAction = input.now + input.interval;
    if (PhysicalHit(input, difference, 0, draw)) {
        swing.rolledAttack = Roll(input.minimumAttack, input.maximumAttack, draw);
        swing.positiveDamage = EffectiveDamage(input, difference, swing.rolledAttack, true) > 0;
    }
    return true;
}

void FinishMonsterPlayerSwing(const NormalAttackInput& input, const NormalAttackDraw& draw, MonsterPlayerSwing& swing)
{
    if (!swing.positiveDamage) return;
    const auto difference = static_cast<int>(static_cast<std::int64_t>(input.attackerLevel) - input.targetLevel);
    swing.result.hpLoss = ApplyNeutralDamage(input, difference, swing.rolledAttack, draw, true, 0, &swing.result.fatal);
}

bool ResolvePlayerNormalAttack(const NormalAttackInput& input, int attackerClass, const NormalAttackDraw& draw,
                              NormalAttackResult& result)
{
    int difference = 0;
    if (!CanResolve(input, difference)) return false;
    result = {input.now + input.interval, 0};
    if (PhysicalHit(input, difference, 0, draw)) {
        const auto attack = Roll(input.minimumAttack, input.maximumAttack, draw);
        result.hpLoss = ApplyNeutralDamage(input, difference, attack, draw, false, attackerClass, &result.fatal,
            &result.rangeProtectionConsumed);
    }
    return true;
}

bool ResolveThunderAttack(const NormalAttackInput& input, std::int32_t rank, const NormalAttackDraw& draw,
                          NormalAttackResult& result)
{
    return ResolvePhysicalSkillAttack(input, PhysicalSkill::Thunder, rank, draw, result);
}

bool ResolveCocoonPhysicalSkill(const NormalAttackInput& input, CocoonPhysicalSkill skill, std::int32_t baseStrength,
                                const NormalAttackDraw& draw, NormalAttackResult& result)
{
    int difference = 0;
    if (!CanResolve(input, difference)) return false;
    result = {input.now + input.interval, 0};
    const auto base = static_cast<std::uint32_t>(Roll(input.minimumAttack, input.maximumAttack, draw));
    if (!PhysicalHit(input, difference, 0, draw)) return true;
    result.accuracyHit = true;
    auto attack = base;
    if (skill == CocoonPhysicalSkill::Demolition) {
        attack += 2u * static_cast<std::uint32_t>(input.attackerLevel);
        result.controlHit = RollSkillControlEffect(input.attackerLevel, input.targetLevel, draw);
    } else {
        const auto percent = SignedDword(base * 20u) / 100;
        attack += static_cast<std::uint32_t>(percent) + 2u * static_cast<std::uint32_t>(baseStrength);
    }
    result.hpLoss = ApplyNeutralDamage(input, difference, SignedDword(attack), draw, true, -1, &result.fatal);
    return true;
}

bool ResolveArcherShot(const NormalAttackInput& input, std::int32_t rank, std::int32_t dexterity,
                       const NormalAttackDraw& draw, NormalAttackResult& result)
{
    int difference = 0;
    if (!CanResolve(input, difference)) return false;
    result = {input.now + input.interval, 0};
    const auto attack = ArcherShotPower(input, rank, dexterity, draw);
    if (PhysicalHit(input, difference, SignedDword(2u * static_cast<std::uint32_t>(rank)), draw))
        result.hpLoss = ApplyNeutralDamage(input, difference, attack, draw, true, 2, &result.fatal);
    return true;
}

bool ResolvePlayerArcherShot(const NormalAttackInput& input, std::int32_t rank, std::int32_t dexterity,
                             const NormalAttackDraw& draw, NormalAttackResult& result)
{
    int difference = 0;
    if (!CanResolve(input, difference)) return false;
    result = {input.now + input.interval, 0};
    const auto attack = ArcherShotPower(input, rank, dexterity, draw);
    if (PhysicalHit(input, difference, SignedDword(2u * static_cast<std::uint32_t>(rank)), draw))
        result.hpLoss = ApplyNeutralDamage(input, difference, attack, draw, false, 2, &result.fatal,
            &result.rangeProtectionConsumed, 10);
    return true;
}

bool ResolvePlayerThunder(const NormalAttackInput& input, std::int32_t rank,
                          const NormalAttackDraw& draw, NormalAttackResult& result)
{
    int difference=0;
    if (!CanResolve(input,difference)) return false;
    result={input.now+input.interval,0};
    const auto roll=Roll(input.minimumAttack,input.maximumAttack,draw);
    const auto attack=SignedDword(static_cast<std::uint32_t>(roll)+8u*static_cast<std::uint32_t>(rank));
    if (PhysicalHit(input,difference,rank/2,draw))
        result.hpLoss=ApplyNeutralDamage(input,difference,attack,draw,false,0);
    return true;
}

bool ResolvePlayerUpperSlash(const NormalAttackInput& input, std::int32_t rank,
                             const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolvePlayerKnightRolledSkill(input, PhysicalSkill::UpperSlash, rank, draw, result);
}

bool ResolvePlayerUpperSmash(const NormalAttackInput& input, std::int32_t rank,
                             const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolvePlayerKnightRolledSkill(input, PhysicalSkill::UpperSmash, rank, draw, result);
}

bool ResolvePlayerShieldAttack(const NormalAttackInput& input, std::int32_t rank,
                               const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolvePlayerKnightRolledSkill(input, PhysicalSkill::ShieldAttack, rank, draw, result);
}

bool ResolvePlayerInfernal(const NormalAttackInput& input, std::int32_t rank, std::int32_t stacks,
                           const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolvePlayerKnightRolledSkill(input, PhysicalSkill::Infernal, rank, draw, result, stacks);
}

bool ResolvePlayerFatalWound(const NormalAttackInput& input, std::int32_t rank,
                            const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolvePlayerKnightRolledSkill(input, PhysicalSkill::FatalWound, rank, draw, result);
}

bool ResolvePlayerFlameArrow(const NormalAttackInput& input, std::int32_t rank,
                             const NormalAttackDraw& draw, NormalAttackResult& result)
{
    int difference=0;
    if (!CanResolve(input,difference)) return false;
    result={input.now+input.interval,0};
    const auto roll=Roll(input.minimumAttack,input.maximumAttack,draw);
    const auto attack=SignedDword(static_cast<std::uint32_t>(roll)+12u*static_cast<std::uint32_t>(rank));
    if (PhysicalHit(input,difference,SignedDword(2u*static_cast<std::uint32_t>(rank)),draw))
        result.hpLoss=ApplyNeutralDamage(input,difference,attack,draw,false,2,&result.fatal,&result.rangeProtectionConsumed);
    return true;
}

bool ResolvePlayerArcherNegative(const NormalAttackInput& input, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    int difference = 0;
    if (!CanResolve(input, difference)) return false;
    result = {input.now + input.interval, 0};
    const auto attack = Roll(input.minimumAttack, input.maximumAttack, draw);
    if (PhysicalHit(input, difference, 0, draw))
        result.hpLoss = ApplyNeutralDamage(input, difference, attack, draw, false, 2, &result.fatal,
                                           &result.rangeProtectionConsumed);
    return true;
}

bool ResolvePlayerTranscendental(const NormalAttackInput& input, std::int32_t rank,
                                 const NormalAttackDraw& draw, NormalAttackResult& result)
{
    int difference=0;
    if (!CanResolve(input,difference)) return false;
    result={input.now+input.interval,0};
    const auto roll=Roll(input.minimumAttack,input.maximumAttack,draw);
    const auto attack=SignedDword(static_cast<std::uint32_t>(roll)+150u+50u*static_cast<std::uint32_t>(rank));
    if (PhysicalHit(input,difference,SignedDword(2u*static_cast<std::uint32_t>(rank)),draw))
        result.hpLoss=ApplyNeutralDamage(input,difference,attack,draw,false,0,&result.fatal,nullptr,5);
    return true;
}

bool ResolvePlayerStunArrow(const NormalAttackInput& input, std::int32_t rank,
                            const NormalAttackDraw& draw, NormalAttackResult& result,
                            const ArcherShotStats* learnedShot)
{
    int difference = 0;
    if (!CanResolve(input, difference)) return false;
    result = {input.now + input.interval, 0};
    const auto roll = Roll(input.minimumAttack, input.maximumAttack, draw);
    const auto attack = learnedShot ? SignedDword(static_cast<std::uint32_t>(roll) +
        PhysicalSkillAttackBonus(PhysicalSkill::StunArrow, rank, draw) +
        static_cast<std::uint32_t>(ArcherShotBonus(learnedShot->rank, learnedShot->dexterity))) : 0;
    if (PhysicalHit(input, difference, PhysicalSkillHitBonus(PhysicalSkill::StunArrow, rank), draw)) {
        result.accuracyHit = true;
        result.hpLoss = ApplyNeutralDamage(input, difference, attack, draw, false, 2,
            &result.fatal, &result.rangeProtectionConsumed);
    }
    return true;
}

bool ResolvePhysicalSkillAttack(const NormalAttackInput& input, PhysicalSkill skill, std::int32_t rank,
                                const NormalAttackDraw& draw, NormalAttackResult& result,
                                const ArcherShotStats* learnedShot, std::int32_t infernalStacks)
{
    int difference = 0;
    if (!CanResolve(input, difference)) {
        return false;
    }

    result = {input.now + input.interval, 0};
    const auto roll = Roll(input.minimumAttack, input.maximumAttack, draw);
    auto attack = skill == PhysicalSkill::ShieldAttack ? static_cast<std::uint32_t>(ShieldAttackPower(roll,rank)) : skill == PhysicalSkill::Infernal ? static_cast<std::uint32_t>(InfernalAttack(roll,rank,infernalStacks)) : skill == PhysicalSkill::UpperSmash ? static_cast<std::uint32_t>(UpperSmashAttack(roll,rank)) :
        static_cast<std::uint32_t>(roll) + PhysicalSkillAttackBonus(skill, rank, draw);
    if (skill == PhysicalSkill::StunArrow) {
        attack = learnedShot ? attack + static_cast<std::uint32_t>(ArcherShotBonus(learnedShot->rank, learnedShot->dexterity)) : 0;
    }
    if (PhysicalHit(input, difference, PhysicalSkillHitBonus(skill, rank), draw)) {
        result.accuracyHit = true;
        const bool knightEdge = skill == PhysicalSkill::KnightEdge;
        if (knightEdge || skill == PhysicalSkill::ShieldAttack) result.controlHit = RollSkillControlEffect(input.attackerLevel, input.targetLevel, draw);
        const bool transcendental = skill == PhysicalSkill::Transcendental;
        const bool reportsFatal = transcendental || knightEdge || skill == PhysicalSkill::StunArrow ||
            skill == PhysicalSkill::FatalWound || skill == PhysicalSkill::UpperSmash || skill == PhysicalSkill::Infernal || skill == PhysicalSkill::ShieldAttack || skill == PhysicalSkill::FlameArrow || skill == PhysicalSkill::Negative;
        result.hpLoss = ApplyNeutralDamage(input, difference, SignedDword(attack), draw, true, -1,
                                           reportsFatal ? &result.fatal : nullptr, nullptr, transcendental ? 5 : 0);
    }
    return true;
}

} // namespace mainsvrt
