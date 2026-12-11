#include "ClientConnection.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/PlayerDeath.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include <limits>

namespace mainsvrt {

bool CClientListener::ExecuteMonsterAi3Skill(Monster& monster, std::uint32_t now)
{
    const auto* definition = monsterDefinitions_.Find(monster.definitionIndex);
    const auto index = monster.ai3Skill.Index();
    const auto* skill = skillDefinitions_.Find(-2, index);
    if (!definition || !skill) { monster.ai3Skill.Cancel(); return false; }
    if (index == monster_ai3::direct17) {
        const auto victim = FindWorldCharacter(monster.targetWorldId);
        if (!victim || !victim->loadedCharacter) { monster.ai3Skill.Cancel(); return true; }
        auto& profile = *victim->loadedCharacter;
        auto& properties = profile.properties;
        if ((profile.magicState & 0x10000000u) || (profile.GeneralState() & character_state::playerKilling)) {
            log_.Add(CLog::Error, "AI3 direct skill target has an unresolved effect or PK state. (pid:%d)", static_cast<int>(victim->characterId));
            monster.ai3Skill.Cancel(); return false;
        }
        const auto rank = monster.ai3Skill.Rank();
        monster.nextAction = monster.nextMovement = now + static_cast<std::uint32_t>(skill->delay[2]);
        monster.ai3Skill.Finish(now, static_cast<std::uint32_t>(skill->delay[1]));
        const auto dx = std::int64_t{properties.x} - monster.x;
        const auto dy = std::int64_t{properties.y} - monster.y;
        if (dx || dy) monster.direction = PackNormalizedDirection(dx, dy);
        const auto bits = properties.currentHp * 2u;
        const auto power = bits <= static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)()) ?
            static_cast<std::int32_t>(bits) : static_cast<std::int32_t>(static_cast<std::int64_t>(bits) - (std::int64_t{1} << 32));
        MonsterMagicDamageInput input{};
        input.attackerLevel = monster.level; input.targetLevel = properties.level;
        input.skillPower = power; input.alreadyScaledPower = true; input.targetHp = properties.currentHp;
        input.targetMagicState = profile.magicState; input.targetExtendedState = profile.extendedMagicState;
        input.bypassFatalAdjustment = (profile.magicState & 0x01000000u) != 0;
        auto result = PrepareMonsterMagicDamage(input);
        bool queued = true;
        if (result.positiveDamage) {
            queued = ClearFreezeOnDamage(*victim);
            if (definition->attackType == 1 && (profile.magicState & protocol::protectRangeMagicMask)) {
                queued = RemoveGroupTwoBuff(*victim, protocol::StateMarkerType::ProtectRange) && queued;
            } else if ((profile.extendedMagicState & protocol::protectionCharges58Mask) && random_.Next() % 100u < 10u) {
                queued = ConsumeProtection58(*victim) && queued;
            } else FinishMonsterMagicDamage(input, [this] { return random_.Next(); }, result);
        }
        if (result.hpLoss) {
            victim->lastDamageTick = GetTickCount();
            properties.currentHp -= result.hpLoss;
            if (!properties.currentHp) {
                CancelTrade(*victim, false);
                profile.generalState &= ~std::uint32_t{0x8004};
                profile.knockedOut = true;
                ApplyPaidDeathBuffs(profile, true);
                queued = RemovePaidDeathBuffs(*victim) && queued;
                queued = RemoveGroupTwoBuffs(*victim) && queued;
                if (GeneralState(*victim) & character_state::privateShop) queued = SetPrivateShopOpen(*victim, 0) && queued;
                queued = EndCocoonTransformation(*victim) && queued;
                const auto death = protocol::EncodeActorAction(victim->worldCharacterId, protocol::main_to_client::ActorAction::Death);
                queued = BroadcastPlayerSightPacket(*victim, death.data(), static_cast<DWORD>(death.size()), properties.x, properties.y) && queued;
                victim->revivalDeadline = tickSource_() + protocol::knockoutMarkerInitialSeconds * 1000u;
                victim->nextAttackAt = victim->revivalDeadline;
                monster.hostility.erase(victim->worldCharacterId);
            } else queued = SetResting(*victim, 0) && queued;
            queued = QueuePartyMemberHealth(*victim, profile.MaximumHp()) && queued;
        }
        const auto resultPacket = protocol::EncodeSupportSkillResult(monster_ai3::direct17, monster.id, victim->worldCharacterId, rank);
        BroadcastWorldSightPacket(monster.x, monster.y, resultPacket.data(), static_cast<DWORD>(resultPacket.size()));
        if (!queued) Retire(*victim);
        return queued;
    }
    std::vector<std::uint32_t> recipients;
    const auto radius = index == monster_ai3::area20 ? 6u : 10u;
    world_.VisitPlayersInTileSquare(monster.x, monster.y, radius, [&](std::uint32_t id) {
        const auto victim = FindWorldCharacter(id);
        if (victim && victim->loadedCharacter && victim->loadedCharacter->properties.map == monster.map) recipients.push_back(id);
    });
    for (const auto id : recipients) {
        const auto victim = FindWorldCharacter(id);
        if (!victim || !IsNormalMonsterTarget(*victim)) continue;
        const auto& profile = *victim->loadedCharacter;
        if ((profile.magicState & 0x10000000u) || (index == monster_ai3::area20 && (profile.extendedMagicState & 0x20000u)) ||
            (profile.GeneralState() & character_state::playerKilling)) {
            log_.Add(CLog::Error, "AI3 area skill target has an unresolved effect or PK state. (pid:%d)", static_cast<int>(victim->characterId));
            monster.ai3Skill.Cancel();
            return false;
        }
    }
    monster.nextAction = monster.nextMovement = now + static_cast<std::uint32_t>(skill->delay[2]);
    const auto rank = monster.ai3Skill.Rank();
    monster.ai3Skill.Finish(now, static_cast<std::uint32_t>(skill->delay[1]));
    for (const auto id : recipients) {
        const auto victim = FindWorldCharacter(id);
        if (!victim || !IsNormalMonsterTarget(*victim)) continue;
        auto& profile = *victim->loadedCharacter;
        auto& properties = profile.properties;
        MonsterMagicDamageInput input{};
        input.attackerLevel = monster.level;
        input.targetLevel = properties.level;
        input.resistance = profile.ElementalResistance(index == monster_ai3::area20 ? 0 : 4);
        input.skillPower = index == monster_ai3::area20 ? MonsterAi3GroundPower(monster.level, definition->strength) :
            MonsterAi3AreaPower(monster.level, definition->strength, definition->dexterity, definition->maximumAttack);
        input.targetHp = properties.currentHp;
        input.targetMagicState = profile.magicState;
        input.targetExtendedState = profile.extendedMagicState;
        input.bypassFatalAdjustment = (profile.magicState & 0x01000000u) != 0;
        auto result = PrepareMonsterMagicDamage(input);
        if (!result.positiveDamage) continue;
        bool queued = ClearFreezeOnDamage(*victim);
        if (definition->attackType == 1 && (profile.magicState & protocol::protectRangeMagicMask)) {
            queued = RemoveGroupTwoBuff(*victim, protocol::StateMarkerType::ProtectRange) && queued;
            if (!queued) Retire(*victim);
            continue;
        }
        if ((profile.extendedMagicState & protocol::protectionCharges58Mask) && random_.Next() % 100u < 10u) {
            queued = ConsumeProtection58(*victim) && queued;
            if (!queued) Retire(*victim);
            continue;
        }
        victim->lastDamageTick = GetTickCount();
        FinishMonsterMagicDamage(input, [this] { return random_.Next(); }, result);
        if (result.hpLoss) {
            properties.currentHp -= result.hpLoss;
            if (!properties.currentHp) {
                CancelTrade(*victim, false);
                profile.generalState &= ~std::uint32_t{0x8004};
                profile.knockedOut = true;
                ApplyPaidDeathBuffs(profile, true);
                queued = RemovePaidDeathBuffs(*victim) && queued;
                queued = RemoveGroupTwoBuffs(*victim) && queued;
                if (GeneralState(*victim) & character_state::privateShop) queued = SetPrivateShopOpen(*victim, 0) && queued;
                queued = EndCocoonTransformation(*victim) && queued;
                const auto death = protocol::EncodeActorAction(victim->worldCharacterId, protocol::main_to_client::ActorAction::Death);
                queued = BroadcastPlayerSightPacket(*victim, death.data(), static_cast<DWORD>(death.size()), properties.x, properties.y) && queued;
                victim->revivalDeadline = tickSource_() + protocol::knockoutMarkerInitialSeconds * 1000u;
                victim->nextAttackAt = victim->revivalDeadline;
                monster.hostility.erase(victim->worldCharacterId);
            } else queued = SetResting(*victim, 0) && queued;
            queued = QueuePartyMemberHealth(*victim, profile.MaximumHp()) && queued;
            const auto form = index == monster_ai3::area18 ? protocol::main_to_client::skill_effect::Form::MonsterAi3Skill18 :
                index == monster_ai3::area20 ? protocol::main_to_client::skill_effect::Form::MonsterAi3Skill20 :
                                              protocol::main_to_client::skill_effect::Form::MonsterAi3Skill19;
            const auto damage = protocol::EncodeAreaSkillDamage(static_cast<std::uint8_t>(index), monster.id, victim->worldCharacterId,
                static_cast<std::uint16_t>(result.hpLoss), 0, form);
            BroadcastWorldSightPacket(monster.x, monster.y, damage.data(), static_cast<DWORD>(damage.size()));
            if (index == monster_ai3::area20 && profile.AttachStun(tickSource_(), 10000u)) {
                const auto state = protocol::EncodePlayerMagicState(victim->worldCharacterId, profile.magicState);
                queued = BroadcastPlayerSightPacket(*victim, state.data(), static_cast<DWORD>(state.size()),
                    properties.x, properties.y) && queued;
            }
        }
        if (!queued) Retire(*victim);
    }
    const auto result = protocol::EncodeSupportSkillResult(static_cast<std::uint8_t>(index), monster.id, monster.id, rank);
    BroadcastWorldSightPacket(monster.x, monster.y, result.data(), static_cast<DWORD>(result.size()));
    return true;
}
} // namespace mainsvrt
