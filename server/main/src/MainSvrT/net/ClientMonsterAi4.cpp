#include "ClientConnection.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/MonsterAi4Packets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/PlayerDeath.h"
#include "mainsvrt/world/SkillDefinitions.h"

namespace mainsvrt {

bool CClientListener::ExecuteMonsterAi4Skill(Monster& monster, Connection& victim, std::uint32_t now)
{
    const auto* definition = monsterDefinitions_.Find(monster.definitionIndex);
    const auto index = monster.ai4Skill.Index();
    const auto* skill = skillDefinitions_.Find(-2, index);
    if (!definition || (!skill && index != monster_ai4::physical37) || !victim.loadedCharacter) return true;
    auto& profile = *victim.loadedCharacter;
    auto& properties = profile.properties;
    monster.nextAction = monster.nextMovement = now + (skill ? static_cast<std::uint32_t>(skill->delay[2]) : 0u);
    monster.ai4Skill.Finish(now, skill ? static_cast<std::uint32_t>(skill->delay[1]) : 0u);
    const auto dx = std::int64_t{properties.x} - monster.x;
    const auto dy = std::int64_t{properties.y} - monster.y;
    if (!IsNormalMonsterTarget(victim) || properties.map != monster.map ||
        dx <= -170 || dx >= 170 || dy <= -170 || dy >= 170) return true;
    if ((profile.magicState & 0x10000000u) || (profile.GeneralState() & character_state::playerKilling)) {
        log_.Add(CLog::Error, "AI4 lightning target has an unresolved effect or PK state. (pid:%d)", static_cast<int>(victim.characterId));
        return true;
    }
    MonsterMagicDamageInput input{};
    input.attackerLevel = monster.level;
    input.targetLevel = properties.level;
    input.resistance = profile.ElementalResistance(4);
    if (index == monster_ai4::physical37) {
        const auto strength = definition->strength, dexterity = definition->dexterity;
        const auto minimum = definition->minimumAttack + (dexterity - 5) / 11 + (11 * strength - 80) / 30 +
            7 * monster.level / 10 + 1;
        const auto maximum = definition->maximumAttack + 18 * dexterity / 77 + (8 * strength - 25) / 15 + monster.level;
        input.skillPower = minimum >= maximum ? minimum : minimum + static_cast<std::int32_t>(random_.Next() %
            (static_cast<std::uint32_t>(maximum) - static_cast<std::uint32_t>(minimum) + 1u));
        input.physicalSkill = true;
        input.defense = profile.PhysicalDefense(definition->attackType);
        input.absorption = profile.PhysicalAbsorption();
    } else input.skillPower = index == monster_ai4::sparkSkill ?
        RollMonsterAi4SparkPower(monster.level, definition->intelligence, monster.ai4Skill.Rank(), [this] { return random_.Next(); }) :
        RollMonsterAi4LightningPower(monster.level, definition->intelligence, [this] { return random_.Next(); });
    input.targetHp = properties.currentHp;
    input.targetMagicState = profile.magicState;
    input.targetExtendedState = profile.extendedMagicState;
    input.bypassFatalAdjustment = (profile.magicState & 0x01000000u) != 0;
    auto result = PrepareMonsterMagicDamage(input);
    bool queued = true;
    if (result.positiveDamage) {
        queued = ClearFreezeOnDamage(victim);
        if (definition->attackType == 1 && (profile.magicState & protocol::protectRangeMagicMask)) {
            queued = RemoveGroupTwoBuff(victim, protocol::StateMarkerType::ProtectRange) && queued;
        } else if ((profile.extendedMagicState & protocol::protectionCharges58Mask) && random_.Next() % 100u < 10u) {
            queued = ConsumeProtection58(victim) && queued;
        } else {
            FinishMonsterMagicDamage(input, [this] { return random_.Next(); }, result);
        }
    }
    if (result.hpLoss) {
        victim.lastDamageTick = GetTickCount();
        properties.currentHp -= result.hpLoss;
        if (!properties.currentHp) {
            CancelTrade(victim, false);
            profile.generalState &= ~std::uint32_t{0x8004};
            profile.knockedOut = true;
            ApplyPaidDeathBuffs(profile, true);
            queued = RemovePaidDeathBuffs(victim) && queued;
            queued = RemoveGroupTwoBuffs(victim) && queued;
            if (GeneralState(victim) & character_state::privateShop) queued = SetPrivateShopOpen(victim, 0) && queued;
            queued = EndCocoonTransformation(victim) && queued;
            const auto death = protocol::EncodeActorAction(victim.worldCharacterId, protocol::main_to_client::ActorAction::Death);
            queued = BroadcastPlayerSightPacket(victim, death.data(), static_cast<DWORD>(death.size()), properties.x, properties.y) && queued;
            victim.revivalDeadline = tickSource_() + protocol::knockoutMarkerInitialSeconds * 1000u;
            victim.nextAttackAt = victim.revivalDeadline;
            monster.hostility.erase(victim.worldCharacterId);
        } else queued = SetResting(victim, 0) && queued;
    }
    const auto resultPacket = protocol::EncodeMonsterAi4SkillResult(index, monster.id, victim.worldCharacterId, 0, result.fatal ? 2 : 0);
    BroadcastWorldSightPacket(monster.x, monster.y, resultPacket.data(), static_cast<DWORD>(resultPacket.size()));
    const auto hp = protocol::EncodePropertyWord(protocol::character_property::currentHp, static_cast<std::uint16_t>(properties.currentHp));
    queued = QueueOutput(victim, hp.data(), static_cast<DWORD>(hp.size()), true) && queued;
    queued = QueuePartyMemberHealth(victim, profile.MaximumHp()) && queued;
    return queued;
}

} // namespace mainsvrt
