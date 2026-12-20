#include "ClientConnection.h"

#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CocoonTransformPackets.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/world/CocoonForm.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/world/WorldMaps.h"

#include <algorithm>

namespace mainsvrt {
namespace {

constexpr std::uint32_t forbiddenCocoonTerrain = 0x20000;
constexpr std::uint32_t disallowedCocoonState = character_state::privateShop | character_state::fishTrap;
constexpr std::uint32_t cocoonSelfDurationMs = 15000;
constexpr std::uint32_t demolitionStunDurationMs = 5000;
constexpr int cocoonSkillClass = -1;
constexpr auto cocoonAttackProtection = (std::uint64_t{0x2000} << 32) | 0x10080100u;
constexpr std::uint32_t guildWarTerrain = 0x100000;

auto FindWornCocoon(CharacterProfile& profile)
{
    return std::find_if(profile.inventory.begin(), profile.inventory.end(), [](const protocol::InventoryItem& item) {
        return item.cocoon.present && (item.info & protocol::item_info::equipped);
    });
}

} // namespace

bool CClientListener::ApplyCocoonModifiers(Connection& client, const ItemModifier* modifiers, std::size_t count,
                                           bool apply, bool loading)
{
    const auto character = client.loadedCharacter;
    bool queued = true;
    for (std::size_t index = 0; index < count; ++index) {
        queued = ApplyItemModifier(client, *character, modifiers[index], apply, loading) && queued;
        if (client.loadedCharacter != character || character->deleting) return false;
    }
    return queued;
}

bool CClientListener::ApplyCocoonWear(Connection& client, std::uint8_t grade, std::uint8_t species, bool apply, bool loading)
{
    const auto modifiers = CocoonWearModifiers(grade, species);
    client.loadedCharacter->cocoonSpecies = apply ? species : 0;
    return ApplyCocoonModifiers(client, modifiers.data(), modifiers.size(), apply, loading);
}

bool CClientListener::HandleCocoonEquipment(Connection& client, protocol::InventoryItem& item, bool putOn)
{
    const auto character = client.loadedCharacter;
    const auto worn = FindWornCocoon(*character);
    const auto equipped = (item.info & protocol::item_info::equipped) != 0;
    if (putOn) {
        if (equipped || item.cocoon.grade > character->properties.level) return true;
        if (worn != character->inventory.cend()) {
            const auto refusal = protocol::EncodeCocoonTransformRefusal(
                protocol::main_to_client::cocoon_transform::Refusal::SlotOccupied);
            return QueueOutput(client, refusal.data(), static_cast<DWORD>(refusal.size()), true);
        }
        item.info |= protocol::item_info::equipped;
    } else {
        if (!equipped || worn == character->inventory.cend() || worn->id != item.id ||
            (character->GeneralState() & character_state::transformed)) return true;
        item.info &= ~protocol::item_info::equipped;
        item.cocoon.recoveryVisits = 0;
    }

    const auto saved = item;
    const auto characterId = client.characterId;
    const auto frame = protocol::EncodeEquipmentChange(client.worldCharacterId, item.id, item.index, putOn);
    bool queued = ApplyCocoonWear(client, saved.cocoon.grade, saved.cocoon.species, putOn);
    if (client.loadedCharacter != character || character->deleting) return false;
    queued = QueueOutput(client, frame.data(), static_cast<DWORD>(frame.size()), true) && queued;
    if (putOn) return database_.PutOnItem(saved.id) && queued;
    const bool removed = database_.PutOffItem(saved.id);
    return database_.SaveCocoonProgress(characterId, saved) && removed && queued;
}

bool CClientListener::HandleCocoonTransformation(Connection& client, std::uint8_t row,
                                                const std::uint8_t* bytes, std::size_t size)
{
    using namespace protocol;
    using client_to_main::cocoon_transform::Mode;
    using main_to_client::cocoon_transform::Action;
    using main_to_client::cocoon_transform::Refusal;
    CocoonTransformRequest request{};
    if (!DecodeCocoonTransformRequest(row, bytes, size, request)) return true;
    if (request.mode == Mode::Exit) return EndCocoonTransformation(client);

    const auto character = client.loadedCharacter;
    const auto state = character->GeneralState();
    if (!IsCocoonTier(request.tier) || (state & disallowedCocoonState)) return true;
    const auto& position = character->properties;
    const auto refuse = [&](Refusal reason) {
        const auto frame = EncodeCocoonTransformRefusal(reason);
        return QueueOutput(client, frame.data(), static_cast<DWORD>(frame.size()), true);
    };
    std::uint32_t attributes = 0;
    if (maps_.ReadTileAttributes(position.map, position.x, position.y, attributes) && (attributes & forbiddenCocoonTerrain))
        return refuse(Refusal::ForbiddenTerrain);
    if (!HasCocoonRage(position.rage, request.tier)) return refuse(Refusal::InsufficientRage);
    if (state & character_state::transformed) return true;

    if (request.mode == Mode::Prepare) {
        const auto frame = EncodeCocoonTransformAction(client.worldCharacterId, Action::Prepare, request.tier);
        return BroadcastPlayerSightPacket(client, frame.data(), static_cast<DWORD>(frame.size()), position.x, position.y);
    }
    if (request.mode != Mode::Activate) return true;
    const auto cocoon = FindWornCocoon(*character);
    if (cocoon == character->inventory.cend() || !CocoonGradeAllowsTier(cocoon->cocoon.grade, request.tier)) return true;
    const auto plan = CocoonActivationModifiers(request.tier, character->cocoonSpecies);
    const bool queued = ApplyCocoonModifiers(client, plan.modifiers.data(), plan.count, true, false);
    if (client.loadedCharacter != character || character->deleting) return false;
    character->cocoonTier = request.tier;
    character->generalState |= character_state::transformed; // The original activation does not send general state.
    const auto frame = EncodeCocoonTransformAction(client.worldCharacterId, Action::Activate,
        CocoonAppearance(character->cocoonSpecies, request.tier));
    return BroadcastPlayerSightPacket(client, frame.data(), static_cast<DWORD>(frame.size()), position.x, position.y) && queued;
}

bool CClientListener::EndCocoonTransformation(Connection& client)
{
    const auto character = client.loadedCharacter;
    if (!character || !character->cocoonTier || !(character->GeneralState() & character_state::transformed)) return true;
    const auto plan = CocoonActivationModifiers(character->cocoonTier, character->cocoonSpecies);
    const bool queued = ApplyCocoonModifiers(client, plan.modifiers.data(), plan.count, false, false);
    if (client.loadedCharacter != character || character->deleting) return false;
    character->cocoonTier = 0;
    return SetGeneralState(client, character_state::transformed, false) && queued;
}

bool CClientListener::HandleCocoonSkill(Connection& client, std::uint8_t row, const std::uint8_t* bytes, std::size_t size)
{
    using namespace protocol;
    std::uint8_t slot = 0;
    using namespace client_to_main::cocoon_transform;
    if (!DecodeCocoonSkill(row, bytes, size, slot) ||
        (slot != lightningBlastSkill && slot != tempestSkill && slot != furySkill && slot != sureCriticalSkill && slot != fatalBlowSkill &&
         slot != demolitionSkill && slot != dexterityStrikeSkill && slot != shadowFangSkill)) return true;
    const auto character = client.loadedCharacter;
    const auto* definition = skillDefinitions_.Find(cocoonSkillClass, slot);
    if (!definition || definition->transformationSpecies != character->cocoonSpecies ||
        !(character->GeneralState() & character_state::transformed) ||
        character->cocoonTier < definition->minimumLevel ||
        FindWornCocoon(*character) == character->inventory.cend()) return true;
    if (slot == shadowFangSkill) {
        ShadowFangRequest request{};
        return !DecodeShadowFangRequest(row, bytes, size, request) ||
            HandleCocoonShadowFang(client, request, definition->rageCost);
    }
    if (slot == tempestSkill) {
        // 484710 is caster-centered; there is no target in this request.
        if (size != 1) return true;
        const auto interval = static_cast<std::uint32_t>(definition->delay[0]) +
            static_cast<std::uint32_t>(definition->delay[1]);
        return interval == 0 || HandleCocoonTempest(client, definition->rageCost, interval, definition->delay[0] != 0);
    }
    if (slot != furySkill && slot != sureCriticalSkill) {
        ActiveSkillRequest request{};
        if (!DecodeActiveSkillRequest(row, bytes, size, request)) return true;
        const auto interval = static_cast<std::uint32_t>(definition->delay[0]) +
            static_cast<std::uint32_t>(definition->delay[1]);
        if (slot == lightningBlastSkill && !interval) return true;
        return HandleCocoonMonsterSkill(client, request, definition->rageCost, interval ? interval : 1u,
                                        definition->delay[0] != 0);
    }
    if (!character->CanAttack() || !character->weapon.itemId) return true;

    auto& position = character->properties;
    std::uint32_t remaining = 0;
    if (!TryDebitCocoonSkillRage(position.rage, definition->rageCost, remaining)) return true;
    const auto effect = slot == sureCriticalSkill ? StateMarkerType::CocoonSureCritical : StateMarkerType::CocoonFury;
    bool queued = AttachGroupTwoBuff(client, effect, cocoonSelfDurationMs, 0);
    if (client.loadedCharacter != character || character->deleting) return false;

    position.rage = remaining;
    const auto rage = EncodeRageNotice(remaining);
    queued = QueueOutput(client, rage.data(), static_cast<DWORD>(rage.size()), true) && queued;
    if (client.loadedCharacter != character || character->deleting) return false;
    const auto result = EncodeSupportSkillResult(slot, client.worldCharacterId, client.worldCharacterId, 0);
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), position.x, position.y) && queued;
}

