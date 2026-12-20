#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/CharacterExperience.h"
#include "mainsvrt/world/CocoonForm.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/world/PartyExperience.h"
#include "mainsvrt/world/PlayerCombat.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>

namespace mainsvrt {
namespace {

constexpr std::uint32_t monsterRecoveryDelay = 20000;
constexpr std::uint32_t monsterCorpseLifetime = 10000;
constexpr std::uint32_t guildWarTerrain = 0x100000;

} // namespace

bool CClientListener::HandleNormalAttack(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    protocol::AttackRequest request{};
    if (!protocol::DecodeAttackRequest(row, data, size, request)) {
        return true;
    }
    if (client.entryProtected) {
        ClearEntryProtection(client, tickSource_());
    }
    auto& profile = *client.loadedCharacter;
    auto& properties = profile.properties;
    if (!profile.CanAttack() || (profile.magicState & 0x100u) ||
        (profile.GeneralState() & character_state::resting) ||
        !profile.weapon.itemId || profile.weapon.attackSpeed <= 0) {
        return true;
    }
    if (request.targetKind == protocol::client_to_main::AttackTargetKind::Player)
        return HandlePlayerNormalAttack(client, request.targetId);
    if (request.targetKind != protocol::client_to_main::AttackTargetKind::Monster) return true;

    auto* target = world_.FindMonster(request.targetId);
    if (!target || target->IsCorpse() || target->map != properties.map ||
        !maps_.IsTileAvailable(target->map, target->x, target->y, guildWarTerrain)) {
        return true;
    }
    const CMonsterDefinitions::Definition* definition = nullptr;
    if (!SupportsMonsterCombat(*target, properties.level, definition)) {
        return true;
    }

    const auto stats = profile.PhysicalAttack();
    const auto dodge = definition ? definition->dodge + definition->dexterity / 3 : 0;
    const auto defense = definition ? definition->meleeDefense : 0;
    const auto absorption = definition ? definition->absorption : 0;
    NormalAttackInput input{tickSource_(), client.nextAttackAt, static_cast<std::uint32_t>(profile.AttackSpeed()),
                                  properties.level, target->level, stats.hit, dodge,
                                  stats.minimumAttack, stats.maximumAttack, defense, absorption, target->currentHp, profile.extendedMagicState, 0, false, true};
    input.forcedHit = (profile.magicState & protocol::cocoonFuryMagicMask) != 0;
    input.fatalChance = profile.SkillInternal31(true);
    input.fatalPower = profile.SkillInternal31(false);
    input.forcedFatal = (profile.magicState & 0x08000000u) != 0;
    NormalAttackResult result{};
    if (!ResolveNormalAttack(input, [this] { return random_.Next(); }, result)) {
        return true;
    }
    client.nextAttackAt = result.nextAction;
    FaceMonster(client, *target);
    const bool damageQueued = ApplyMonsterAttack(client, *target, definition, result.hpLoss, 0, result.fatal);
    using protocol::main_to_client::AttackResultFlag;
    const auto flags = static_cast<AttackResultFlag>((result.hpLoss ? static_cast<unsigned>(AttackResultFlag::Damage) : 0u) |
        (result.fatal ? static_cast<unsigned>(AttackResultFlag::Fatal) : 0u));
    const auto attack = protocol::EncodeAttackResult(client.worldCharacterId, request.targetId,
                                                      static_cast<std::uint16_t>(result.hpLoss), 0, flags);
    return BroadcastPlayerSightPacket(client, attack.data(), static_cast<DWORD>(attack.size()), properties.x, properties.y) &&
        damageQueued;
}

bool CClientListener::HandleKnightSacrifice(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& source=*client.loadedCharacter;
    auto& position=source.properties;
    const auto slot=protocol::FindPersistedSkillSlot(source.skills,request.index);
    if (slot==source.skills.size() || !skillDefinitions_.Find(source.characterClass,request.index)) return true;
    const auto rank=static_cast<std::int32_t>(source.skills[slot].level);
    const auto effect=PlanKnightSacrifice(static_cast<std::int32_t>(source.MaximumHp()),rank);
    const auto target=request.targetKind==protocol::client_to_main::AttackTargetKind::Player ? FindRegisteredCharacter(request.targetId) : nullptr;
    if (!target || !target->loadedCharacter || target.get()==&client || !source.CanAttack() || !target->loadedCharacter->CanAttack() ||
        target->loadedCharacter->properties.map!=position.map || (source.GeneralState() & character_state::skillBlocked) ||
        !source.weapon.itemId || static_cast<std::int32_t>(position.currentHp)<=effect.cost) {
        const auto abort=protocol::EncodeActorAction(client.worldCharacterId,protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client,abort.data(),static_cast<DWORD>(abort.size()),position.x,position.y);
    }
    auto& recipient=*target->loadedCharacter;
    auto& hp=recipient.properties.currentHp;
    const auto maximum=recipient.MaximumHp();
    hp=static_cast<std::uint32_t>((std::min)(static_cast<std::int32_t>(hp+static_cast<std::uint32_t>(effect.heal)),static_cast<std::int32_t>(maximum)));
    const auto targetNotice=protocol::EncodePropertyWord(protocol::character_property::currentHp,static_cast<std::uint16_t>(hp));
    bool queued=QueueOutput(*target,targetNotice.data(),static_cast<DWORD>(targetNotice.size()),true);
    queued=QueuePartyMemberHealth(*target,maximum) && queued;
    position.currentHp-=static_cast<std::uint32_t>(effect.cost);
    const auto sourceNotice=protocol::EncodePropertyWord(protocol::character_property::currentHp,static_cast<std::uint16_t>(position.currentHp));
    queued=QueueOutput(client,sourceNotice.data(),static_cast<DWORD>(sourceNotice.size()),true) && queued;
    queued=QueuePartyMemberHealth(client,source.MaximumHp()) && queued;
    const auto result=protocol::EncodeSupportSkillResult(request.index,client.worldCharacterId,target->worldCharacterId,static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client,result.data(),static_cast<DWORD>(result.size()),position.x,position.y) && queued;
}

bool CClientListener::HandleKnightDash(Connection& client, const protocol::ActiveSkillRequest& request)
{
    using protocol::client_to_main::AttackTargetKind;
    auto& source=*client.loadedCharacter;
    auto& position=source.properties;
    const auto slot=protocol::FindPersistedSkillSlot(source.skills,request.index);
    const auto* skill=skillDefinitions_.Find(source.characterClass,request.index);
    if (slot==source.skills.size() || !skill) return true;
    const auto rank=static_cast<std::uint32_t>(source.skills[slot].level);
    const auto cost=static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost)+4u*rank);
    const auto abort=[&] {
        const auto packet=protocol::EncodeActorAction(client.worldCharacterId,protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client,packet.data(),static_cast<DWORD>(packet.size()),position.x,position.y);
    };
    if (!source.CanAttack() || (source.GeneralState() & character_state::skillBlocked) || !source.weapon.itemId ||
        static_cast<std::int32_t>(position.currentMp)<cost) return abort();
    const auto draw=[this] { return random_.Next(); };
    const auto duration=1000u*(rank+1u);
    bool queued=true;
    if (request.targetKind==AttackTargetKind::Monster) {
        auto* target=world_.FindMonster(request.targetId);
        constexpr std::uint64_t permissionMask=0x200010000100ull;
        const CMonsterDefinitions::Definition* definition=nullptr;
        if (!target || !target->currentHp || target->map!=position.map || (source.magicState & permissionMask) ||
            !maps_.IsTileAvailable(target->map,target->x,target->y,guildWarTerrain)) return abort();
        if (!SupportsMonsterCombat(*target,position.level,definition)) return true;
        if (RollSkillControlEffect(position.level,target->level,draw)) {
            const auto changed=target->AttachStun(tickSource_(),duration);
            if (changed==MonsterEffectChange::Added || changed==MonsterEffectChange::Reactivated) {
                const auto state=protocol::EncodeMonsterMagicState(target->id,target->MagicState());
                BroadcastWorldSightPacket(target->x,target->y,state.data(),static_cast<DWORD>(state.size()));
            }
        }
        queued=ApplyMonsterAttack(client,*target,definition,0,0) && queued;
    } else if (request.targetKind==AttackTargetKind::Player) {
        const auto target=FindRegisteredCharacter(request.targetId);
        if (!target || !target->loadedCharacter) return abort();
        auto& victim=*target->loadedCharacter;
        std::uint32_t sourceTerrain=0,targetTerrain=0;
        if (!victim.CanAttack() || position.map!=victim.properties.map ||
            !maps_.ReadTileAttributes(position.map,position.x,position.y,sourceTerrain) ||
            !maps_.ReadTileAttributes(victim.properties.map,victim.properties.x,victim.properties.y,targetTerrain) ||
            !PermitsPlayerCombat(source,victim,sourceTerrain,targetTerrain)) return abort();
        if (RollSkillControlEffect(position.level,victim.properties.level,draw) && victim.AttachStun(tickSource_(),duration)) {
            const auto state=protocol::EncodePlayerMagicState(target->worldCharacterId,victim.magicState);
            queued=BroadcastPlayerSightPacket(*target,state.data(),static_cast<DWORD>(state.size()),
                victim.properties.x,victim.properties.y) && queued;
        }
        // Player virtual +0x50 may own additional behavior; see Dash evidence note.
    } else return abort();
    position.currentMp=static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(position.currentMp-static_cast<std::uint32_t>(cost)),0));
    const auto mana=protocol::EncodePropertyWord(protocol::character_property::currentMp,static_cast<std::uint16_t>(position.currentMp));
    queued=QueueOutput(client,mana.data(),static_cast<DWORD>(mana.size()),true) && queued;
    const auto result=protocol::EncodeSupportSkillResult(request.index,client.worldCharacterId,request.targetId,static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client,result.data(),static_cast<DWORD>(result.size()),position.x,position.y) && queued;
}

