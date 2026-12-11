#include "mainsvrt/world/PlayerCombat.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/PairedPvp.h"

#include <algorithm>
#include <cassert>

namespace mainsvrt {
int PlayerTargetDefense(const CharacterProfile& target, int attackerClass)
{
    constexpr int divisors[] = {4,4,5,1,5,3,4,1,2};
    const auto type = attackerClass == 2 ? 1 : 0;
    assert(target.characterClass < 3);
    const auto defenderClass = target.characterClass;
    return target.PhysicalDefense(type) + target.properties.level / divisors[3 * type + defenderClass];
}

bool PermitsPlayerKilling(const CharacterProfile& attacker, const CharacterProfile& target,
                         std::uint32_t attackerTerrain, std::uint32_t targetTerrain)
{
    constexpr std::uint64_t protection = (std::uint64_t{0x2000} << 32) | 0x10080100u;
    if (&attacker == &target || !attacker.CanAttack() || !target.CanAttack() ||
        (attacker.magicState & protection) || attacker.properties.map != target.properties.map) return false;
    const bool attackerPk = (attacker.GeneralState() & character_state::playerKilling) != 0;
    const bool targetPk = (target.GeneralState() & character_state::playerKilling) != 0;
    return (attackerPk || targetPk) && !(attackerTerrain & (attackerPk ? 0x20000u : 0x60000u)) &&
        !(targetTerrain & (targetPk ? 0x20000u : 0x60000u));
}

bool PermitsPlayerCombat(const CharacterProfile& attacker, const CharacterProfile& target,
                         std::uint32_t attackerTerrain, std::uint32_t targetTerrain)
{
    constexpr std::uint64_t protection = (std::uint64_t{0x2000} << 32) | 0x10080100u;
    if (&attacker == &target || !attacker.CanAttack() || !target.CanAttack() ||
        (attacker.magicState & protection)) return false;
    return HasMatchingPairedPvp(attacker,target) ||
        PermitsPlayerKilling(attacker,target,attackerTerrain,targetTerrain);
}

void ApplyPlayerKillingRole(CharacterProfile& attacker)
{
    if (attacker.GeneralState() & character_state::playerKilling)
        attacker.properties.combatRole = (std::max)(attacker.properties.combatRole, std::int32_t{3});
}

void DecayPlayerCombatRole(CharacterProfile& profile, std::uint32_t terrain)
{
    auto& role = profile.properties.combatRole;
    if ((profile.GeneralState() & character_state::playerKilling) && role > 0)
        role -= terrain & 0x60000u ? 1 : (std::min)(role, std::int32_t{3});
}
} // namespace mainsvrt