bool CClientListener::HandleCocoonShadowFang(Connection& client, const protocol::ShadowFangRequest& request,
                                             std::int32_t rageCost)
{
    using namespace protocol;
    const auto owner = client.loadedCharacter;
    auto& source = *owner;
    auto& position = source.properties;
    const auto abort = [&] {
        const auto packet = EncodeActorAction(client.worldCharacterId, main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), position.x, position.y);
    };

    // 48B230 calls the 491460 skill movement owner before resolving the target.
    bool moved = false;
    if (!ApplyMovement(client, request.delta, true, &moved) || client.loadedCharacter != owner || source.deleting) return false;
    if (!moved) {
        const auto denial = EncodeCocoonTransformRefusal(main_to_client::cocoon_transform::Refusal::RelocationDenied);
        const bool queued = QueueOutput(client, denial.data(), static_cast<DWORD>(denial.size()), true);
        if (client.loadedCharacter != owner || source.deleting) return false;
        return abort() && queued;
    }

    using client_to_main::AttackTargetKind;
    auto* target = request.targetKind == static_cast<std::uint8_t>(AttackTargetKind::Monster) ?
        world_.FindMonster(request.targetId) : nullptr;
    std::uint32_t remaining = 0;
    if (!target || target->race != monster_race::ordinary || !target->currentHp || target->map != position.map ||
        !source.CanAttack() || !source.weapon.itemId || (source.magicState & cocoonAttackProtection) ||
        !maps_.IsTileAvailable(target->map, target->x, target->y, guildWarTerrain) ||
        !TryDebitCocoonSkillRage(position.rage, rageCost, remaining)) return abort();

    const auto now = tickSource_();
    if (RollSkillControlEffect(position.level, target->level, [this] { return random_.Next(); })) {
        for (const bool effect22 : {false, true}) {
            const auto change = target->AttachShadowFangMarker(now, effect22);
            if (change == MonsterEffectChange::Added || change == MonsterEffectChange::Reactivated) {
                const auto state = EncodeMonsterMagicState(target->id, target->MagicState());
                BroadcastWorldSightPacket(target->x, target->y, state.data(), static_cast<DWORD>(state.size()));
            }
        }
    }
    if (!RecordMonsterHostility(*target, client.worldCharacterId, 0)) return false;
    if (client.loadedCharacter != owner || source.deleting) return false;
    position.rage = remaining;
    const auto rage = EncodeRageNotice(remaining);
    const bool queued = QueueOutput(client, rage.data(), static_cast<DWORD>(rage.size()), true);
    if (client.loadedCharacter != owner || source.deleting) return false;
    const auto result = EncodeSupportSkillResult(client_to_main::cocoon_transform::shadowFangSkill,
        client.worldCharacterId, request.targetId, 0);
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), position.x, position.y) && queued;
}

