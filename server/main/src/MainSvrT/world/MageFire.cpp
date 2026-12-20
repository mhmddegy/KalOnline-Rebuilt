#include "mainsvrt/world/MageFire.h"

#include <algorithm>
#include <limits>

namespace mainsvrt {
namespace {

std::int32_t Signed(std::uint32_t value)
{
    return value <= static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)()) ?
        static_cast<std::int32_t>(value) : static_cast<std::int32_t>(std::int64_t{value} - (std::int64_t{1} << 32));
}

std::int32_t Product(std::int32_t a, std::int32_t b)
{
    return Signed(static_cast<std::uint32_t>(a) * static_cast<std::uint32_t>(b));
}

} // namespace

std::uint32_t MageFireInterval(int firstDelay, int secondDelay, std::int32_t timingRank)
{
    const auto reduction = 5u * timingRank * static_cast<std::uint32_t>(firstDelay) / 100u;
    return static_cast<std::uint32_t>(firstDelay) + static_cast<std::uint32_t>(secondDelay) - reduction;
}

std::int32_t MageFireMpCost(int base, std::int32_t rank)
{
    return Signed(static_cast<std::uint32_t>(base) + static_cast<std::uint32_t>(rank / 4));
}

enum class MageElementFormula { Fire, Ice, Lightning, Shock, Spark, WideIce, WideFire, FireExplosion, IceLance, CallLightning, SpiritBlast, ThunderLightning };

