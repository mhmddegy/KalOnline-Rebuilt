#include "ClientConnection.h"

#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/PlayerBlocking.h"
#include "mainsvrt/world/PlayerCombat.h"
#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>

namespace mainsvrt {
bool CClientListener::HandlePlayerPhysicalSkill(Connection& attacker, const protocol::ActiveSkillRequest& request)
{
    const auto owner = attacker.loadedCharacter;
    auto& source = *owner;
    auto& position = source.properties;
    const auto slot = protocol::FindPersistedSkillSlot(source.skills, request.index);
    const bool shot=source.characterClass == 2 && request.index == archer_skill::shot;
    const bool flameArrow=source.characterClass == 2 && request.index == archer_skill::flameArrow;
    const bool negative=source.characterClass == 2 && request.index == archer_skill::negative;
    const bool stunArrow=source.characterClass == 2 && request.index == archer_skill::stunArrow;
    const bool transcendental=source.characterClass == 0 && request.index == static_cast<std::uint8_t>(PhysicalSkill::Transcendental);
    const bool fatalWound = source.characterClass == 0 && request.index == knight_skill::fatalWound;
    const bool upperSmash = source.characterClass == 0 && request.index == knight_skill::upperSmash;
    const bool infernal = source.characterClass == 0 && request.index == knight_skill::infernal;
    const bool shieldAttack = source.characterClass == 0 && request.index == knight_skill::shieldAttack;
    const auto* skill = skillDefinitions_.Find(source.characterClass, request.index);
    if (slot == source.skills.size() || !skill) return true;
    const auto abort = [&] {
        if (!skill->delay[0]) return true;
        const auto packet = protocol::EncodeActorAction(attacker.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(attacker, packet.data(), static_cast<DWORD>(packet.size()), position.x, position.y);
    };
    const auto rank = source.skills[slot].level;
    const auto cost = negative ? static_cast<std::int32_t>(2u * static_cast<std::uint32_t>(rank)) :
        static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + (shieldAttack ? 16u : shot || transcendental || infernal ? 3u : upperSmash ? 2u : 1u) * rank);
    const auto target = FindRegisteredCharacter(request.targetId);
    if (!target || !source.CanAttack() || (source.GeneralState() & character_state::skillBlocked) ||
        ((shieldAttack && !source.armor.itemIds[ArmorSlotIndex(ArmorSlot::Shield)]) || (!shieldAttack && !source.weapon.itemId)) || (infernal && (!source.EnsureModifierState() || source.modifiers.absoluteInternal36 <= 0)) ||
        static_cast<std::int32_t>(position.currentMp) < cost) return abort();
    const auto victimOwner = target->loadedCharacter;
    auto& victim = *victimOwner;
    auto& health = victim.properties;
    if (victim.characterClass > 2) return true;
    std::uint32_t sourceTerrain=0, targetTerrain=0;
    if (position.map != health.map || !maps_.ReadTileAttributes(position.map, position.x, position.y, sourceTerrain) ||
        !maps_.ReadTileAttributes(health.map, health.x, health.y, targetTerrain) ||
        !PermitsPlayerCombat(source, victim, sourceTerrain, targetTerrain)) return abort();
    const auto interval = (flameArrow || negative || infernal || shieldAttack) ? FlameArrowInterval(skill->delay[0],skill->delay[1]) : transcendental ?
        TranscendentalInterval(static_cast<std::uint32_t>(source.AttackSpeed()),
            static_cast<std::uint32_t>(skill->delay[0])+static_cast<std::uint32_t>(skill->delay[1]),rank) :
        static_cast<std::uint32_t>(skill->delay[0]) + static_cast<std::uint32_t>(skill->delay[1]) +
        ((shot || stunArrow) ? 0u - 100u * rank : static_cast<std::uint32_t>(source.AttackSpeed()));
    if (!interval) return true;
    const auto now = tickSource_();
    const auto stats = source.PhysicalAttack();
    NormalAttackInput input{now, source.skillDeadlines[request.index], interval, position.level, health.level,
        stats.hit, victim.PhysicalAttack().dodge, stats.minimumAttack, stats.maximumAttack,
        PlayerTargetDefense(victim, source.characterClass), victim.PhysicalAbsorption() + playerAttackAbsorption,
        health.currentHp, source.extendedMagicState};
    input.targetRangeProtected = (victim.magicState & protocol::protectRangeMagicMask) != 0;
    input.forcedHit = (source.magicState & protocol::cocoonFuryMagicMask) != 0;
    if (source.characterClass == 2 || transcendental || fatalWound || upperSmash || infernal || shieldAttack) {
        input.fatalChance=source.SkillInternal31(true);
        input.fatalPower=source.SkillInternal31(false);
        input.forcedFatal=(source.magicState & 0x08000000u) != 0;
    }
    source.skillDeadlines[request.index] = now + interval;
    attacker.nextAttackAt = now + static_cast<std::uint32_t>(source.AttackSpeed());
    const auto dx=std::int64_t{health.x}-position.x, dy=std::int64_t{health.y}-position.y;
    if (dx || dy) position.direction=PackNormalizedDirection(dx,dy);
    auto blocking=MonsterBlockingInput(victim,position.level,source.characterClass == 2 ? 1 : 0);
    blocking.attacker=BlockingAttacker::Player;
    const auto draw=[this] { return random_.Next(); };
    const bool blocked=ResolvePlayerBlocking(blocking,draw);
    ArcherShotStats shotStats{};
    const ArcherShotStats* learnedShot = nullptr;
    if (stunArrow) {
        const auto shotSlot = protocol::FindPersistedSkillSlot(source.skills, archer_skill::shot);
        if (shotSlot != source.skills.size()) {
            shotStats = {source.skills[shotSlot].level, source.EffectiveAttribute(PlayerAttribute::Dexterity)};
            learnedShot = &shotStats;
        }
    }
    NormalAttackResult result{now+interval,0};
    if (!blocked && !(stunArrow ? ResolvePlayerStunArrow(input,rank,draw,result,learnedShot) :
        shot ? ResolvePlayerArcherShot(input,rank,source.EffectiveAttribute(PlayerAttribute::Dexterity),draw,result) :
        flameArrow ? ResolvePlayerFlameArrow(input,rank,draw,result) :
        negative ? ResolvePlayerArcherNegative(input,draw,result) :
        transcendental ? ResolvePlayerTranscendental(input,rank,draw,result) :
        fatalWound ? ResolvePlayerFatalWound(input,rank,draw,result) :
        upperSmash ? ResolvePlayerUpperSmash(input,rank,draw,result) :
        infernal ? ResolvePlayerInfernal(input,rank,source.modifiers.absoluteInternal36,draw,result) :
        shieldAttack ? ResolvePlayerShieldAttack(input,rank,draw,result) :
        request.index == static_cast<std::uint8_t>(PhysicalSkill::UpperSlash) ? ResolvePlayerUpperSlash(input,rank,draw,result) :
        ResolvePlayerThunder(input,rank,draw,result))) return true;
    const bool lethal=result.hpLoss && result.hpLoss>=health.currentHp;
    if (lethal && (victim.GeneralState() & character_state::playerKilling) && !CanHandlePlayerKillerDeath(*target)) {
        log_.Add(CLog::Error,"Player-killer victim skill death penalty is not reconstructed. (pid:%d, target:%d)",
                 static_cast<int>(attacker.characterId),static_cast<int>(target->characterId));
        return true;
    }
    bool queued = !result.rangeProtectionConsumed || RemoveGroupTwoBuff(*target, protocol::StateMarkerType::ProtectRange);
    if (shieldAttack && result.controlHit && victim.AttachStun(tickSource_(), 3000u * static_cast<std::uint32_t>(rank))) {
        const auto state = protocol::EncodePlayerMagicState(target->worldCharacterId, victim.magicState);
        queued = BroadcastPlayerSightPacket(*target, state.data(), static_cast<DWORD>(state.size()), health.x, health.y) && queued;
    }
    if (result.hpLoss) {
        queued = ClearFreezeOnDamage(*target) && queued;
        target->lastDamageTick=GetTickCount();
        ApplyPlayerKillingRole(source);
        health.currentHp-=result.hpLoss;
        if (lethal) queued=ApplyNeutralPlayerDeath(attacker,*target,now) && queued;
        else queued=SetResting(*target,0) && queued;
        queued=QueuePartyMemberHealth(*target,victim.MaximumHp()) && queued;
    }
    if (upperSmash && result.hpLoss && source.EnsureModifierState() && source.modifiers.absoluteInternal36 < 5) {
        const ItemModifier charge{ItemModifierProperty::Internal36,1,0,1};
        queued=ApplyItemModifier(attacker,source,charge,true) && queued;
    }
    if (stunArrow && result.accuracyHit && RollSkillControlEffect(position.level, health.level, draw) &&
        victim.CanAttack() && victim.AttachStun(tickSource_(), StunArrowDurationMs(rank))) {
        const auto state = protocol::EncodePlayerMagicState(target->worldCharacterId, victim.magicState);
        queued = BroadcastPlayerSightPacket(*target, state.data(), static_cast<DWORD>(state.size()), health.x, health.y) && queued;
    }
    position.currentMp=static_cast<std::uint32_t>((std::max)(static_cast<std::int32_t>(position.currentMp-static_cast<std::uint32_t>(cost)),0));
    const auto mp=protocol::EncodePropertyWord(protocol::character_property::currentMp,static_cast<std::uint16_t>(position.currentMp));
    queued=QueueOutput(attacker,mp.data(),static_cast<DWORD>(mp.size()),true) && queued;
    if (infernal) {
        const ItemModifier charge{ItemModifierProperty::Internal36,source.modifiers.absoluteInternal36,0,1};
        queued=ApplyItemModifier(attacker,source,charge,false) && queued;
    }
    using protocol::main_to_client::AttackResultFlag;
    const auto flags=blocked ? AttackResultFlag::Block : result.fatal ? static_cast<AttackResultFlag>(
        static_cast<std::uint8_t>(AttackResultFlag::Damage) | static_cast<std::uint8_t>(AttackResultFlag::Fatal)) :
        result.hpLoss ? AttackResultFlag::Damage : AttackResultFlag::None;
    const auto resultFrame=protocol::EncodeSkillAttackResult(request.index,attacker.worldCharacterId,request.targetId,rank,
        static_cast<std::uint16_t>(result.hpLoss),0,flags);
    return BroadcastPlayerSightPacket(attacker,resultFrame.data(),static_cast<DWORD>(resultFrame.size()),position.x,position.y) && queued;
}

bool CClientListener::HandlePlayerNormalAttack(Connection& attacker, std::uint32_t targetId)
{
    const auto target = FindRegisteredCharacter(targetId);
    if (!target) return true;
    const auto sourceOwner = attacker.loadedCharacter;
    const auto victimOwner = target->loadedCharacter;
    auto& source = *sourceOwner;
    auto& victim = *victimOwner;
    if (source.characterClass > 2 || victim.characterClass > 2) return true;
    auto& position = source.properties;
    auto& health = victim.properties;
    //45C740 checks map equality after its virtual46AE50 permission decision.
    if (position.map != health.map) return true;
    std::uint32_t sourceTerrain = 0, targetTerrain = 0;
    if (!maps_.ReadTileAttributes(position.map, position.x, position.y, sourceTerrain) ||
        !maps_.ReadTileAttributes(health.map, health.x, health.y, targetTerrain) ||
        !PermitsPlayerCombat(source, victim, sourceTerrain, targetTerrain)) return true;

    const auto now = tickSource_();
    const auto stats = source.PhysicalAttack();
    const auto type = source.characterClass == 2 ? 1 : 0;
    NormalAttackInput input{now, attacker.nextAttackAt, static_cast<std::uint32_t>(source.AttackSpeed()),
        position.level, health.level, stats.hit, victim.PhysicalAttack().dodge, stats.minimumAttack, stats.maximumAttack,
        PlayerTargetDefense(victim, source.characterClass), victim.PhysicalAbsorption() + playerAttackAbsorption,
        health.currentHp, source.extendedMagicState};
    input.targetRangeProtected = (victim.magicState & protocol::protectRangeMagicMask) != 0;
    input.forcedHit = (source.magicState & protocol::cocoonFuryMagicMask) != 0;
    input.fatalChance = source.SkillInternal31(true);
    input.fatalPower = source.SkillInternal31(false);
    input.forcedFatal = (source.magicState & 0x08000000u) != 0;
    auto blocking = MonsterBlockingInput(victim, position.level, type);
    blocking.attacker = BlockingAttacker::Player;
    NormalAttackResult result{now + input.interval, 0};
    const bool blocked = ResolvePlayerBlocking(blocking, [this] { return random_.Next(); });
    if (!blocked && !ResolvePlayerNormalAttack(input, source.characterClass, [this] { return random_.Next(); }, result))
        return true;
    attacker.nextAttackAt = result.nextAction;
    const auto dx = std::int64_t{health.x} - position.x;
    const auto dy = std::int64_t{health.y} - position.y;
    if (dx || dy) position.direction = PackNormalizedDirection(dx, dy);
    const bool lethal = result.hpLoss && result.hpLoss >= health.currentHp;
    if (lethal && (victim.GeneralState() & character_state::playerKilling) && !CanHandlePlayerKillerDeath(*target)) {
        log_.Add(CLog::Error, "Player-killer victim death penalty is not reconstructed. (pid:%d, target:%d)",
            static_cast<int>(attacker.characterId), static_cast<int>(target->characterId));
        return true;
    }
    bool queued = !result.rangeProtectionConsumed || RemoveGroupTwoBuff(*target, protocol::StateMarkerType::ProtectRange);
    if (result.hpLoss) {
        queued = ClearFreezeOnDamage(*target) && queued;
        target->lastDamageTick = GetTickCount();
        ApplyPlayerKillingRole(source);
        health.currentHp -= result.hpLoss;
        if (lethal) queued = ApplyNeutralPlayerDeath(attacker, *target, now) && queued;
        else if ((victim.GeneralState() & character_state::resting) &&
            !(victim.GeneralState() & character_state::privateShop)) {
            victim.generalState &= ~character_state::resting;
            const auto rest = protocol::EncodeRestStopped(targetId);
            queued = BroadcastPlayerSightPacket(*target, rest.data(), static_cast<DWORD>(rest.size()), health.x, health.y);
        }
        queued = QueuePartyMemberHealth(*target, victim.MaximumHp()) && queued;
    }
    using protocol::main_to_client::AttackResultFlag;
    const auto flags = static_cast<AttackResultFlag>(blocked ? static_cast<unsigned>(AttackResultFlag::Block) :
        ((result.hpLoss ? static_cast<unsigned>(AttackResultFlag::Damage) : 0u) |
         (result.fatal ? static_cast<unsigned>(AttackResultFlag::Fatal) : 0u)));
    const auto packet = protocol::EncodeAttackResult(attacker.worldCharacterId, targetId,
        static_cast<std::uint16_t>(result.hpLoss), 0, flags);
    return BroadcastPlayerSightPacket(attacker, packet.data(), static_cast<DWORD>(packet.size()), position.x, position.y) && queued;
}
} // namespace mainsvrt