bool CClientListener::HandleKnightTaunt(Connection& client, const protocol::ActiveSkillRequest& request)
{
    using protocol::client_to_main::AttackTargetKind;
    if (request.targetKind != AttackTargetKind::Monster) return true;

    auto& profile = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, request.index);
    const auto* skill = skillDefinitions_.Find(profile.characterClass, request.index);
    if (slot == profile.skills.size() || !skill) return true;

    const auto rank = profile.skills[slot].level;
    const auto effect = PlanKnightTaunt(request.index, skill->mpCost, rank);
    auto& properties = profile.properties;
    auto* target = world_.FindMonster(request.targetId);
    constexpr std::uint64_t attackPermissionMask = 0x200010000100ull;
    if (!target || !target->currentHp ||
        target->map != properties.map || !profile.CanAttack() || (profile.GeneralState() & character_state::skillBlocked) ||
        (profile.magicState & attackPermissionMask) ||
        !profile.weapon.itemId || static_cast<std::int32_t>(properties.currentMp) < effect.mpCost ||
        !maps_.IsTileAvailable(target->map, target->x, target->y, guildWarTerrain)) return true;

    if (IsRealMonsterRace(target->race)) {
        const auto threat = MonsterContribution(effect.threat, 0, profile.MonsterHostilityPercent());
        if (!RecordMonsterHostility(*target,client.worldCharacterId,threat)) return false;
    } else if (target->race != monster_race::inactive) {
        return true;
    }

    const auto remainingMp = static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(effect.mpCost));
    properties.currentMp = static_cast<std::uint32_t>((std::max)(remainingMp, 0));
    const auto mp = protocol::EncodePropertyWord(protocol::character_property::currentMp,
                                                 static_cast<std::uint16_t>(properties.currentMp));
    const bool queued = QueueOutput(client,mp.data(),static_cast<DWORD>(mp.size()),true);
    const auto result = protocol::EncodeSupportSkillResult(request.index,client.worldCharacterId,target->id,
                                                           static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client,result.data(),static_cast<DWORD>(result.size()),properties.x,properties.y) &&
        queued;
}