bool CClientListener::HandleCocoonTempest(Connection& client, std::int32_t rageCost, std::uint32_t interval, bool announceFailure)
{
    using namespace protocol;
    constexpr auto slot = client_to_main::cocoon_transform::tempestSkill;
    const auto owner = client.loadedCharacter;
    auto& source = *owner;
    auto& position = source.properties;
    std::uint32_t remaining = 0;
    if (!source.CanAttack() || !source.weapon.itemId || !TryDebitCocoonSkillRage(position.rage, rageCost, remaining)) {
        if (!announceFailure) return true;
        const auto abort = EncodeActorAction(client.worldCharacterId, main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), position.x, position.y);
    }

    const auto now = tickSource_();
    const auto oldDeadline = source.cocoonTempestDeadline;
    source.cocoonTempestDeadline = now + interval;
    client.nextAttackAt = now + static_cast<std::uint32_t>(source.AttackSpeed());
    const auto magic = source.MagicAttack();
    const auto draw = [this] { return random_.Next(); };
    bool queued = true;
    world_.VisitCharactersInTileSquare(position.x, position.y, 2, [&](SceneResident resident) {
        if (resident.kind != SceneResidentKind::Monster || client.loadedCharacter != owner || source.deleting) return;
        auto* target = world_.FindMonster(resident.id);
        const CMonsterDefinitions::Definition* definition = nullptr;
        if (!target || !target->currentHp || target->map != position.map || target->race != monster_race::ordinary ||
            !maps_.IsTileAvailable(target->map, target->x, target->y, guildWarTerrain) ||
            !SupportsMonsterCombat(*target, position.level, definition)) return;

        const auto level = target->level;
        const auto resistance = (definition->resistance[1] + definition->intelligence / 9) / 10;
        NormalAttackInput input{now, oldDeadline, interval, position.level, level, 0, 0,
            magic.minimumMagic, magic.maximumMagic, 0, 0, target->currentHp, source.extendedMagicState, 0, false, true};
        input.fatalChance = source.SkillInternal31(true);
        input.fatalPower = source.SkillInternal31(false);
        input.forcedFatal = (source.magicState & cocoonSureCriticalMagicMask) != 0;
        NormalAttackResult result{};
        if (!ResolveCocoonTempest(input, position.intelligence, resistance, draw, result)) return;
        queued = ApplyMonsterAttack(client, *target, definition, result.hpLoss, 0, result.fatal) && queued;
        if (!result.hpLoss || client.loadedCharacter != owner || source.deleting) return;
        const auto damage = EncodeAreaSkillDamage(slot, client.worldCharacterId, resident.id,
            static_cast<std::uint16_t>(result.hpLoss), 0, main_to_client::skill_effect::Form::TempestAreaDamage);
        queued = BroadcastPlayerSightPacket(client, damage.data(), static_cast<DWORD>(damage.size()), position.x, position.y) && queued;
        if (!RollSkillControlEffect(position.level, level, draw)) return;
        auto* survivor = world_.FindMonster(resident.id);
        if (!survivor || !survivor->currentHp) return;
        const auto publishState = [&] {
            const auto packet = EncodeMonsterMagicState(survivor->id, survivor->MagicState());
            BroadcastWorldSightPacket(survivor->x, survivor->y, packet.data(), static_cast<DWORD>(packet.size()));
        };
        const auto slow = survivor->AttachMovementSlow(now, 8000, -50);
        if (slow != MonsterEffectChange::Rejected) {
            if (slow != MonsterEffectChange::Refreshed) publishState();
            const auto packet = EncodeMonsterMovementModifier(survivor->id, survivor->iceSlowMagnitude);
            BroadcastWorldSightPacket(survivor->x, survivor->y, packet.data(), static_cast<DWORD>(packet.size()));
        }
        const auto marker = survivor->AttachTempestMarker(now);
        if (marker == MonsterEffectChange::Added || marker == MonsterEffectChange::Reactivated) publishState();
    });
    if (client.loadedCharacter != owner || source.deleting) return false;
    position.rage = remaining;
    const auto rage = EncodeRageNotice(remaining);
    queued = QueueOutput(client, rage.data(), static_cast<DWORD>(rage.size()), true) && queued;
    if (client.loadedCharacter != owner || source.deleting) return false;
    const auto result = EncodeSupportSkillResult(slot, client.worldCharacterId, client.worldCharacterId, 0);
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), position.x, position.y) && queued;
}

