#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/MageFire.h"
#include "mainsvrt/world/MagePlayerCombat.h"
#include "mainsvrt/world/PlayerCombat.h"
#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>
#include <limits>

namespace mainsvrt {
bool CClientListener::HandleMagePlayerFire(Connection& caster, const protocol::ActiveSkillRequest& request)
{
    const auto sourceOwner = caster.loadedCharacter;
    auto& source = *sourceOwner;
    auto& properties = source.properties;
    const auto slot = protocol::FindPersistedSkillSlot(source.skills, request.index);
    const auto* skill = skillDefinitions_.Find(1, request.index);
    if (slot == source.skills.size() || !skill) return true;
    const auto abort = [&] {
        if (!skill->delay[0]) return true;
        const auto packet = protocol::EncodeActorAction(caster.worldCharacterId,
            protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(caster, packet.data(), static_cast<DWORD>(packet.size()),
                                           properties.x, properties.y);
    };
    const auto rank = source.skills[slot].level;
    const bool iceLance = request.index == mage_skill::iceLance;
    const bool ice = request.index == mage_skill::ice || iceLance;
    const bool lightning = request.index == mage_skill::lightning;
    const bool shock = request.index == mage_skill::shock;
    const bool spark = request.index == mage_skill::spark;
    const bool callLightning = request.index == mage_skill::callLightning;
    const bool explosion = request.index == mage_skill::fireExplosion;
    const bool spiritBlast = request.index == mage_skill::spiritBlast;
    const bool thunderLightning = request.index == mage_skill::thunderLightning;
    const auto cost = (spiritBlast || thunderLightning) ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost)+8u*rank) : shock ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + 6u * rank) :
        explosion || iceLance || callLightning ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + 4u * rank) :
        spark ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + rank) :
        lightning ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) +
        static_cast<std::uint32_t>(static_cast<std::int32_t>(rank) / 2)) : MageFireMpCost(skill->mpCost, rank);
    const auto target = FindRegisteredCharacter(request.targetId);
    if (!target || !source.CanAttack() || (source.GeneralState() & character_state::skillBlocked) ||
        !source.weapon.itemId || static_cast<std::int32_t>(properties.currentMp) < cost) return abort();
    const auto victimOwner = target->loadedCharacter;
    auto& victim = *victimOwner;
    auto& health = victim.properties;
    if (source.characterClass != 1 || victim.characterClass > 2) return true;
    std::uint32_t sourceTerrain = 0, targetTerrain = 0;
    if (!maps_.ReadTileAttributes(properties.map, properties.x, properties.y, sourceTerrain) ||
        !maps_.ReadTileAttributes(health.map, health.x, health.y, targetTerrain) ||
        !PermitsPlayerKilling(source, victim, sourceTerrain, targetTerrain)) return abort();

    const auto timingRank=ice || lightning || shock || spark || callLightning || spiritBlast || thunderLightning ? 0 : source.MagePassiveChannel(2);
    const auto interval = MageFireInterval(skill->delay[0], skill->delay[1], timingRank);
    if (!interval) return true; // Original malformed zero interval faults at division; outside this configured lane.
    const auto now = tickSource_();
    const auto magic = source.MagicAttack();
    const MageFireInput input{now, source.skillDeadlines[request.index], interval, properties.level, health.level,
        source.EffectiveAttribute(PlayerAttribute::Intelligence), magic.minimumMagic, magic.maximumMagic,
        PlayerElementalResistance(victim, spiritBlast ? 4 : lightning || shock || spark || callLightning || thunderLightning ? 2 : ice ? 1 : 0), rank, health.currentHp, source.extendedMagicState};
    source.skillDeadlines[request.index] = now + interval;
    const auto speed = static_cast<std::uint32_t>(source.AttackSpeed());
    caster.nextAttackAt = now + speed;
    const auto dx = std::int64_t{health.x} - properties.x, dy = std::int64_t{health.y} - properties.y;
    if (dx || dy) properties.direction = PackNormalizedDirection(dx, dy);
    NormalAttackResult result{};
    const auto draw=[this] { return random_.Next(); };
    const auto lightningSlot = protocol::FindPersistedSkillSlot(source.skills, mage_skill::lightning);
    const auto lightningRank = lightningSlot == source.skills.size() ? -1 : static_cast<std::int32_t>(source.skills[lightningSlot].level);
    if (!(thunderLightning ? ResolveMageThunderLightning(input, source.MagePassiveChannel(0),draw,result) :
          spiritBlast ? ResolveMageSpiritBlast(input,draw,result) :
        shock ? ResolveMageShock(input, source.MagePassiveChannel(0), draw, result) :
        spark ? ResolveMageSpark(input, source.MagePassiveChannel(0), lightningRank, draw, result) :
        iceLance ? ResolveMageIceLance(input, draw, result) : ice ? ResolveMageIce(input, draw, result) :
        callLightning ? ResolveMageCallLightning(input, source.MagePassiveChannel(0), draw, result) :
        lightning ? ResolveMageLightning(input, source.MagePassiveChannel(0), draw, result) :
        explosion ? ResolveMageFireExplosion(input, draw, result) :
        ResolveMageFire(input, draw, result))) return true;
    const bool lethal = result.hpLoss && result.hpLoss >= health.currentHp;
    if (lethal && (victim.GeneralState() & character_state::playerKilling) && !CanHandlePlayerKillerDeath(*target)) {
        log_.Add(CLog::Error, "Player-killer victim magic death penalty is not reconstructed. (pid:%d, target:%d)",
            static_cast<int>(caster.characterId), static_cast<int>(target->characterId));
        return true;
    }
    bool queued = true;
    if (result.hpLoss) {
        queued = ClearFreezeOnDamage(*target) && queued;
        target->lastDamageTick = GetTickCount();
        ApplyPlayerKillingRole(source);
        health.currentHp -= result.hpLoss;
        if (lethal) queued = ApplyNeutralPlayerDeath(caster, *target, now) && queued;
        else queued = SetResting(*target, 0) && queued;
        queued = QueuePartyMemberHealth(*target, victim.MaximumHp()) && queued;
    }
    // Original481040 debits after player damage/KO/shop/party health, even when paced damage is zero.
    properties.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(cost)), 0));
    const auto mp = protocol::EncodePropertyWord(protocol::character_property::currentMp,
                                                static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(caster, mp.data(), static_cast<DWORD>(mp.size()), true) && queued;
    const auto packet = protocol::EncodeSkillAttackResult(request.index, caster.worldCharacterId, request.targetId, rank,
        static_cast<std::uint16_t>(result.hpLoss), 0, result.hpLoss ? protocol::main_to_client::AttackResultFlag::Damage :
                                                                 protocol::main_to_client::AttackResultFlag::None);
    queued = BroadcastPlayerSightPacket(caster, packet.data(), static_cast<DWORD>(packet.size()), properties.x, properties.y) && queued;
    const auto iceRank = ice ? source.MagePassiveChannel(1) : 0;
    if (iceRank > 0 && RollSkillControlEffect(properties.level, health.level, draw) && victim.CanAttack()) {
        const auto previous = victim.iceSlowActive ? victim.iceSlowMagnitude : 0;
        const auto change = victim.AttachIceSlow(tickSource_(), static_cast<std::uint32_t>(iceRank));
        if (change != CharacterProfile::IceSlowChange::Rejected) {
            if (change != CharacterProfile::IceSlowChange::Refreshed) {
                victim.magicState |= std::uint64_t{2};
                const auto state = protocol::EncodePlayerMagicState(target->worldCharacterId, victim.magicState);
                queued = BroadcastPlayerSightPacket(*target, state.data(), static_cast<DWORD>(state.size()), health.x, health.y) && queued;
            }
            const ItemModifier movement{ItemModifierProperty::MovementSpeed, victim.iceSlowMagnitude - previous, 0, 0};
            queued = ApplyItemModifier(*target, victim, movement, true) && queued;
        }
    }
    return queued;
}
} // namespace mainsvrt