bool CClientListener::HandleBehead(Connection& client, const protocol::ActiveSkillRequest& request)
{
    using protocol::main_to_client::ActorAction;
    auto& profile = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, request.index);
    if (slot == profile.skills.size() || !profile.CanAttack() || !profile.weapon.itemId) {
        return true;
    }

    // The original decodes the kind byte but resolves the following DWORD exclusively as a monster ID.
    const auto* corpse = world_.FindMonster(request.targetId);
    auto& properties = profile.properties;
    if (!corpse || !corpse->IsCorpse() || corpse->map != properties.map) {
        return true;
    }

    const auto maxHp = profile.MaximumHp();
    const auto maxMp = profile.MaximumMp();
    properties.currentHp = static_cast<std::uint32_t>((std::min)(std::uint64_t{maxHp},
        std::uint64_t{properties.currentHp} + maxHp / 10));
    const auto hp = protocol::EncodePropertyWord(protocol::character_property::currentHp,
        static_cast<std::uint16_t>(properties.currentHp));
    bool queued = QueueOutput(client, hp.data(), static_cast<DWORD>(hp.size()), true);
    queued = QueuePartyMemberHealth(client, maxHp) && queued;

    properties.currentMp = static_cast<std::uint32_t>((std::min)(std::uint64_t{maxMp},
        std::uint64_t{properties.currentMp} + maxMp / 10));
    const auto mp = protocol::EncodePropertyWord(protocol::character_property::currentMp,
        static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mp.data(), static_cast<DWORD>(mp.size()), true) && queued;

    FaceMonster(client, *corpse);
    const auto skill = protocol::EncodeSupportSkillResult(request.index, client.worldCharacterId, corpse->id,
        static_cast<std::uint8_t>(profile.skills[slot].level));
    queued = BroadcastPlayerSightPacket(client, skill.data(), static_cast<DWORD>(skill.size()), properties.x, properties.y) && queued;
    const auto finish = protocol::EncodeActorAction(corpse->id, ActorAction::Beheaded);
    BroadcastWorldSightPacket(corpse->x, corpse->y, finish.data(), static_cast<DWORD>(finish.size()));
    RemoveGeneratedMonster(*corpse);
    return queued;
}

