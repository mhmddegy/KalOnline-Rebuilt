#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/world/MageFire.h"
#include "mainsvrt/world/MageHealing.h"
#include "mainsvrt/world/PlayerDeath.h"

#include <algorithm>
#include <limits>

namespace mainsvrt {
namespace {

constexpr std::uint32_t guildWarTerrain = 0x100000;

} // namespace

bool CClientListener::HandleActiveSkill(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (!size) {
        return true;
    }
    if (client.entryProtected) {
        ClearEntryProtection(client, tickSource_());
    }

    protocol::ActiveSkillRequest request{};
    PhysicalSkill physicalSkill{};
    auto& profile = *client.loadedCharacter;
    const auto index=CClientHandshake::DecodeByte(row,data[0]);
    if (profile.characterClass < 3 && index == protocol::active_skill::running) return HandleRunSkill(client,row,data,size);
    if (profile.characterClass == 0 && (index == knight_skill::chantProtect || index == knight_skill::chantHealing ||
        (index >= knight_skill::chantLightning && index <= knight_skill::chantFire) ||
        index == knight_skill::chantAccuracy || index == knight_skill::chantBattle)) return HandleKnightChant(client, index);
    if (profile.characterClass == 0 && index == knight_skill::changeVitality) return HandleKnightChangeVitality(client, index);
    if (profile.characterClass == 0 && index == knight_skill::shieldResilience) return HandleKnightShieldResilience(client, index);
    if (profile.characterClass == 0 && index == knight_skill::berserk) return HandleKnightBerserk(client, index);
    if (profile.characterClass == 0 && index == knight_skill::reinforceDefense) return HandleKnightReinforceDefense(client, index);
    if ((profile.characterClass == 0 || profile.characterClass == 2) && index == protocol::active_skill::wild)
        return HandleWildSkill(client, index);
    if (profile.characterClass == 1 && index >= mage_skill::stoneShieldFirst && index <= mage_skill::stoneShieldLast) return HandleMageStoneShield(client, index);
    if (profile.characterClass == 2 && index == archer_skill::fatalChance)
        return HandleArcherFatalChance(client);
    if (profile.characterClass == 1 && index == mage_skill::wideIce) {
        const protocol::ActiveSkillRequest area{index, protocol::client_to_main::AttackTargetKind::Player, client.worldCharacterId};
        return HandleMageWideFire(client, area);
    }
    if (profile.characterClass==1 && IsMageHealingSkill(index)) return HandleMageHealing(client,index,row,data,size);
    if (!protocol::DecodeActiveSkillRequest(row, data, size, request)) return true;
    if (profile.characterClass == 2 && index == archer_skill::poisonArrow)
        return HandleArcherPoison(client, request, row, data, size);
    if (profile.characterClass == 1 && index >= mage_skill::strengthenStrength && index <= mage_skill::strengthenFatal)
        return HandleMageStrengthen(client, request);
    if (profile.characterClass == 1 && index == mage_skill::purge) return HandleMagePurge(client, request);
    if (profile.characterClass == 1 && index == mage_skill::auraDefense) return HandleMageAuraDefense(client, request);
    if (profile.characterClass == 1 && index == mage_skill::enchantWeapon) return HandleEnchantWeapon(client, request);
    if (profile.characterClass == 1 && index == mage_skill::wideFire) return HandleMageWideFire(client, request);
    if (profile.characterClass == 1 && index == mage_skill::haste) return HandleHaste(client, request);
    if (profile.characterClass == 1 && index == mage_skill::frostBlast) return HandleFrostBlast(client, request);
    if (profile.characterClass == 1 && index == mage_skill::protectRange) return HandleProtectRange(client, request);
    if (profile.characterClass < 3 && index == protocol::active_skill::behead) return HandleBehead(client, request);
    if (profile.characterClass == 0 && index == knight_skill::sacrifice) return HandleKnightSacrifice(client, request);
    if (profile.characterClass == 0 && index == knight_skill::dash) return HandleKnightDash(client, request);
    if (profile.characterClass == 0 && knight_skill::IsTaunt(index)) return HandleKnightTaunt(client, request);
    if (profile.characterClass == 0 && index == knight_skill::shieldSmash) return HandleKnightShieldSmash(client, request);
    if (profile.characterClass == 0 && index == knight_skill::protect) return HandleKnightProtect(client, request);
    const bool knightRevival=profile.characterClass==0 && request.index==35;
    const bool mageRevival=profile.characterClass==1 && (request.index==16 || request.index==34);
    if (knightRevival || mageRevival) {
        const auto slot=protocol::FindPersistedSkillSlot(profile.skills,request.index);
        const auto* definition=skillDefinitions_.Find(profile.characterClass,request.index);
        if (slot==profile.skills.size() || !definition) return true;
        const auto rank=profile.skills[slot].level;
        const auto cost=static_cast<std::int32_t>(static_cast<std::uint32_t>(definition->mpCost)+
            (knightRevival ? 80u*rank : request.index==34 ? 0u-30u*rank : 0u));
        const auto target=FindWorldCharacter(request.targetId);
        const bool valid=target && target->loadedCharacter && profile.CanAttack() &&
            !target->loadedCharacter->CanAttack() && target->loadedCharacter->properties.map==profile.properties.map &&
            !(profile.GeneralState() & 512u) && profile.weapon.itemId &&
            static_cast<std::int32_t>(profile.properties.currentMp)>=cost &&
            !(target->loadedCharacter->transientState & 24u);
        if (!valid) {
            const auto abort=protocol::EncodeActorAction(client.worldCharacterId,protocol::main_to_client::ActorAction::SkillAborted);
            return BroadcastPlayerSightPacket(client,abort.data(),static_cast<DWORD>(abort.size()),profile.properties.x,profile.properties.y);
        }
        auto& recipient=*target->loadedCharacter;
        recipient.transientState |= character_transient_state::linkedRevivalOffer;
        const auto hp=recipient.MaximumHp(), mp=recipient.MaximumMp();
        if (knightRevival) {
            recipient.linkedRevivalHp=static_cast<std::uint32_t>(hp/10u + static_cast<std::int64_t>(hp)*(12*static_cast<std::int64_t>(rank)-9)/100);
            recipient.linkedRevivalMp=static_cast<std::uint32_t>(mp/10u + static_cast<std::int64_t>(mp)*(4*static_cast<std::int64_t>(rank)-3)/100);
        } else if (request.index==16) {
            recipient.linkedRevivalHp=13u*hp/100u;
            recipient.linkedRevivalMp=11u*mp/100u;
        } else {
            recipient.linkedRevivalHp=hp/10u+rank*hp/4u;
            recipient.linkedRevivalMp=mp/10u+rank*mp/10u;
        }
        const std::uint8_t invitation[]{4,0,protocol::main_to_client::message,53};
        bool queued=QueueOutput(*target,invitation,sizeof invitation,true);
        profile.properties.currentMp-=static_cast<std::uint32_t>(cost);
        if (static_cast<std::int32_t>(profile.properties.currentMp)<0) profile.properties.currentMp=0;
        const auto mpNotice=protocol::EncodePropertyWord(protocol::character_property::currentMp,static_cast<std::uint16_t>(profile.properties.currentMp));
        queued=QueueOutput(client,mpNotice.data(),static_cast<DWORD>(mpNotice.size()),true) && queued;
        const auto result=protocol::EncodeSupportSkillResult(request.index,client.worldCharacterId,target->worldCharacterId,static_cast<std::uint8_t>(rank));
        return BroadcastPlayerSightPacket(client,result.data(),static_cast<DWORD>(result.size()),profile.properties.x,profile.properties.y) && queued;
    }
    if (profile.characterClass == 1 && (request.index == mage_skill::fire || request.index == mage_skill::ice || request.index == mage_skill::lightning || request.index == mage_skill::shock || request.index == mage_skill::spark || request.index == mage_skill::callLightning || request.index == mage_skill::iceLance || request.index == mage_skill::fireExplosion || request.index == mage_skill::spiritBlast || request.index == mage_skill::thunderLightning))
        return HandleMageFire(client, request);
    const bool archerShot = profile.characterClass == 2 && request.index == archer_skill::shot;
    if (!archerShot && !FindPhysicalSkill(profile.characterClass, request.index, physicalSkill)) {
        return true;
    }
    const bool transcendental = !archerShot && physicalSkill == PhysicalSkill::Transcendental;
    const bool stunArrow = !archerShot && physicalSkill == PhysicalSkill::StunArrow;
    const bool negative = !archerShot && physicalSkill == PhysicalSkill::Negative;
    const bool knightEdge = !archerShot && physicalSkill == PhysicalSkill::KnightEdge;
    const bool fatalWound = !archerShot && physicalSkill == PhysicalSkill::FatalWound;
    const bool upperSmash = !archerShot && physicalSkill == PhysicalSkill::UpperSmash;
    const bool infernal = !archerShot && physicalSkill == PhysicalSkill::Infernal;
    const bool shieldAttack = !archerShot && physicalSkill == PhysicalSkill::ShieldAttack;

    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, request.index);
    if (slot == profile.skills.size()) {
        return true;
    }
    const auto* skill = skillDefinitions_.Find(profile.characterClass, request.index);
    if (!skill) {
        return true;
    }

