#pragma once

#include <cstdint>
#include <functional>

namespace mainsvrt {

struct NormalAttackInput {
    std::uint32_t now;
    std::uint32_t nextAction;
    std::uint32_t interval;
    std::int32_t attackerLevel;
    std::int32_t targetLevel;
    std::int32_t hit;
    std::int32_t dodge;
    std::int32_t minimumAttack;
    std::int32_t maximumAttack;
    std::int32_t defense;
    std::int32_t absorption;
    std::uint32_t targetHp;
    std::uint64_t attackerExtendedMagicState = 0;
    std::uint64_t targetExtendedMagicState = 0;
    bool attackerIsMonster = false;
    bool targetIsMonster = false;
    std::int32_t fatalChance = 0;
    std::int32_t fatalPower = 0;
    bool forcedFatal = false;
    bool targetRangeProtected = false;
    bool forcedHit = false;
};

struct NormalAttackResult {
    std::uint32_t nextAction;
    std::uint32_t hpLoss;
    bool fatal = false;
    bool rangeProtectionConsumed = false;
    bool accuracyHit = false;
    bool controlHit = false;
};

using NormalAttackDraw = std::function<std::uint32_t()>;

// Static recovery of the monster-sourced, nonphysical player damage path.
// The caller performs effect removal, protective-block side effects and KO ownership.
struct MonsterMagicDamageInput {
    std::int32_t attackerLevel = 0, targetLevel = 0;
    std::int32_t resistance = 0, skillPower = 0;
    std::uint32_t targetHp = 0;
    std::uint64_t targetMagicState = 0, targetExtendedState = 0;
    std::int32_t fatalChance = 0, fatalPower = 0;
    bool forcedFatal = false;
    bool bypassFatalAdjustment = false;
    bool alreadyScaledPower = false; // Direct skill17 bypasses the external resistance-factor owner.
    bool physicalSkill = false;
    std::int32_t defense = 0, absorption = 0;
};
struct MonsterMagicDamageResult {
    std::int32_t scaledPower = 0, computedDamage = 0;
    std::uint32_t hpLoss = 0;
    bool positiveDamage = false, fatal = false;
};
MonsterMagicDamageResult PrepareMonsterMagicDamage(const MonsterMagicDamageInput& input);
// Call only after the caller has applied effect removals and protective gates.
void FinishMonsterMagicDamage(const MonsterMagicDamageInput& input, const NormalAttackDraw& draw,
                              MonsterMagicDamageResult& result);
// Direct monster-sourced physical damage bypasses accuracy and attack-roll draws.
bool ResolveMonsterDirectDamage(const NormalAttackInput& input, std::int32_t power,
                                const NormalAttackDraw& draw, NormalAttackResult& result);

// Resolves an eligible attack with no fatal, block, or secondary modifiers.
// A supported swing sets the next action even when its HP loss is zero.
bool ResolveNormalAttack(const NormalAttackInput& input, const NormalAttackDraw& draw, NormalAttackResult& result);
struct MonsterPlayerSwing {
    NormalAttackResult result{};
    std::int32_t rolledAttack = 0;
    bool positiveDamage = false;
};
// Split the physical player-damage owner at its effect/protection callbacks.
bool PrepareMonsterPlayerSwing(const NormalAttackInput& input, const NormalAttackDraw& draw, MonsterPlayerSwing& swing);
void FinishMonsterPlayerSwing(const NormalAttackInput& input, const NormalAttackDraw& draw, MonsterPlayerSwing& swing);
// Player pair: no monster-level damage correction; class0 adds30%, then the
// signed2% per level (clamped10) after the neutral fatal draw and before HP clamp.
bool ResolvePlayerNormalAttack(const NormalAttackInput& input, int attackerClass, const NormalAttackDraw& draw,
                              NormalAttackResult& result);
bool ResolveThunderAttack(const NormalAttackInput& input, std::int32_t rank, const NormalAttackDraw& draw,
                          NormalAttackResult& result);
bool ResolveArcherShot(const NormalAttackInput& input, std::int32_t rank, std::int32_t dexterity,
                       const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolvePlayerArcherShot(const NormalAttackInput& input, std::int32_t rank, std::int32_t dexterity,
                             const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolvePlayerThunder(const NormalAttackInput& input, std::int32_t rank,
                          const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolvePlayerUpperSlash(const NormalAttackInput& input, std::int32_t rank,
                             const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolvePlayerFlameArrow(const NormalAttackInput& input, std::int32_t rank,
                             const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolvePlayerArcherNegative(const NormalAttackInput& input, const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolvePlayerTranscendental(const NormalAttackInput& input, std::int32_t rank,
                                 const NormalAttackDraw& draw, NormalAttackResult& result);
enum class CocoonPhysicalSkill { FatalBlow, Demolition };
bool ResolveCocoonPhysicalSkill(const NormalAttackInput& input, CocoonPhysicalSkill skill, std::int32_t baseStrength,
                                const NormalAttackDraw& draw, NormalAttackResult& result);

} // namespace mainsvrt
