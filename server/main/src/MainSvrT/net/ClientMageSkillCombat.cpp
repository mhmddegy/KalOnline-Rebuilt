#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/MageFire.h"
#include "mainsvrt/world/MageHealing.h"
#include "mainsvrt/world/MagePlayerCombat.h"
#include "mainsvrt/world/PlayerCombat.h"
#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>
#include <limits>

namespace mainsvrt {

bool CClientListener::HandleSkillPreparation(Connection& client, std::uint8_t row,
                                             const std::uint8_t* data, std::size_t size)
{
    if (client.entryProtected) ClearEntryProtection(client, tickSource_());
    protocol::PrepareSkillRequest request{};
    const auto& profile = *client.loadedCharacter;
    // Other preparation virtuals remain owned by their individual registered skill families.
    if (!protocol::DecodePrepareSkillRequest(row, data, size, request) ||
        !((profile.characterClass < 3 && (request.index == protocol::active_skill::running || request.index == protocol::active_skill::behead)) ||
          (profile.characterClass == 1 && (request.index == mage_skill::wideIce || request.index == mage_skill::wideFire || request.index == mage_skill::frostBlast || request.index == mage_skill::fire || request.index == mage_skill::ice ||
            request.index == mage_skill::lightning || request.index == mage_skill::shock || request.index == mage_skill::spark || request.index == mage_skill::callLightning || request.index == mage_skill::iceLance || request.index == mage_skill::fireExplosion || request.index == mage_skill::spiritBlast || request.index == mage_skill::thunderLightning || request.index == mage_skill::haste || request.index == mage_skill::enchantWeapon || request.index == mage_skill::protectRange || IsMageHealingSkill(request.index))) ||
          ((profile.characterClass == 0 || profile.characterClass == 2) && request.index == protocol::active_skill::wild) ||
          (profile.characterClass == 2 && (request.index == archer_skill::shot || request.index == archer_skill::negative || request.index == archer_skill::flameArrow || request.index == archer_skill::fatalChance ||
            request.index == archer_skill::stunArrow)) ||
          (profile.characterClass == 0 && (knight_skill::IsTaunt(request.index) || request.index == knight_skill::edge ||
            request.index == knight_skill::protect || request.index == knight_skill::fatalWound || request.index == knight_skill::shieldSmash ||
            request.index == static_cast<std::uint8_t>(PhysicalSkill::Thunder) ||
            request.index == static_cast<std::uint8_t>(PhysicalSkill::UpperSlash) ||
            request.index == static_cast<std::uint8_t>(PhysicalSkill::Transcendental)))) ||
        protocol::FindPersistedSkillSlot(profile.skills, request.index) == profile.skills.size()) return true;
    const auto frame = protocol::EncodeSkillPreparation(client.worldCharacterId, request.index, request.value);
    return BroadcastPlayerSightPacket(client, frame.data(), static_cast<DWORD>(frame.size()),
                                      profile.properties.x, profile.properties.y);
}

bool CClientListener::HandleFrostBlast(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& source = *client.loadedCharacter;
    auto& pos = source.properties;
    const auto slot = protocol::FindPersistedSkillSlot(source.skills, request.index);
    const auto* skill = skillDefinitions_.Find(source.characterClass, request.index);
    if (slot == source.skills.size() || !skill) return true;
    const auto abort = [&] {
        const auto packet = protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), pos.x, pos.y);
    };
    using protocol::client_to_main::AttackTargetKind;
    auto* monster = request.targetKind == AttackTargetKind::Monster ? world_.FindMonster(request.targetId) : nullptr;
    const auto player = request.targetKind == AttackTargetKind::Player ? FindRegisteredCharacter(request.targetId) : nullptr;
    if ((!monster && (!player || !player->loadedCharacter)) || !source.CanAttack() ||
        (source.GeneralState() & character_state::skillBlocked) || !source.weapon.itemId ||
        static_cast<std::int32_t>(pos.currentMp) < skill->mpCost) return abort();
    int level = 0;
    const CMonsterDefinitions::Definition* monsterDefinition = nullptr;
    if (monster) {
        if (!monster->currentHp || monster->map != pos.map || !maps_.IsTileAvailable(monster->map, monster->x, monster->y, 0x100000)) return abort();
        if (!SupportsMonsterCombat(*monster, pos.level, monsterDefinition)) return true;
        level = monster->level;
    } else {
        auto& victim = *player->loadedCharacter;
        std::uint32_t sourceTerrain = 0, targetTerrain = 0;
        if (!victim.CanAttack() || victim.properties.map != pos.map ||
            !maps_.ReadTileAttributes(pos.map, pos.x, pos.y, sourceTerrain) ||
            !maps_.ReadTileAttributes(victim.properties.map, victim.properties.x, victim.properties.y, targetTerrain) ||
            !PermitsPlayerCombat(source, victim, sourceTerrain, targetTerrain)) return abort();
        level = victim.properties.level;
    }
    const auto draw = [this] { return random_.Next(); };
    const bool proc = RollSkillControlEffect(pos.level, level, draw);
    bool queued = true;
    if (proc && monster) {
        const auto change = monster->AttachFreeze(tickSource_(), 8000);
        if (change == MonsterEffectChange::Added || change == MonsterEffectChange::Reactivated) {
            const auto state = protocol::EncodeMonsterMagicState(monster->id, monster->MagicState());
            BroadcastWorldSightPacket(monster->x, monster->y, state.data(), static_cast<DWORD>(state.size()));
        }
    } else if (proc && player && player->loadedCharacter->AttachFreeze(tickSource_(), 8000)) {
        const auto state = protocol::EncodePlayerMagicState(player->worldCharacterId, player->loadedCharacter->magicState);
        const auto& victim = player->loadedCharacter->properties;
        queued = BroadcastPlayerSightPacket(*player, state.data(), static_cast<DWORD>(state.size()), victim.x, victim.y);
    }
    if (monster) queued = ApplyMonsterAttack(client, *monster, monsterDefinition, 0, 0, false, false) && queued;
    pos.currentMp = static_cast<std::uint32_t>((std::max)(static_cast<std::int32_t>(pos.currentMp - static_cast<std::uint32_t>(skill->mpCost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp, static_cast<std::uint16_t>(pos.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSkillAttackResult(request.index, client.worldCharacterId, request.targetId,
        source.skills[slot].level, 0, 0, proc ? protocol::main_to_client::AttackResultFlag::Damage : protocol::main_to_client::AttackResultFlag::None);
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), pos.x, pos.y) && queued;
}

bool CClientListener::HandleHaste(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& caster = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(caster.skills, request.index);
    const auto* definition = skillDefinitions_.Find(caster.characterClass, request.index);
    if (slot == caster.skills.size() || !definition) return true;
    const auto rank = caster.skills[slot].level;
    const auto cost = static_cast<std::int32_t>(static_cast<std::uint32_t>(definition->mpCost) + 8u * rank);
    const auto target = FindRegisteredCharacter(request.targetId);
    auto& properties = caster.properties;
    if (!target || !target->loadedCharacter || !target->loadedCharacter->CanAttack() ||
        target->loadedCharacter->properties.map != properties.map || !caster.CanAttack() ||
        (caster.GeneralState() & character_state::skillBlocked) || !caster.weapon.itemId ||
        static_cast<std::int32_t>(properties.currentMp) < cost) {
        const auto abort = protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), properties.x, properties.y);
    }
    auto& recipient = *target->loadedCharacter;
    bool queued = true;
    if (!(recipient.magicState & 0x80000u) && recipient.EnsureModifierState()) {
        try {
            if (recipient.stateMarkers.AttachMovementBuff12(tickSource_() + 600000u * rank, 15 * rank)) {
                if (recipient.magicState & 1u) {
                    recipient.magicState &= ~std::uint64_t{1};
                    const auto prior = protocol::EncodePlayerMagicState(target->worldCharacterId, recipient.magicState);
                    queued = BroadcastPlayerSightPacket(*target, prior.data(), static_cast<DWORD>(prior.size()), recipient.properties.x, recipient.properties.y);
                }
                recipient.magicState |= 0x2000u;
                const auto magic = protocol::EncodePlayerMagicState(target->worldCharacterId, recipient.magicState);
                queued = BroadcastPlayerSightPacket(*target, magic.data(), static_cast<DWORD>(magic.size()), recipient.properties.x, recipient.properties.y) && queued;
                const ItemModifier movement{ItemModifierProperty::MovementSpeed, 15 * rank, 0, 0};
                queued = ApplyItemModifier(*target, recipient, movement, true) && queued;
            }
        } catch (const std::bad_alloc&) {
            // The original still charges for a valid cast when the effect cannot be attached.
        }
    }
    properties.currentMp = static_cast<std::uint32_t>((std::max)(static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(cost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp, static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(request.index, client.worldCharacterId, target->worldCharacterId, static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), properties.x, properties.y) && queued;
}

bool CClientListener::HandleEnchantWeapon(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& caster = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(caster.skills, request.index);
    const auto* definition = skillDefinitions_.Find(caster.characterClass, request.index);
    if (slot == caster.skills.size() || !definition) return true;
    auto& properties = caster.properties;
    const auto rank = caster.skills[slot].level;
    const auto cost = static_cast<std::int32_t>(static_cast<std::uint32_t>(definition->mpCost) + 12u * rank);
    const auto recipient = FindRegisteredCharacter(request.targetId);
    if (!recipient || !recipient->loadedCharacter || !recipient->loadedCharacter->CanAttack() ||
        recipient->loadedCharacter->properties.map != properties.map || !caster.CanAttack() ||
        (caster.GeneralState() & character_state::skillBlocked) || !caster.weapon.itemId ||
        static_cast<std::int32_t>(properties.currentMp) < cost) {
        const auto abort = protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), properties.x, properties.y);
    }
    bool queued = AttachGroupTwoBuff(*recipient, protocol::StateMarkerType::EnchantWeapon, 900000,
                                     static_cast<std::int32_t>(8u * rank + 16u));
    properties.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(cost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp,
        static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(request.index, client.worldCharacterId,
        recipient->worldCharacterId, static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), properties.x, properties.y) && queued;
}