static bool ResolveMageElement(const MageFireInput& input, std::int32_t passiveRank, MageElementFormula formula,
                               const NormalAttackDraw& draw, NormalAttackResult& result, std::int32_t lightningRank = -1)
{
    if (!input.interval || !input.targetHp || !draw) return false;
    const auto effective = input.now >= input.nextAction ? input.interval :
        input.now + input.interval - input.nextAction;
    result.nextAction = input.now + input.interval;
    result.hpLoss = 0;

    auto magic = input.minimumMagic;
    if (magic < input.maximumMagic) {
        const auto span = static_cast<std::uint32_t>(input.maximumMagic) - static_cast<std::uint32_t>(magic) + 1u;
        const auto value = draw();
        magic = Signed(static_cast<std::uint32_t>(magic) + (span ? value % span : value));
    }
    const auto levelPart = Product(3, input.attackerLevel) / 2;
    std::int32_t bonus;
    if (formula == MageElementFormula::Shock) {
        const auto level = Product(5, input.attackerLevel) / 3;
        const auto lowerRank = Product(Product(6, input.rank), input.intelligence) / 4;
        const auto upperRank = Product(Product(11, input.rank), input.intelligence) / 3;
        const auto lower = (std::min)(Signed(static_cast<std::uint32_t>(Signed(static_cast<std::uint32_t>(level) + static_cast<std::uint32_t>(lowerRank)) / 2) + 50u),
                                      Signed(60u * static_cast<std::uint32_t>(input.rank) + 200u));
        const auto upper = (std::min)(Signed(static_cast<std::uint32_t>(Signed(static_cast<std::uint32_t>(level) + static_cast<std::uint32_t>(upperRank)) / 2) + 150u + 20u * static_cast<std::uint32_t>(passiveRank)),
                                      Signed(200u * static_cast<std::uint32_t>(input.rank) + 200u));
        bonus = lower;
        if (lower < upper) {
            const auto span = static_cast<std::uint32_t>(upper) - static_cast<std::uint32_t>(lower) + 1u;
            const auto value = draw();
            bonus = Signed(static_cast<std::uint32_t>(lower) + (span ? value % span : value));
        }
    } else if (formula == MageElementFormula::ThunderLightning) {
        const auto common=Signed(static_cast<std::uint32_t>(levelPart)+20u*static_cast<std::uint32_t>(passiveRank));
        const auto intelligence=Product(3,input.intelligence)/2;
        const auto lowerPart=Product(Product(intelligence,input.rank),5)/3/2;
        const auto upperPart=Product(Product(intelligence,input.rank),10)/2/2;
        const auto lower=(std::min)(Signed(static_cast<std::uint32_t>(common)+static_cast<std::uint32_t>(lowerPart)+360u),
                                    Signed(456u+154u*static_cast<std::uint32_t>(input.rank)));
        const auto upper=(std::min)(Signed(static_cast<std::uint32_t>(common)+static_cast<std::uint32_t>(upperPart)+700u),
                                    Signed(900u+300u*static_cast<std::uint32_t>(input.rank)));
        bonus=lower;
        if (lower<upper) {
            const auto span=static_cast<std::uint32_t>(upper)-static_cast<std::uint32_t>(lower)+1u;
            const auto value=draw();
            bonus=Signed(static_cast<std::uint32_t>(lower)+(span ? value%span : value));
        }
    } else if (formula == MageElementFormula::CallLightning) {
        const auto common=Signed(static_cast<std::uint32_t>(levelPart)+20u*static_cast<std::uint32_t>(passiveRank));
        const auto lowerPart=Product(Product(2,input.rank),input.intelligence)/7/2;
        const auto upperPart=Product(Product(10,input.rank),input.intelligence)/2/2;
        const auto lower=(std::min)(Signed(static_cast<std::uint32_t>(common)+static_cast<std::uint32_t>(lowerPart)+320u),
                                    Signed(static_cast<std::uint32_t>(input.rank)+450u));
        const auto upper=(std::min)(Signed(static_cast<std::uint32_t>(common)+static_cast<std::uint32_t>(upperPart)+320u),
                                    Signed(200u*static_cast<std::uint32_t>(input.rank)+700u));
        bonus=lower;
        if (lower<upper) {
            const auto span=static_cast<std::uint32_t>(upper)-static_cast<std::uint32_t>(lower)+1u;
            const auto value=draw();
            bonus=Signed(static_cast<std::uint32_t>(lower)+(span ? value%span : value));
        }
    } else if (formula == MageElementFormula::Lightning || formula == MageElementFormula::Spark) {
        const auto prerequisiteRank = formula == MageElementFormula::Spark ? lightningRank : input.rank;
        const auto rankPart = Product(Product(2, prerequisiteRank), input.intelligence) / 16;
        const auto base = Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(rankPart)) / 2;
        const auto lower = (std::min)(base, Signed(12u * static_cast<std::uint32_t>(prerequisiteRank) + 30u));
        const auto upper = (std::min)(Signed(static_cast<std::uint32_t>(base) + 20u * static_cast<std::uint32_t>(passiveRank)),
                                      Signed(12u * static_cast<std::uint32_t>(prerequisiteRank) + 180u));
        bonus = prerequisiteRank < 0 ? 0 : lower;
        if (prerequisiteRank >= 0 && lower < upper) {
            const auto span = static_cast<std::uint32_t>(upper) - static_cast<std::uint32_t>(lower) + 1u;
            const auto value = draw();
            bonus = Signed(static_cast<std::uint32_t>(lower) + (span ? value % span : value));
        }
        if (formula == MageElementFormula::Spark && prerequisiteRank >= 0) {
            const auto lowPart = Product(Product(3, input.rank), input.intelligence) / 10 / 2;
            const auto highPart = Product(Product(5, input.rank), input.intelligence) / 8 / 2;
            const auto low = (std::min)(Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(lowPart) + 10u),
                                        Signed(30u * static_cast<std::uint32_t>(input.rank) + 150u));
            const auto high = (std::min)(Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(highPart) + 30u +
                                                20u * static_cast<std::uint32_t>(passiveRank) + static_cast<std::uint32_t>(bonus)),
                                         Signed(40u * static_cast<std::uint32_t>(input.rank) + 200u));
            bonus = low;
            if (low < high) {
                const auto span = static_cast<std::uint32_t>(high) - static_cast<std::uint32_t>(low) + 1u;
                const auto value = draw();
                bonus = Signed(static_cast<std::uint32_t>(low) + (span ? value % span : value));
            }
        }
    } else if (formula == MageElementFormula::WideIce) {
        const auto level = Product(5, input.attackerLevel) / 3;
        const auto rankPart = Product(Product(5, input.rank), input.intelligence) / 7;
        const auto base = Signed(static_cast<std::uint32_t>(level) + static_cast<std::uint32_t>(rankPart)) / 2;
        bonus = (std::min)(base, Signed(40u * static_cast<std::uint32_t>(input.rank) + 120u));
    } else if (formula == MageElementFormula::WideFire) {
        const auto level = Product(5, input.attackerLevel) / 3;
        const auto rankPart = Product(Product(6, input.rank), input.intelligence) / 5;
        const auto base = Signed(static_cast<std::uint32_t>(level) + static_cast<std::uint32_t>(rankPart)) / 2;
        bonus = Signed(static_cast<std::uint32_t>((std::min)(base, Signed(70u * static_cast<std::uint32_t>(input.rank) + 150u))) + 8u * static_cast<std::uint32_t>(input.rank));
    } else if (formula == MageElementFormula::SpiritBlast) {
        const auto level=Product(9,input.attackerLevel)/2;
        const auto rankPart=Product(Product(5,input.rank),input.intelligence);
        const auto base=Signed(static_cast<std::uint32_t>(level)+static_cast<std::uint32_t>(rankPart))/2;
        bonus=(std::min)(base,Signed(600u+200u*static_cast<std::uint32_t>(input.rank)));
    } else if (formula == MageElementFormula::FireExplosion) {
        const auto rankPart = Product(Product(10, input.rank), input.intelligence) / 3;
        const auto base = Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(rankPart)) / 2;
        bonus = (std::min)(Signed(static_cast<std::uint32_t>(base) + 380u),
                           Signed(150u * static_cast<std::uint32_t>(input.rank) + 500u));
    } else if (formula == MageElementFormula::IceLance) {
        const auto rankPart = Product(Product(10, input.rank), input.intelligence) / 4;
        const auto base = Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(rankPart)) / 2;
        bonus = (std::min)(Signed(static_cast<std::uint32_t>(base) + 240u),
                           Signed(150u * static_cast<std::uint32_t>(input.rank) + 400u));
    } else if (formula == MageElementFormula::Ice) {
        const auto rankPart = Product(Product(3, input.rank), input.intelligence) / 13;
        bonus = (std::min)(Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(rankPart)) / 2,
                           Signed(16u * static_cast<std::uint32_t>(input.rank) + 30u));
    } else {
        const auto rankPart = Product(Product(3, input.rank), input.intelligence) / 10;
        bonus = (std::min)(Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(rankPart)) / 2,
                           Signed(21u * static_cast<std::uint32_t>(input.rank) + 30u));
    }
    const auto power = formula == MageElementFormula::Spark && lightningRank < 0 ? 0 : Signed(static_cast<std::uint32_t>(magic) + static_cast<std::uint32_t>(bonus) +
                              (formula == MageElementFormula::Fire ? 2u * static_cast<std::uint32_t>(input.rank) : 0u));

    const auto difference = Signed(static_cast<std::uint32_t>(input.attackerLevel) - static_cast<std::uint32_t>(input.targetLevel));
    const auto absolute = difference < 0 ? 0u - static_cast<std::uint32_t>(difference) : static_cast<std::uint32_t>(difference);
    const auto quadratic = Signed(static_cast<std::uint32_t>(difference) * absolute);
    const auto resistance = (std::max)(Signed(static_cast<std::uint32_t>(input.resistance) -
                                               static_cast<std::uint32_t>(quadratic / 6)), 0);
    const auto percentage = resistance >= 100 ? 0 : 100 - resistance;
    const auto elemental = Product(power, percentage) / 100;
    const auto paced = effective * static_cast<std::uint32_t>(elemental) / input.interval;
    auto damage = Signed(paced + static_cast<std::uint32_t>(quadratic / 4));
    if (input.attackerExtendedMagicState & 0x200u)
        damage = Signed(static_cast<std::uint32_t>(damage) + static_cast<std::uint32_t>(damage / 10));
    if (damage > 0) {
        (void)draw(); //43EAC0 still rolls fatal1..100 at neutral chance0.
        result.hpLoss = (std::min)(static_cast<std::uint32_t>(damage), input.targetHp);
    }
    return true;
}