bool CClientListener::HandleArcherFatalChance(Connection& client)
{
    auto& profile = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, archer_skill::fatalChance);
    const auto* skill = skillDefinitions_.Find(profile.characterClass, archer_skill::fatalChance);
    auto& properties = profile.properties;
    if (slot == profile.skills.size() || !skill || !profile.CanAttack() || !profile.weapon.itemId ||
        (profile.GeneralState() & character_state::skillBlocked) ||
        static_cast<std::int32_t>(properties.currentMp) < skill->mpCost) return true;
    const auto rank = profile.skills[slot].level;
    bool queued = AttachGroupTwoBuff(client, protocol::StateMarkerType::ArcherFatalChance, 900000, rank);
    properties.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(skill->mpCost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp,
        static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(archer_skill::fatalChance, client.worldCharacterId,
        client.worldCharacterId, static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()),
        properties.x, properties.y) && queued;
}

bool CClientListener::HandleKnightProtect(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& caster = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(caster.skills, request.index);
    const auto* definition = skillDefinitions_.Find(caster.characterClass, request.index);
    if (slot == caster.skills.size() || !definition || !caster.CanAttack() || !caster.weapon.itemId ||
        (caster.GeneralState() & character_state::skillBlocked) || !client.partyId) return true;

    // The target-kind byte is consumed by the common reader. Protect selects a player by the DWORD alone.
    const auto target = FindRegisteredCharacter(request.targetId);
    if (!target || target.get() == &client || target->partyId != client.partyId || !target->loadedCharacter) return true;
    auto& recipient = *target->loadedCharacter;
    if (!recipient.CanAttack() || recipient.properties.map != caster.properties.map) return true;
    const auto rank = caster.skills[slot].level;
    const auto effect = PlanKnightProtect(definition->mpCost, rank);
    auto& properties = caster.properties;
    if (static_cast<std::int32_t>(properties.currentMp) < effect.mpCost) return true;

    bool queued = AttachGroupTwoBuff(*target, protocol::StateMarkerType::KnightProtect, effect.durationMs, effect.threatPercent);
    properties.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(effect.mpCost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp,
        static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(request.index, client.worldCharacterId, target->worldCharacterId,
        static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()),
        properties.x, properties.y) && queued;
}