bool CClientListener::HandleCocoonMonsterSkill(Connection& client, const protocol::ActiveSkillRequest& request,
                                               std::int32_t cost, std::uint32_t interval, bool announceFailure)
{
    using namespace protocol;
    using client_to_main::AttackTargetKind;
    auto* target = request.targetKind == AttackTargetKind::Monster ? world_.FindMonster(request.targetId) : nullptr;
    if (request.targetKind == AttackTargetKind::Player && FindRegisteredCharacter(request.targetId)) return true;
    if (target && target->race != monster_race::ordinary) return true;

    const auto character = client.loadedCharacter;
    auto& source = *character;
    auto& position = source.properties;
    std::uint32_t remaining = 0;
    if (!target || !target->currentHp || target->map != position.map || !source.CanAttack() ||
        (source.magicState & cocoonAttackProtection) || !source.weapon.itemId ||
        !maps_.IsTileAvailable(target->map, target->x, target->y, guildWarTerrain) ||
        !TryDebitCocoonSkillRage(position.rage, cost, remaining)) {
        if (!announceFailure) return true;
        const auto abort = EncodeActorAction(client.worldCharacterId, main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), position.x, position.y);
    }

    const CMonsterDefinitions::Definition* definition = nullptr;
    if (!SupportsMonsterCombat(*target, position.level, definition)) return true;
    const auto stats = source.PhysicalAttack();
    const auto dodge = definition->dodge + definition->dexterity / 3;
    const auto defense = source.characterClass == 2 ? definition->rangedDefense : definition->meleeDefense;
    const auto skill = request.index == client_to_main::cocoon_transform::demolitionSkill ?
        CocoonPhysicalSkill::Demolition : CocoonPhysicalSkill::FatalBlow;
    // 48B170 shares the physical executor with 48AF60 but reads base DEX at +50.
    const bool dexterityStrike = request.index == client_to_main::cocoon_transform::dexterityStrikeSkill;
    const bool lightning = request.index == client_to_main::cocoon_transform::lightningBlastSkill;
    auto& deadline = lightning ? source.cocoonLightningDeadline :
        source.cocoonPhysicalDeadlines[dexterityStrike ? 2u : static_cast<std::size_t>(skill)];
    const auto attribute = dexterityStrike ? position.dexterity : position.strength;
    NormalAttackInput input{tickSource_(), deadline, interval, position.level,
        target->level, stats.hit, dodge, stats.minimumAttack, stats.maximumAttack, defense,
        definition->absorption, target->currentHp, source.extendedMagicState, 0, false, true};
    input.forcedHit = (source.magicState & cocoonFuryMagicMask) != 0;
    input.fatalChance = source.SkillInternal31(true);
    input.fatalPower = source.SkillInternal31(false);
    input.forcedFatal = (source.magicState & cocoonSureCriticalMagicMask) != 0;
    NormalAttackResult result{};
    const auto draw = [this] { return random_.Next(); };
    if (lightning) {
        const auto magic = source.MagicAttack();
        input.minimumAttack = magic.minimumMagic;
        input.maximumAttack = magic.maximumMagic;
        const auto resistance = (definition->resistance[2] + definition->intelligence / 9) / 10;
        if (!ResolveCocoonLightningBlast(input, position.intelligence, resistance, draw, result)) return true;
    } else if (!ResolveCocoonPhysicalSkill(input, skill, attribute, draw, result)) return true;
    deadline = result.nextAction;
    client.nextAttackAt = tickSource_() + static_cast<std::uint32_t>(source.AttackSpeed());
    FaceMonster(client, *target);
    if (result.controlHit) {
        const auto change = target->AttachStun(tickSource_(), demolitionStunDurationMs);
        if (change == MonsterEffectChange::Added || change == MonsterEffectChange::Reactivated) {
            const auto state = EncodeMonsterMagicState(target->id, target->MagicState());
            BroadcastWorldSightPacket(target->x, target->y, state.data(), static_cast<DWORD>(state.size()));
        }
    }
    bool queued = ApplyMonsterAttack(client, *target, definition, result.hpLoss, 0, result.fatal);
    if (client.loadedCharacter != character || source.deleting) return false;

    position.rage = remaining;
    const auto rage = EncodeRageNotice(remaining);
    queued = QueueOutput(client, rage.data(), static_cast<DWORD>(rage.size()), true) && queued;
    if (client.loadedCharacter != character || source.deleting) return false;
    using main_to_client::AttackResultFlag;
    const auto flags = static_cast<AttackResultFlag>((result.hpLoss ? static_cast<unsigned>(AttackResultFlag::Damage) : 0u) |
        (result.fatal ? static_cast<unsigned>(AttackResultFlag::Fatal) : 0u));
    const auto frame = EncodeSkillAttackResult(request.index, client.worldCharacterId, request.targetId, 0,
        static_cast<std::uint16_t>(result.hpLoss), 0, flags);
    return BroadcastPlayerSightPacket(client, frame.data(), static_cast<DWORD>(frame.size()), position.x, position.y) && queued;
}