    using protocol::client_to_main::AttackTargetKind;
    if ((archerShot || negative || stunArrow || fatalWound || upperSmash || infernal || shieldAttack || (profile.characterClass == 2 && request.index == archer_skill::flameArrow) ||
         (profile.characterClass == 0 && (request.index == static_cast<std::uint8_t>(PhysicalSkill::Thunder) ||
         request.index == static_cast<std::uint8_t>(PhysicalSkill::UpperSlash) ||
         request.index == static_cast<std::uint8_t>(PhysicalSkill::Transcendental)))) &&
        request.targetKind == AttackTargetKind::Player)
        return HandlePlayerPhysicalSkill(client, request);
    if (request.targetKind == AttackTargetKind::Player && FindWorldCharacter(request.targetId)) {
        return true;
    }

    auto& properties = profile.properties;
    const auto rank = profile.skills[slot].level;
    const auto mpCost = negative ? static_cast<std::int32_t>(2u * static_cast<std::uint32_t>(rank)) : knightEdge ? skill->mpCost : static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) +
        (shieldAttack ? 16u : archerShot || transcendental || infernal ? 3u : upperSmash ? 2u : 1u) * static_cast<std::uint32_t>(rank));
    auto* target = request.targetKind == AttackTargetKind::Monster ? world_.FindMonster(request.targetId) : nullptr;
    if (!target || !target->currentHp || target->map != properties.map || !profile.CanAttack() || (profile.magicState & 0x100u) || (profile.GeneralState() & character_state::skillBlocked) ||
        ((shieldAttack && !profile.armor.itemIds[ArmorSlotIndex(ArmorSlot::Shield)]) || (!shieldAttack && !profile.weapon.itemId)) || (infernal && (!profile.EnsureModifierState() || profile.modifiers.absoluteInternal36 <= 0)) ||
        static_cast<std::int32_t>(properties.currentMp) < mpCost ||
        !maps_.IsTileAvailable(target->map, target->x, target->y, guildWarTerrain)) {
        if (!skill->delay[0]) {
            return true;
        }
        const auto abort = protocol::EncodeActorAction(client.worldCharacterId,
                                                        protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), properties.x, properties.y);
    }

    const CMonsterDefinitions::Definition* definition = nullptr;
    if (((stunArrow || knightEdge) && !IsRealMonsterRace(target->race)) || !SupportsMonsterCombat(*target, properties.level, definition)) {
        return true;
    }

    const auto weaponSpeed = static_cast<std::uint32_t>(profile.AttackSpeed());
    const auto configuredDelay = static_cast<std::uint32_t>(skill->delay[0]) + static_cast<std::uint32_t>(skill->delay[1]);
    auto fullInterval = weaponSpeed + configuredDelay;
    if (archerShot || stunArrow) fullInterval = configuredDelay - 100u * rank;
    else if (physicalSkill == PhysicalSkill::FlameArrow || negative || infernal || shieldAttack) fullInterval = FlameArrowInterval(skill->delay[0], skill->delay[1]);
    else if (transcendental || knightEdge) fullInterval = TranscendentalInterval(weaponSpeed, configuredDelay, rank);
    const auto stats = profile.PhysicalAttack();
    const auto dodge = definition ? definition->dodge + definition->dexterity / 3 : 0;
    const auto defense = definition ? definition->meleeDefense : 0;
    const auto absorption = definition ? definition->absorption : 0;
    NormalAttackInput input{tickSource_(), profile.skillDeadlines[request.index], fullInterval, properties.level,
                            target->level, stats.hit, dodge, stats.minimumAttack, stats.maximumAttack,
                            defense, absorption, target->currentHp, profile.extendedMagicState, 0, false, true};
    input.forcedHit = (profile.magicState & protocol::cocoonFuryMagicMask) != 0;
    if (profile.characterClass == 2 || transcendental || knightEdge || fatalWound || upperSmash || infernal || shieldAttack) {
        input.fatalChance = profile.SkillInternal31(true);
        input.fatalPower = profile.SkillInternal31(false);
        input.forcedFatal = (profile.magicState & 0x08000000u) != 0;
    }
    const auto nextAttackAt = tickSource_() + weaponSpeed;
    NormalAttackResult result{};
    const auto draw = [this] { return random_.Next(); };
    ArcherShotStats shot{};
    const ArcherShotStats* learnedShot = nullptr;
    if (stunArrow) {
        const auto shotSlot = protocol::FindPersistedSkillSlot(profile.skills, archer_skill::shot);
        if (shotSlot != profile.skills.size()) {
            shot = {profile.skills[shotSlot].level, profile.EffectiveAttribute(PlayerAttribute::Dexterity)};
            learnedShot = &shot;
        }
    }
    const bool resolved = archerShot ?
        ResolveArcherShot(input, rank, profile.EffectiveAttribute(PlayerAttribute::Dexterity), draw, result) :
        ResolvePhysicalSkillAttack(input, physicalSkill, rank, draw, result, learnedShot,
                                   infernal ? profile.modifiers.absoluteInternal36 : 0);
    if (!resolved) {
        return true;
    }

    profile.skillDeadlines[request.index] = result.nextAction;
    client.nextAttackAt = nextAttackAt;
    FaceMonster(client, *target);
    const auto applyStun = [this](Monster& monster, std::uint32_t duration) {
        const auto change = monster.AttachStun(tickSource_(), duration);
        if (change == MonsterEffectChange::Added || change == MonsterEffectChange::Reactivated) {
            const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
            BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
        }
    };
    if (knightEdge && result.controlHit) applyStun(*target, 1000u * static_cast<std::uint32_t>(rank));
    if (shieldAttack && result.controlHit) applyStun(*target, 3000u * static_cast<std::uint32_t>(rank));
    const auto applyDamage = [&] {
        return ApplyMonsterAttack(client, *target, definition, result.hpLoss,
            archerShot ? 100 : PhysicalSkillContributionPercent(physicalSkill, rank), result.fatal);
    };
    // The dispatcher's zero-loss target selection follows Stun Arrow's effect callback.
    const bool selectAfterStun = stunArrow && !result.hpLoss;
    bool damageQueued = selectAfterStun || applyDamage();
    if (stunArrow && result.accuracyHit && RollSkillControlEffect(properties.level, input.targetLevel, draw)) {
        auto* survivor = world_.FindMonster(request.targetId);
        if (survivor && survivor->currentHp) {
            applyStun(*survivor, StunArrowDurationMs(rank));
        }
    }
    if (selectAfterStun) damageQueued = applyDamage();
    if (upperSmash && result.hpLoss && profile.EnsureModifierState() && profile.modifiers.absoluteInternal36 < 5) {
        const ItemModifier charge{ItemModifierProperty::Internal36, 1, 0, 1};
        damageQueued = ApplyItemModifier(client, profile, charge, true) && damageQueued;
    }

    const auto remainingMp = static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(mpCost));
    properties.currentMp = static_cast<std::uint32_t>((std::max)(remainingMp, 0));
    const auto mp = protocol::EncodePropertyWord(protocol::character_property::currentMp,
                                                   static_cast<std::uint16_t>(properties.currentMp));
    const bool mpQueued = QueueOutput(client, mp.data(), static_cast<DWORD>(mp.size()), true);

    if (infernal) {
        const ItemModifier charge{ItemModifierProperty::Internal36, profile.modifiers.absoluteInternal36, 0, 1};
        damageQueued = ApplyItemModifier(client, profile, charge, false) && damageQueued;
    }

    using protocol::main_to_client::AttackResultFlag;
    const auto flags = static_cast<AttackResultFlag>((result.hpLoss ? static_cast<unsigned>(AttackResultFlag::Damage) : 0u) |
                                                     (result.fatal ? static_cast<unsigned>(AttackResultFlag::Fatal) : 0u));
    const auto attack = protocol::EncodeSkillAttackResult(request.index, client.worldCharacterId, request.targetId, rank,
        static_cast<std::uint16_t>(result.hpLoss), 0, flags);
    return BroadcastPlayerSightPacket(client, attack.data(), static_cast<DWORD>(attack.size()), properties.x, properties.y) &&
        damageQueued && mpQueued;
}

} // namespace mainsvrt