bool CClientListener::HandleWildSkill(Connection& client, std::uint8_t index)
{
    auto& profile = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, index);
    const auto* skill = skillDefinitions_.Find(profile.characterClass, index);
    auto& properties = profile.properties;
    if (slot == profile.skills.size() || !skill || !profile.CanAttack() || !profile.weapon.itemId ||
        (profile.GeneralState() & character_state::skillBlocked) ||
        static_cast<std::int32_t>(properties.currentMp) < skill->mpCost) return true;

    const bool accuracy = profile.characterClass == 0;
    const auto type = accuracy ? protocol::StateMarkerType::WildAccuracy : protocol::StateMarkerType::WildStrength;
    bool queued = AttachGroupTwoBuff(client, type, 900000, accuracy ? 3 : 5);
    properties.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(skill->mpCost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp,
        static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(index, client.worldCharacterId, client.worldCharacterId,
        static_cast<std::uint8_t>(profile.skills[slot].level));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()),
        properties.x, properties.y) && queued;
}

bool CClientListener::HandleKnightReinforceDefense(Connection& client, std::uint8_t index)
{
    auto& profile = *client.loadedCharacter;
    auto& properties = profile.properties;
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, index);
    const auto* skill = skillDefinitions_.Find(profile.characterClass, index);
    if (slot == profile.skills.size() || !skill) return true;
    const auto rank = static_cast<std::uint32_t>(profile.skills[slot].level);
    const auto cost = static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + 20u * rank);
    if (!profile.CanAttack() || !profile.weapon.itemId || (profile.GeneralState() & character_state::skillBlocked) ||
        static_cast<std::int32_t>(properties.currentMp) < cost) return true;
    bool queued = AttachGroupTwoBuff(client, protocol::StateMarkerType::ReinforceDefense, 1200000u,
                                     static_cast<std::int32_t>(rank));
    properties.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(cost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp,
        static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(index, client.worldCharacterId, client.worldCharacterId,
        static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()),
        properties.x, properties.y) && queued;
}

bool CClientListener::HandleKnightChangeVitality(Connection& client, std::uint8_t index)
{
    auto& profile=*client.loadedCharacter;
    auto& position=profile.properties;
    const auto slot=protocol::FindPersistedSkillSlot(profile.skills,index);
    if (slot==profile.skills.size() || !skillDefinitions_.Find(profile.characterClass,index)) return true;
    const auto rank=static_cast<std::int32_t>(profile.skills[slot].level);
    const auto effect=PlanKnightChangeVitality(static_cast<std::int32_t>(profile.MaximumMp()),
        static_cast<std::int32_t>(position.currentMp),rank);
    bool queued=true;
    if (profile.CanAttack() && profile.weapon.itemId && !(profile.GeneralState() & character_state::skillBlocked) &&
        static_cast<std::int32_t>(position.currentMp)>effect.threshold) {
        const auto maximum=profile.MaximumHp();
        position.currentHp=static_cast<std::uint32_t>((std::min)(
            static_cast<std::int32_t>(position.currentHp+static_cast<std::uint32_t>(effect.heal)),static_cast<std::int32_t>(maximum)));
        const auto hp=protocol::EncodePropertyWord(protocol::character_property::currentHp,static_cast<std::uint16_t>(position.currentHp));
        queued=QueueOutput(client,hp.data(),static_cast<DWORD>(hp.size()),true) && queued;
        queued=QueuePartyMemberHealth(client,maximum) && queued;
        position.currentMp=0;
        const auto mp=protocol::EncodePropertyWord(protocol::character_property::currentMp,0);
        queued=QueueOutput(client,mp.data(),static_cast<DWORD>(mp.size()),true) && queued;
    } else {
        const auto abort=protocol::EncodeActorAction(client.worldCharacterId,protocol::main_to_client::ActorAction::SkillAborted);
        queued=BroadcastPlayerSightPacket(client,abort.data(),static_cast<DWORD>(abort.size()),position.x,position.y) && queued;
    }
    const auto result=protocol::EncodeSupportSkillResult(index,client.worldCharacterId,client.worldCharacterId,static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client,result.data(),static_cast<DWORD>(result.size()),position.x,position.y) && queued;
}