bool CClientListener::RecoverCocoonTransformation(Connection& client, std::uint32_t now)
{
    auto& character = *client.loadedCharacter;
    if (!(character.GeneralState() & character_state::transformed)) return true;
    const auto visit = PlanCocoonRageVisit(character.cocoonTier, character.properties.rage, client.nextCocoonRage, now);
    if (visit.action == CocoonRageVisit::Action::Quiet) return true;
    if (visit.action == CocoonRageVisit::Action::Exit) return EndCocoonTransformation(client);
    character.properties.rage = visit.rage;
    const auto notice = protocol::EncodeRageNotice(visit.rage);
    const bool queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true);
    client.nextCocoonRage = visit.nextDeadline;
    return queued;
}

bool CClientListener::VisitCocoonGrowth(Connection& client, CocoonGrowthSource source)
{
    const auto character = client.loadedCharacter;
    const auto item = FindWornCocoon(*character);
    if (item == character->inventory.end() || item->invalidated) return true;
    const auto oldGrade = item->cocoon.grade;
    const auto growth = PlanCocoonGrowth(item->cocoon.recoveryVisits, item->cocoon.experience, oldGrade,
                                        character->properties.level, source);
    item->cocoon.recoveryVisits = growth.recoveryVisits;
    if (!growth.publish) return true;
    item->cocoon.experience = growth.experience;
    item->cocoon.grade = growth.grade;
    const auto updated = *item;
    if (growth.grade != oldGrade) {
        const auto oldModifiers = CocoonWearModifiers(oldGrade, updated.cocoon.species);
        const auto newModifiers = CocoonWearModifiers(growth.grade, updated.cocoon.species);
        for (std::size_t index = 0; index < newModifiers.size(); ++index) {
            auto change = newModifiers[index];
            change.first -= oldModifiers[index].first;
            if (!change.first) continue;
            if (!ApplyItemModifier(client, *character, change, true) || client.loadedCharacter != character ||
                character->deleting) return false;
        }
        database_.SaveCocoonProgress(client.characterId, updated, protocol::main_to_db::CocoonProgressMode::GradeChanged);
    }
    const auto frame = protocol::EncodeCocoonGrowth(updated);
    return QueueOutput(client, frame.data(), static_cast<DWORD>(frame.size()), true);
}

} // namespace mainsvrt
