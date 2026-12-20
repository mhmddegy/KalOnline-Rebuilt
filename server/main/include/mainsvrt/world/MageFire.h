#pragma once

#include "mainsvrt/world/NormalAttack.h"

namespace mainsvrt {

namespace mage_skill {
constexpr std::uint8_t protectRange = 5;
constexpr std::uint8_t fire = 2;
constexpr std::uint8_t ice = 3;
constexpr std::uint8_t lightning = 4;
constexpr std::uint8_t shock = 9;
constexpr std::uint8_t stoneShieldFirst = 17;
constexpr std::uint8_t stoneShieldLast = 21;
constexpr std::uint8_t spark = 23;
constexpr std::uint8_t haste = 26;
constexpr std::uint8_t frostBlast = 27;
constexpr std::uint8_t callLightning = 31;
constexpr std::uint8_t iceLance = 32;
constexpr std::uint8_t wideIce = 24;
constexpr std::uint8_t wideFire = 25;
constexpr std::uint8_t fireExplosion = 33;
constexpr std::uint8_t fireTiming = 14;
constexpr std::uint8_t enchantWeapon = 38;
constexpr std::uint8_t auraDefense = 39;
constexpr std::uint8_t spiritBlast = 40;
constexpr std::uint8_t thunderLightning = 42;
constexpr std::uint8_t strengthenStrength = 49;
constexpr std::uint8_t strengthenHealth = 50;
constexpr std::uint8_t strengthenDexterity = 51;
constexpr std::uint8_t strengthenIntelligence = 52;
constexpr std::uint8_t strengthenFatal = 53;
constexpr std::uint8_t purge = 54;
}

struct MageFireInput {
    std::uint32_t now;
    std::uint32_t nextAction;
    std::uint32_t interval;
    std::int32_t attackerLevel;
    std::int32_t targetLevel;
    std::int32_t intelligence;
    std::int32_t minimumMagic;
    std::int32_t maximumMagic;
    std::int32_t resistance;
    std::int32_t rank;
    std::uint32_t targetHp;
    std::uint64_t attackerExtendedMagicState = 0;
};

std::uint32_t MageFireInterval(int firstDelay, int secondDelay, std::int32_t timingRank);
std::int32_t MageFireMpCost(int base, std::int32_t rank);
// Registered class1/index2, element0, neutral fatal/secondary states; caller supplies target-specific resistance.
bool ResolveMageThunderLightning(const MageFireInput& input, std::int32_t passiveRank, const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageSpiritBlast(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageFire(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageLightning(const MageFireInput& input, std::int32_t passiveRank,
                          const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageShock(const MageFireInput& input, std::int32_t passiveRank,
                      const NormalAttackDraw& draw, NormalAttackResult& result);
// lightningRank is negative only when the Lightning skill is absent.
bool ResolveMageSpark(const MageFireInput& input, std::int32_t passiveRank, std::int32_t lightningRank,
                      const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageIce(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageWideIce(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageWideFire(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageFireExplosion(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageIceLance(const MageFireInput& input, const NormalAttackDraw& draw, NormalAttackResult& result);
bool ResolveMageCallLightning(const MageFireInput& input, std::int32_t passiveRank,
                              const NormalAttackDraw& draw, NormalAttackResult& result);

} // namespace mainsvrt