bool CClientListener::HandleKnightShieldResilience(Connection& client, std::uint8_t index)
{
    auto& caster=*client.loadedCharacter;
    auto& position=caster.properties;
    const auto slot=protocol::FindPersistedSkillSlot(caster.skills,index);
    const auto* skill=skillDefinitions_.Find(caster.characterClass,index);
    if (slot==caster.skills.size() || !skill || !caster.CanAttack() || !caster.weapon.itemId ||
        (caster.GeneralState() & character_state::skillBlocked) || static_cast<std::int32_t>(position.currentMp)<skill->mpCost) return true;
    bool queued=true;
    const auto party=parties_.find(client.partyId);
    if (client.partyId && party!=parties_.end()) {
        for (auto i=party->second.count; i; --i) {
            const auto member=FindRegisteredCharacter(party->second.members[i-1]);
            if (member && member->loadedCharacter)
                queued=AttachGroupTwoBuff(*member,protocol::StateMarkerType::ShieldResilience,15000u,350) && queued;
        }
    } else queued=AttachGroupTwoBuff(client,protocol::StateMarkerType::ShieldResilience,15000u,350) && queued;
    position.currentMp=static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(position.currentMp-static_cast<std::uint32_t>(skill->mpCost)),0));
    const auto mana=protocol::EncodePropertyWord(protocol::character_property::currentMp,static_cast<std::uint16_t>(position.currentMp));
    queued=QueueOutput(client,mana.data(),static_cast<DWORD>(mana.size()),true) && queued;
    const auto result=protocol::EncodeSupportSkillResult(index,client.worldCharacterId,client.worldCharacterId,
        static_cast<std::uint8_t>(caster.skills[slot].level));
    return BroadcastPlayerSightPacket(client,result.data(),static_cast<DWORD>(result.size()),position.x,position.y) && queued;
}

bool CClientListener::HandleKnightBerserk(Connection& client, std::uint8_t index)
{
    auto& profile = *client.loadedCharacter;
    auto& position = profile.properties;
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, index);
    const auto* skill = skillDefinitions_.Find(profile.characterClass, index);
    if (slot == profile.skills.size() || !skill) return true;
    const auto rank=static_cast<std::uint32_t>(profile.skills[slot].level);
    const auto cost=static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost)+15u*rank);
    if (!profile.CanAttack() || !profile.weapon.itemId || (profile.GeneralState() & character_state::skillBlocked) ||
        static_cast<std::int32_t>(position.currentMp) < cost) {
        const auto abort=protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), position.x, position.y);
    }
    bool queued=AttachGroupTwoBuff(client,protocol::StateMarkerType::Berserk,60000u,static_cast<std::int32_t>(rank));
    position.currentMp=static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(position.currentMp-static_cast<std::uint32_t>(cost)),0));
    const auto mana=protocol::EncodePropertyWord(protocol::character_property::currentMp,static_cast<std::uint16_t>(position.currentMp));
    queued=QueueOutput(client,mana.data(),static_cast<DWORD>(mana.size()),true) && queued;
    const auto result=protocol::EncodeSupportSkillResult(index,client.worldCharacterId,client.worldCharacterId,static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client,result.data(),static_cast<DWORD>(result.size()),position.x,position.y) && queued;
}

