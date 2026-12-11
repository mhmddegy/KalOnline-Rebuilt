#pragma once

#include <cstdint>

namespace mainsvrt {
struct CharacterProfile;

constexpr int playerAttackAbsorption = 15;
constexpr unsigned combatRoleNoticeTileRadius = 10;

// PK branch of46AE50 only. Duel/guild-war ownership is a separate consumer.
bool PermitsPlayerKilling(const CharacterProfile& attacker, const CharacterProfile& target,
                         std::uint32_t attackerTerrain, std::uint32_t targetTerrain);
//46AE50 shared guards, then matching paired state/identifier, then PK terrain.
bool PermitsPlayerCombat(const CharacterProfile& attacker, const CharacterProfile& target,
                        std::uint32_t attackerTerrain, std::uint32_t targetTerrain);
void ApplyPlayerKillingRole(CharacterProfile& attacker);
void DecayPlayerCombatRole(CharacterProfile& profile, std::uint32_t terrain);
int PlayerTargetDefense(const CharacterProfile& target, int attackerClass);
} // namespace mainsvrt