bool CClientListener::HandleProtectRange(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& caster = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(caster.skills, request.index);
    const auto* definition = skillDefinitions_.Find(caster.characterClass, request.index);
    if (slot == caster.skills.size() || !definition) return true;

    auto& properties = caster.properties;
    // The original reads the kind byte and resolves only the DWORD as a player ID.
    const auto recipient = FindRegisteredCharacter(request.targetId);
    if (!recipient || !recipient->loadedCharacter || !recipient->loadedCharacter->CanAttack() ||
        recipient->loadedCharacter->properties.map != properties.map || !caster.CanAttack() ||
        (caster.GeneralState() & character_state::skillBlocked) || !caster.weapon.itemId ||
        static_cast<std::int32_t>(properties.currentMp) < definition->mpCost) {
        const auto abort = protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), properties.x, properties.y);
    }

    bool queued = AttachGroupTwoBuff(*recipient, protocol::StateMarkerType::ProtectRange, 300000, 0);
    properties.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(definition->mpCost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp,
        static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(request.index, client.worldCharacterId, recipient->worldCharacterId,
        static_cast<std::uint8_t>(caster.skills[slot].level));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), properties.x, properties.y) && queued;
}

bool CClientListener::HandleMageWideFire(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& profile = *client.loadedCharacter;
    auto& properties = profile.properties;
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, request.index);
    const auto* skill = skillDefinitions_.Find(1, request.index);
    if (slot == profile.skills.size() || !skill) return true;
    const auto rank = profile.skills[slot].level;
    const bool ice = request.index == mage_skill::wideIce;
    const auto iceRank = ice ? profile.MagePassiveChannel(1) : 0;
    if (iceRank < 0 || iceRank > 5) return true;
    const auto cost = static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + 6u * rank);
    const auto abort = [&] {
        if (!skill->delay[0]) return true;
        const auto packet = protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), properties.x, properties.y);
    };
    if (!profile.CanAttack() || (profile.GeneralState() & character_state::skillBlocked) ||
        !profile.weapon.itemId || static_cast<std::int32_t>(properties.currentMp) < cost) return abort();
    std::uint32_t centerX = properties.x, centerY = properties.y;
    if (ice) {
        // Wide Ice is caster-centered and its packet contains only the skill index.
    } else if (request.targetKind == protocol::client_to_main::AttackTargetKind::Monster) {
        auto* selected = world_.FindMonster(request.targetId);
        if (!selected || !selected->currentHp || selected->map != properties.map ||
            !maps_.IsTileAvailable(selected->map, selected->x, selected->y, 0x100000)) return abort();
        centerX = selected->x; centerY = selected->y;
    } else if (request.targetKind == protocol::client_to_main::AttackTargetKind::Player) {
        const auto selected = FindRegisteredCharacter(request.targetId);
        if (!selected || !selected->loadedCharacter || !selected->loadedCharacter->CanAttack()) return abort();
        const auto& other = *selected->loadedCharacter;
        std::uint32_t sourceTerrain = 0, targetTerrain = 0;
        if (!maps_.ReadTileAttributes(properties.map, properties.x, properties.y, sourceTerrain) ||
            !maps_.ReadTileAttributes(other.properties.map, other.properties.x, other.properties.y, targetTerrain) ||
            !PermitsPlayerKilling(profile, other, sourceTerrain, targetTerrain)) return abort();
        centerX = other.properties.x; centerY = other.properties.y;
    } else return abort();
    const auto interval = MageFireInterval(skill->delay[0], skill->delay[1], ice ? 0 : profile.MagePassiveChannel(2));
    if (!interval) return true;
    const auto now = tickSource_();
    const auto oldDeadline = profile.skillDeadlines[request.index];
    profile.skillDeadlines[request.index] = now + interval;
    client.nextAttackAt = now + static_cast<std::uint32_t>(profile.AttackSpeed());
    const auto dx = std::int64_t{centerX} - properties.x, dy = std::int64_t{centerY} - properties.y;
    if (dx || dy) properties.direction = PackNormalizedDirection(dx, dy);
    const auto magic = profile.MagicAttack();
    const auto draw = [this] { return random_.Next(); };
    bool queued = true;
    world_.VisitCharactersInTileSquare(centerX, centerY, 2, [&](SceneResident resident) {
        std::uint32_t hp = 0; std::int32_t level = 0; int resistance = 0;
        Monster* monster = nullptr;
        const CMonsterDefinitions::Definition* definition = nullptr;
        std::shared_ptr<Connection> target;
        if (resident.kind == SceneResidentKind::Monster) {
            monster = world_.FindMonster(resident.id);
            if (!monster || !monster->currentHp || monster->map != properties.map ||
                !SupportsMonsterCombat(*monster, properties.level, definition)) return;
            hp = monster->currentHp; level = monster->level;
            resistance = definition ? (definition->resistance[ice ? 1 : 0] + definition->intelligence / 9) / 10 : 0;
        } else {
            target = FindRegisteredCharacter(resident.id);
            if (!target || !target->loadedCharacter || !target->loadedCharacter->CanAttack()) return;
            auto& victim = *target->loadedCharacter;
            std::uint32_t sourceTerrain = 0, targetTerrain = 0;
            if (!maps_.ReadTileAttributes(properties.map, properties.x, properties.y, sourceTerrain) ||
                !maps_.ReadTileAttributes(victim.properties.map, victim.properties.x, victim.properties.y, targetTerrain) ||
                !PermitsPlayerKilling(profile, victim, sourceTerrain, targetTerrain)) return;
            hp = victim.properties.currentHp; level = victim.properties.level;
            resistance = PlayerElementalResistance(victim, ice ? 1 : 0);
        }
        const MageFireInput input{now, oldDeadline, interval, properties.level, level,
            profile.EffectiveAttribute(PlayerAttribute::Intelligence), magic.minimumMagic, magic.maximumMagic,
            resistance, rank, hp, profile.extendedMagicState};
        NormalAttackResult result{};
        if (!(ice ? ResolveMageWideIce(input, draw, result) : ResolveMageWideFire(input, draw, result))) return;
        if (monster) queued = ApplyMonsterAttack(client, *monster, definition, result.hpLoss, 0, false, false) && queued;
        else if (result.hpLoss) {
            auto& victim = *target->loadedCharacter;
            const bool lethal = result.hpLoss >= victim.properties.currentHp;
            if (lethal && (victim.GeneralState() & character_state::playerKilling) && !CanHandlePlayerKillerDeath(*target)) return;
            queued = ClearFreezeOnDamage(*target) && queued;
            target->lastDamageTick = GetTickCount();
            ApplyPlayerKillingRole(profile);
            victim.properties.currentHp -= result.hpLoss;
            if (lethal) queued = ApplyNeutralPlayerDeath(client, *target, now) && queued;
            else queued = SetResting(*target, 0) && queued;
            queued = QueuePartyMemberHealth(*target, victim.MaximumHp()) && queued;
        }
        if (result.hpLoss) {
            const auto packet = protocol::EncodeAreaSkillDamage(request.index, client.worldCharacterId, resident.id,
                static_cast<std::uint16_t>(result.hpLoss), 0,
                ice ? protocol::main_to_client::skill_effect::Form::IceAreaDamage : protocol::main_to_client::skill_effect::Form::AreaDamage);
            queued = BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), properties.x, properties.y) && queued;
            if (iceRank && RollSkillControlEffect(properties.level, level, draw)) {
                if (monster) {
                    auto* survivor = world_.FindMonster(resident.id);
                    if (survivor && survivor->currentHp) {
                        const auto change = survivor->AttachIceSlow(tickSource_(), static_cast<std::uint32_t>(iceRank));
                        if (change != MonsterIceSlowChange::Rejected) {
                            if (change != MonsterIceSlowChange::Refreshed) {
                                const auto state = protocol::EncodeMonsterMagicState(survivor->id, survivor->MagicState());
                                BroadcastWorldSightPacket(survivor->x, survivor->y, state.data(), static_cast<DWORD>(state.size()));
                            }
                            const auto modifier = protocol::EncodeMonsterMovementModifier(survivor->id, survivor->iceSlowMagnitude);
                            BroadcastWorldSightPacket(survivor->x, survivor->y, modifier.data(), static_cast<DWORD>(modifier.size()));
                        }
                    }
                } else if (target && target->loadedCharacter && target->loadedCharacter->CanAttack()) {
                    auto& victim = *target->loadedCharacter;
                    const auto previous = victim.iceSlowActive ? victim.iceSlowMagnitude : 0;
                    const auto change = victim.AttachIceSlow(tickSource_(), static_cast<std::uint32_t>(iceRank));
                    if (change != CharacterProfile::IceSlowChange::Rejected) {
                        if (change != CharacterProfile::IceSlowChange::Refreshed) {
                            victim.magicState |= std::uint64_t{2};
                            const auto state = protocol::EncodePlayerMagicState(target->worldCharacterId, victim.magicState);
                            queued = BroadcastPlayerSightPacket(*target, state.data(), static_cast<DWORD>(state.size()), victim.properties.x, victim.properties.y) && queued;
                        }
                        const ItemModifier movement{ItemModifierProperty::MovementSpeed, victim.iceSlowMagnitude - previous, 0, 0};
                        queued = ApplyItemModifier(*target, victim, movement, true) && queued;
                    }
                }
            }
        }
    });
    properties.currentMp = static_cast<std::uint32_t>((std::max)(static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(cost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp, static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(request.index, client.worldCharacterId, request.targetId, static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), properties.x, properties.y) && queued;
}

bool CClientListener::HandleMageFire(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& profile = *client.loadedCharacter;
    auto& properties = profile.properties;
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, request.index);
    const auto* skill = skillDefinitions_.Find(1, request.index);
    if (slot == profile.skills.size() || !skill) return true;
    const auto rank = profile.skills[slot].level;
    const bool lightning = request.index == mage_skill::lightning;
    const bool shock = request.index == mage_skill::shock;
    const bool spark = request.index == mage_skill::spark;
    const bool callLightning = request.index == mage_skill::callLightning;
    const bool iceLance = request.index == mage_skill::iceLance;
    const bool ice = request.index == mage_skill::ice || iceLance;
    const bool explosion = request.index == mage_skill::fireExplosion;
    const bool spiritBlast = request.index == mage_skill::spiritBlast;
    const bool thunderLightning = request.index == mage_skill::thunderLightning;
    const auto iceRank = ice ? profile.MagePassiveChannel(1) : 0;
    // Authored passive13 has ranks1..5; malformed saved values are not yet supported.
    if (iceRank < 0 || iceRank > 5) return true;
    const auto cost = (spiritBlast || thunderLightning) ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost)+8u*rank) : shock ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + 6u * rank) :
                      explosion || iceLance || callLightning ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + 4u * rank) :
                      spark ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + rank) :
                      lightning ? static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) +
                                                           static_cast<std::uint32_t>(static_cast<std::int32_t>(rank) / 2)) :
                                  MageFireMpCost(skill->mpCost, rank);
    auto* target = request.targetKind == protocol::client_to_main::AttackTargetKind::Monster ?
        world_.FindMonster(request.targetId) : nullptr;
    // Player virtual451530 owns its resistance, PK and lifecycle policy.
    if (request.targetKind == protocol::client_to_main::AttackTargetKind::Player)
        return HandleMagePlayerFire(client, request);
    if (!target || !target->currentHp || target->map != properties.map || !profile.CanAttack() || (profile.magicState & 0x100u) ||
        (profile.GeneralState() & character_state::skillBlocked) || !profile.weapon.itemId ||
        static_cast<std::int32_t>(properties.currentMp) < cost ||
        !maps_.IsTileAvailable(target->map, target->x, target->y, 0x100000)) {
        if (!skill->delay[0]) return true;
        const auto abort = protocol::EncodeActorAction(client.worldCharacterId,
                                                       protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), properties.x, properties.y);
    }
    const CMonsterDefinitions::Definition* definition = nullptr;
    if (!SupportsMonsterCombat(*target, properties.level, definition)) return true;
    const auto timingRank=lightning || shock || spark || callLightning || ice || spiritBlast || thunderLightning ? 0 : profile.MagePassiveChannel(2);
    const auto interval = MageFireInterval(skill->delay[0], skill->delay[1], timingRank);
    // Forced malformed loaded prototypes with zero interval fault in the original division;
    // they are outside the supported configured execution contract.
    if (!interval) return true;
    const auto magic = profile.MagicAttack();
    const auto resistance = definition ? (definition->resistance[spiritBlast ? 4 : lightning || shock || spark || callLightning || thunderLightning ? 2 : ice ? 1 : 0] + definition->intelligence / 9) / 10 : 0;
    const MageFireInput input{tickSource_(), profile.skillDeadlines[request.index], interval,
        properties.level, target->level, profile.EffectiveAttribute(PlayerAttribute::Intelligence), magic.minimumMagic, magic.maximumMagic,
        resistance, rank, target->currentHp, profile.extendedMagicState};
    const auto speed = static_cast<std::uint32_t>(profile.AttackSpeed());
    const auto targetLevel = target->level;
    const auto nextAttackAt = tickSource_() + speed;
    profile.skillDeadlines[request.index] = input.now + interval;
    client.nextAttackAt = nextAttackAt;
    FaceMonster(client, *target);
    NormalAttackResult result{};
    const auto draw = [this] { return random_.Next(); };
    const auto lightningSlot = protocol::FindPersistedSkillSlot(profile.skills, mage_skill::lightning);
    const auto lightningRank = lightningSlot == profile.skills.size() ? -1 : static_cast<std::int32_t>(profile.skills[lightningSlot].level);
    if (!(thunderLightning ? ResolveMageThunderLightning(input, profile.MagePassiveChannel(0),draw,result) :
          spiritBlast ? ResolveMageSpiritBlast(input,draw,result) :
          shock ? ResolveMageShock(input, profile.MagePassiveChannel(0), draw, result) :
          spark ? ResolveMageSpark(input, profile.MagePassiveChannel(0), lightningRank, draw, result) :
          callLightning ? ResolveMageCallLightning(input, profile.MagePassiveChannel(0), draw, result) :
          lightning ? ResolveMageLightning(input, profile.MagePassiveChannel(0), draw, result) :
          iceLance ? ResolveMageIceLance(input, draw, result) : ice ? ResolveMageIce(input, draw, result) :
          explosion ? ResolveMageFireExplosion(input, draw, result) :
          ResolveMageFire(input, draw, result))) return true;
    const bool damageQueued = ApplyMonsterAttack(client, *target, definition, result.hpLoss, 0, false, false);
    properties.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(cost)), 0));
    const auto mp = protocol::EncodePropertyWord(protocol::character_property::currentMp,
                                                  static_cast<std::uint16_t>(properties.currentMp));
    const bool mpQueued = QueueOutput(client, mp.data(), static_cast<DWORD>(mp.size()), true);
    const auto resultFrame = protocol::EncodeSkillAttackResult(request.index, client.worldCharacterId, request.targetId, rank,
        static_cast<std::uint16_t>(result.hpLoss), 0, result.hpLoss ? protocol::main_to_client::AttackResultFlag::Damage :
                                                                 protocol::main_to_client::AttackResultFlag::None);
    const bool resultQueued = BroadcastPlayerSightPacket(client, resultFrame.data(), static_cast<DWORD>(resultFrame.size()), properties.x, properties.y);
    if (iceRank) {
        const bool effectAccepted = RollSkillControlEffect(properties.level, targetLevel, draw);
        auto* survivor = world_.FindMonster(request.targetId);
        if (survivor && survivor->currentHp && effectAccepted) {
            const auto now = tickSource_();
            const auto change = survivor->AttachIceSlow(now, static_cast<std::uint32_t>(iceRank));
            if (change != MonsterIceSlowChange::Rejected) {
                if (change != MonsterIceSlowChange::Refreshed) {
                    const auto state = protocol::EncodeMonsterMagicState(survivor->id, survivor->MagicState());
                    BroadcastWorldSightPacket(survivor->x, survivor->y, state.data(), static_cast<DWORD>(state.size()));
                }
                const auto modifier = protocol::EncodeMonsterMovementModifier(survivor->id, survivor->iceSlowMagnitude);
                BroadcastWorldSightPacket(survivor->x, survivor->y, modifier.data(), static_cast<DWORD>(modifier.size()));
            }
        }
    }
    return resultQueued && damageQueued && mpQueued;
}

} // namespace mainsvrt