bool ResolveMageThunderLightning(const MageFireInput& input, std::int32_t passiveRank,
                                 const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, passiveRank, MageElementFormula::ThunderLightning, draw, result);
}

bool ResolveMageSpiritBlast(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, 0, MageElementFormula::SpiritBlast, draw, result);
}

bool ResolveMageFire(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, 0, MageElementFormula::Fire, draw, result);
}

bool ResolveMageLightning(const MageFireInput& input, std::int32_t passiveRank,
                          const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, passiveRank, MageElementFormula::Lightning, draw, result);
}

bool ResolveMageShock(const MageFireInput& input, std::int32_t passiveRank,
                      const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, passiveRank, MageElementFormula::Shock, draw, result);
}

bool ResolveMageSpark(const MageFireInput& input, std::int32_t passiveRank, std::int32_t lightningRank,
                      const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, passiveRank, MageElementFormula::Spark, draw, result, lightningRank);
}

bool ResolveMageIce(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, 0, MageElementFormula::Ice, draw, result);
}

bool ResolveMageWideIce(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, 0, MageElementFormula::WideIce, draw, result);
}

bool ResolveMageWideFire(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, 0, MageElementFormula::WideFire, draw, result);
}

bool ResolveMageFireExplosion(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, 0, MageElementFormula::FireExplosion, draw, result);
}

bool ResolveMageIceLance(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, 0, MageElementFormula::IceLance, draw, result);
}

bool ResolveMageCallLightning(const MageFireInput& input, std::int32_t passiveRank,
                              const NormalAttackDraw& draw, NormalAttackResult& result)
{
    return ResolveMageElement(input, passiveRank, MageElementFormula::CallLightning, draw, result);
}

} // namespace mainsvrt