bool CClientListener::HandleKnightChant(Connection& client, std::uint8_t index)
{
    auto& caster = *client.loadedCharacter;
    auto& position = caster.properties;
    const auto slot = protocol::FindPersistedSkillSlot(caster.skills, index);
    const auto* skill = skillDefinitions_.Find(caster.characterClass, index);
    if (slot == caster.skills.size() || !skill || !caster.CanAttack() || !caster.weapon.itemId ||
        (caster.GeneralState() & character_state::skillBlocked) ||
        static_cast<std::int32_t>(position.currentMp) < skill->mpCost) return true;
    const auto rank = static_cast<std::int32_t>(caster.skills[slot].level);
    using Marker = protocol::StateMarkerType;
    const auto type = index == knight_skill::chantHealing ? Marker::ChantHealing :
        index == knight_skill::chantLightning ? Marker::ChantLightning :
        index == knight_skill::chantIce ? Marker::ChantIce :
        index == knight_skill::chantFire ? Marker::ChantFire :
        index == knight_skill::chantAccuracy ? Marker::ChantAccuracy :
        index == knight_skill::chantBattle ? Marker::ChantBattle : Marker::ChantProtect;
    const auto previous = static_cast<Marker>(caster.ownedChantType);
    bool queued = true;
    const auto party = parties_.find(client.partyId);
    if (client.partyId && party != parties_.end()) {
        for (auto i=party->second.count; i; --i) {
            const auto member = FindRegisteredCharacter(party->second.members[i-1]);
            if (!member || !member->loadedCharacter) continue;
            auto& recipient = *member->loadedCharacter;
            queued = RemoveChant(*member, type) && queued;
            if (protocol::IsChant(previous))
                queued = RemoveChant(*member, previous) && queued;
            if (member.get() != &client && recipient.ownedChantType == static_cast<std::uint8_t>(type))
                recipient.ownedChantType = 0;
            const auto dx=static_cast<std::int64_t>(recipient.properties.x)-position.x;
            const auto dy=static_cast<std::int64_t>(recipient.properties.y)-position.y;
            if (recipient.CanAttack() && dx>=-64 && dx<=64 && dy>=-64 && dy<=64)
                queued = AttachChant(*member, type, rank) && queued;
        }
    } else {
        if (protocol::IsChant(previous))
            queued = RemoveChant(client, previous) && queued;
        queued = AttachChant(client, type, rank) && queued;
    }
    caster.ownedChantType = static_cast<std::uint8_t>(type);
    position.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(position.currentMp - static_cast<std::uint32_t>(skill->mpCost)), 0));
    const auto mana=protocol::EncodePropertyWord(protocol::character_property::currentMp,
        static_cast<std::uint16_t>(position.currentMp));
    queued=QueueOutput(client,mana.data(),static_cast<DWORD>(mana.size()),true) && queued;
    const auto result=protocol::EncodeSupportSkillResult(index,client.worldCharacterId,client.worldCharacterId,
        static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client,result.data(),static_cast<DWORD>(result.size()),position.x,position.y) && queued;
}

void CClientListener::ClearEntryProtection(Connection& client, std::uint32_t now)
{
    client.entryProtected = false;
    client.nextAttackAt = now;
}

bool CClientListener::SupportsMonsterCombat(const Monster& monster, int attackerLevel,
                                             const CMonsterDefinitions::Definition*& definition) const
{
    definition = IsRealMonsterRace(monster.race) ? monsterDefinitions_.Find(monster.definitionIndex) : nullptr;
    return monster.race == monster_race::inactive || (definition && definition->experience >= 0 &&
        attackerLevel >= 1 && attackerLevel <= 100 && definition->level >= 1);
}

void CClientListener::FaceMonster(Connection& attacker, const Monster& target)
{
    auto& properties = attacker.loadedCharacter->properties;
    const auto dx = std::int64_t{target.x} - properties.x;
    const auto dy = std::int64_t{target.y} - properties.y;
    if (dx || dy) {
        properties.direction = PackNormalizedDirection(dx, dy);
    }
}

bool CClientListener::ApplyMonsterAttack(Connection& attacker, Monster& target,
                                        const CMonsterDefinitions::Definition* definition, std::uint32_t hpLoss,
                                        int contributionPercent, bool fatal, bool physical)
{
    auto& properties = attacker.loadedCharacter->properties;
    if (definition && !RecordMonsterHostility(target, attacker.worldCharacterId,
                                              MonsterContribution(hpLoss, contributionPercent,
                                                  attacker.loadedCharacter->MonsterHostilityPercent()))) {
        return false;
    }
    target.currentHp -= hpLoss;
    if (target.sealBoss && target.currentHp)
        target.sealBossSkillRuntime.SelectReactive(hpLoss, physical, tickSource_(), [this] { return random_.Next(); });
    bool rageQueued = true;
    if (definition && hpLoss) {
        target.direction = PackDirectionBytes(-static_cast<int>(properties.direction >> 8),
                                              -static_cast<int>(properties.direction & 0xff));
        target.recoveryDeadline = tickSource_() + monsterRecoveryDelay;
        if (!(attacker.loadedCharacter->GeneralState() & character_state::transformed) &&
            ShouldAwardMonsterRage(target.level, properties.level)) {
            constexpr std::uint64_t maximumRage = 617142;
            const auto total = std::uint64_t{properties.rage} + hpLoss / 10;
            properties.rage = static_cast<std::uint32_t>((std::min)(total, maximumRage));
            const auto notice = protocol::EncodeRageNotice(properties.rage);
            rageQueued = QueueOutput(attacker, notice.data(), static_cast<DWORD>(notice.size()), true);
        }
    }
    bool deathQueued = true;
    if (!target.currentHp) {
        deathQueued = HandleMonsterDefeat(&attacker, target, definition, fatal);
    }
    return deathQueued && rageQueued;
}

