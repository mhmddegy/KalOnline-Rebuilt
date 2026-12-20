#include "mainsvrt/world/CocoonForm.h"

namespace mainsvrt {
namespace {

constexpr std::uint32_t rageThreshold[]{0, 34280, 137140, 308571};
constexpr std::uint32_t rageDebit[]{0, 357, 761, 857};
constexpr std::uint32_t cocoonRecoveryVisits = 180;
constexpr std::uint32_t cocoonRecoveryExperience = 10;
struct CocoonSpeciesModifiers {
    std::array<std::uint8_t, 5> wearDivisors;
    std::uint8_t movement, physical, magic, defense, rangedDefense;
};
// Original's 0x4D6090 rows. The final property29 operand has no concrete effect.
constexpr CocoonSpeciesModifiers speciesModifiers[]{
    {{{2, 4, 0, 0, 6}}, 30, 4, 1, 36, 45},
    {{{3, 3, 0, 0, 4}}, 40, 4, 1, 45, 45},
    {{{4, 2, 0, 0, 6}}, 20, 3, 1, 45, 54},
    {{{4, 3, 0, 0, 3}}, 30, 3, 1, 54, 54},
    {{{4, 6, 0, 0, 2}}, 40, 4, 1, 18, 36},
    {{{3, 4, 0, 0, 3}}, 50, 4, 1, 27, 45},
    {{{0, 6, 2, 0, 4}}, 20, 1, 4, 27, 18},
    {{{0, 4, 3, 0, 3}}, 30, 1, 4, 36, 27},
    {{{0, 4, 2, 6, 0}}, 30, 1, 3, 27, 18},
};
// Original table at 0x4D5CA8, indexed by the old grade.
constexpr std::array<std::uint32_t, 100> gradeExperience{{
    0, 7680, 9120, 11520, 14880, 19200, 24480, 30720, 37920, 46080,
    55200, 65280, 76320, 88320, 101280, 115200, 130080, 145920, 162720, 180480,
    199200, 218880, 239520, 261120, 283680, 307200, 331680, 357120, 383520, 410880,
    439200, 468480, 498720, 529920, 562080, 595200, 629280, 664320, 700320, 737280,
    775200, 814080, 853920, 894720, 936480, 979200, 1022880, 1067520, 1113120, 1159680,
    1207200, 1255680, 1305120, 1355520, 1406880, 1459200, 1512480, 1566720, 1621920, 1678080,
    1735200, 1793280, 1852320, 1912320, 1973280, 2035200, 2098080, 2161920, 2226720, 2292480,
    2359200, 2426880, 2495520, 2565120, 2635680, 2707200, 2779680, 2853120, 2927520, 3002880,
    3079200, 3156480, 3234720, 3313920, 3394080, 3475200, 3557280, 3640320, 3724320, 3809280,
    3895200, 3982080, 4069920, 4158720, 4248480, 4339200, 4430880, 4523520, 4617120, 4711680,
}};

} // namespace

static bool ResolveCocoonElement(const NormalAttackInput& input, std::int32_t baseIntelligence,
                                 std::int32_t elementalResistance, const NormalAttackDraw& draw,
                                 NormalAttackResult& result, bool tempest)
{
    if (!input.interval || !input.targetHp || input.minimumAttack > input.maximumAttack) return false;
    const auto signed32 = [](std::uint32_t bits) {
        return bits <= 0x7fffffffu ? static_cast<std::int32_t>(bits) :
            static_cast<std::int32_t>(static_cast<std::int64_t>(bits) - 0x100000000ll);
    };
    const auto elapsed = input.now >= input.nextAction ? input.interval :
        input.now + input.interval - input.nextAction;
    result = {input.now + input.interval, 0};
    auto base = input.minimumAttack;
    if (base < input.maximumAttack) {
        const auto span = static_cast<std::uint32_t>(input.maximumAttack) - static_cast<std::uint32_t>(base) + 1u;
        const auto roll = draw();
        base = signed32(static_cast<std::uint32_t>(base) + (span ? roll % span : roll));
    }
    // Both virtuals read base +48, not the equipped actor's effective attribute.
    const auto power = tempest
        ? signed32(static_cast<std::uint32_t>(baseIntelligence) + static_cast<std::uint32_t>(base / 2))
        : signed32(static_cast<std::uint32_t>(base) + static_cast<std::uint32_t>(base / 5) +
                   2u * static_cast<std::uint32_t>(baseIntelligence));
    const auto delta = signed32(static_cast<std::uint32_t>(input.attackerLevel) - static_cast<std::uint32_t>(input.targetLevel));
    const auto distance = delta < 0 ? 0u - static_cast<std::uint32_t>(delta) : static_cast<std::uint32_t>(delta);
    const auto square = signed32(static_cast<std::uint32_t>(delta) * distance);
    const auto resistance = signed32(static_cast<std::uint32_t>(elementalResistance) -
                                      static_cast<std::uint32_t>(square / 6));
    const auto percent = resistance <= 0 ? 100 : resistance >= 100 ? 0 : 100 - resistance;
    const auto adjusted = signed32(static_cast<std::uint32_t>(power) * static_cast<std::uint32_t>(percent)) / 100;
    // Unsigned pacing precedes the target's level revision. Zero secondary attack only.
    const auto paced = elapsed * static_cast<std::uint32_t>(adjusted) / input.interval;
    auto damage = signed32(paced + static_cast<std::uint32_t>(square / 4));
    if (input.attackerExtendedMagicState & 0x200u)
        damage = signed32(static_cast<std::uint32_t>(damage) + static_cast<std::uint32_t>(damage / 10));
    if (damage <= 0) return true;
    const auto fatalRoll = static_cast<std::int32_t>(1u + draw() % 100u);
    if (input.forcedFatal || input.fatalChance >= fatalRoll) {
        result.fatal = true;
        const auto multiplier = 50u + 2u * static_cast<std::uint32_t>(input.fatalPower);
        const auto bonus = signed32(multiplier * static_cast<std::uint32_t>(damage)) / 100;
        damage = signed32(static_cast<std::uint32_t>(damage) + static_cast<std::uint32_t>(bonus));
    }
    const auto loss = damage > 0 ? static_cast<std::uint32_t>(damage) : 0u;
    result.hpLoss = loss > input.targetHp ? input.targetHp : loss;
    return true;
}

bool ResolveCocoonLightningBlast(const NormalAttackInput& input, std::int32_t baseIntelligence,
                                 std::int32_t lightningResistance, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveCocoonElement(input, baseIntelligence, lightningResistance, draw, result, false);
}

bool ResolveCocoonTempest(const NormalAttackInput& input, std::int32_t baseIntelligence,
                          std::int32_t iceResistance, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveCocoonElement(input, baseIntelligence, iceResistance, draw, result, true);
}

bool CocoonGradeAllowsTier(std::uint8_t grade, std::uint8_t tier) noexcept
{
    return IsCocoonTier(tier) && (static_cast<int>(grade) - 1) / 10 >= tier;
}

bool HasCocoonRage(std::uint32_t rage, std::uint8_t tier) noexcept
{
    return IsCocoonTier(tier) && rage <= 0x7fffffffu && rage >= rageThreshold[tier];
}

bool TryDebitCocoonSkillRage(std::uint32_t rage, std::int32_t cost, std::uint32_t& remaining) noexcept
{
    const auto signedRage = rage <= 0x7fffffffu ? static_cast<std::int64_t>(rage) :
        static_cast<std::int64_t>(rage) - (std::int64_t{1} << 32);
    if (signedRage < cost) return false;
    const auto balance = rage - static_cast<std::uint32_t>(cost);
    remaining = balance <= 0x7fffffffu ? balance : 0u;
    return true;
}

std::array<ItemModifier, 3> CocoonWearModifiers(std::uint8_t grade, std::uint8_t species) noexcept
{
    std::array<ItemModifier, 3> modifiers{}; // Each original row has three nonzero divisors.
    if (!IsCocoonSpecies(species)) return modifiers;
    const auto& divisors = speciesModifiers[species].wearDivisors;
    std::size_t count = 0;
    for (std::size_t property = 0; property < divisors.size(); ++property) {
        if (divisors[property])
            modifiers[count++] = {static_cast<ItemModifierProperty>(property), grade / divisors[property] + 1};
    }
    return modifiers;
}

CocoonFormModifiers CocoonActivationModifiers(std::uint8_t tier, std::uint8_t species) noexcept
{
    if (!IsCocoonTier(tier) || !IsCocoonSpecies(species)) return {};
    const auto& row = speciesModifiers[species];
    // The concrete player has no percentage-property29 handler.
    return {{{{ItemModifierProperty::MovementSpeed, row.movement, 0, 0},
              {ItemModifierProperty::Defense, row.defense, row.rangedDefense},
              {ItemModifierProperty::PhysicalAttack, row.physical, row.physical, 0},
              {ItemModifierProperty::MagicAttack, row.magic, row.magic, 0}}},
            tier == 3 ? 4u : tier == 2 ? 2u : 1u};
}

CocoonGrowthVisit PlanCocoonGrowth(std::uint32_t recoveryVisits, std::uint32_t experience, std::uint8_t grade,
                                  std::int32_t ownerLevel, CocoonGrowthSource source) noexcept
{
    if (grade >= gradeExperience.size()) return {0, experience, grade};
    std::uint32_t gain = 1;
    if (source == CocoonGrowthSource::Recovery) {
        if (++recoveryVisits < cocoonRecoveryVisits) return {recoveryVisits, experience, grade};
        recoveryVisits -= cocoonRecoveryVisits;
        gain = cocoonRecoveryExperience;
    } else if (ownerLevel > 20) {
        gain = static_cast<std::uint32_t>((ownerLevel - 11) / 10 + 1);
    }
    const auto total = experience + gain;
    const auto threshold = gradeExperience[grade];
    if (total < threshold) return {recoveryVisits, total, grade, true};
    if (ownerLevel <= grade) return {recoveryVisits, experience, grade};
    return {recoveryVisits, total - threshold, static_cast<std::uint8_t>(grade + 1), true};
}

CocoonRageVisit PlanCocoonRageVisit(std::uint8_t tier, std::uint32_t rage, std::uint32_t deadline,
                                  std::uint32_t now) noexcept
{
    if (!IsCocoonTier(tier) || now < deadline) return {};
    if (!rage || rage > 0x7fffffffu) return {CocoonRageVisit::Action::Exit};
    const auto debit = rageDebit[tier];
    const auto remaining = rage > debit ? rage - debit : 0u;
    return {CocoonRageVisit::Action::Drain, remaining, now + (remaining ? 5000u : 60000u)};
}

} // namespace mainsvrt