bool CClientListener::HandleMonsterDefeat(Connection* attacker, Monster& monster,
                                          const CMonsterDefinitions::Definition* definition, bool fatal)
{
    using protocol::main_to_client::ActorAction;
    using protocol::main_to_client::MonsterKillFlag;
    bool killInfoQueued = true;
    bool experienceQueued = true;
    MonsterExperienceOwner dropOwner;
    if (definition) {
        const auto kill = protocol::EncodeMonsterKillInfo(monster.id, fatal ? MonsterKillFlag::Fatal : MonsterKillFlag::Normal);
        if (attacker) killInfoQueued = QueueOutput(*attacker, kill.data(), static_cast<DWORD>(kill.size()), true);
        experienceQueued = AwardMonsterExperience(attacker, monster, definition->experience, dropOwner);
        DropMonsterItems(monster, *definition, dropOwner);
    }
    if (monster.stunActive) {
        monster.stunActive = false;
        const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
        BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
    }
    monster.stunTracked = false;
    const auto death = protocol::EncodeActorAction(monster.id, monster.IsCorpse() ? ActorAction::Corpse : ActorAction::Death);
    bool deathQueued = true;
    if (attacker)
        deathQueued = BroadcastPlayerSightPacket(*attacker, death.data(), static_cast<DWORD>(death.size()), monster.x, monster.y);
    else
        BroadcastWorldSightPacket(monster.x, monster.y, death.data(), static_cast<DWORD>(death.size()));
    if (dropOwner.kind == MonsterExperienceOwner::Kind::Player) {
        const auto winningPlayer = FindWorldCharacter(static_cast<std::uint32_t>(dropOwner.id));
        if (winningPlayer && !winningPlayer->finishAfterWrite &&
            MonsterLevelCategory(monster.level, winningPlayer->loadedCharacter->properties.level) >= 3) {
            if (!VisitCocoonGrowth(*winningPlayer, CocoonGrowthSource::MonsterDefeat)) {
                if (winningPlayer.get() == attacker) experienceQueued = false;
                else Retire(*winningPlayer);
            }
        }
    } else if (dropOwner.kind == MonsterExperienceOwner::Kind::Party) {
        experienceQueued = VisitPartyCocoonGrowth(dropOwner.id, monster, attacker) && experienceQueued;
    }
    if (monster.IsCorpse()) {
        monster.corpseExpiresAt = tickSource_() + monsterCorpseLifetime;
        monster.iceSlowActive = false;
        monster.iceSlowTracked = false;
        monster.iceSlowMagnitude = 0;
        monster.tempestMarkerActive = false;
        monster.tempestMarkerTracked = false;
        monster.shadowFangControl = {};
    } else if (definition) {
        RemoveGeneratedMonster(monster);
    } else {
        world_.RemoveMonster(monster.id);
    }
    return killInfoQueued && experienceQueued && deathQueued;
}

void CClientListener::RemoveGeneratedMonster(const Monster& monster)
{
    const int areaId = monster.generatorAreaId;
    const int definitionIndex = monster.definitionIndex;
    const bool sealBoss = monster.sealBoss;
    const auto eggSummons = monster.eggSummons;
    const auto eggParent = monster.eggParentSummons;
    const auto summons = monster.sealSummons; // Child ownership retains the original boss lifetime.
    if (world_.RemoveMonster(monster.id)) {
        if (eggSummons) eggSummons->RetireBoss();
        if (eggParent) eggParent->RetireChild(definitionIndex);
        if (sealBoss) {
            if (summons) summons->RetireBoss();
            if (summons && summons->RetainedChildren()) retiredSealBoss_ = summons;
            else npcSealMask_ = 0; // 440430 -> 4497D0(0), after the last reference.
        } else if (summons) {
            summons->RetireChild(definitionIndex);
            if (summons->Retired() && !summons->RetainedChildren()) {
                npcSealMask_ = 0;
                if (retiredSealBoss_ == summons) retiredSealBoss_.reset();
            }
        } else if (!eggParent) monsterGenerator_.Release(areaId);
    }
}

} // namespace mainsvrt
