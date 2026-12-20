#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <new>

namespace mainsvrt {

CSealBossSummons::SpawnResult CClientListener::SpawnEggChild(Monster& parent, int index,
                                                             std::int32_t x, std::int32_t y)
{
    using Result = CSealBossSummons::SpawnResult;
    if (x < 0 || y < 0 || !maps_.IsTileAvailable(parent.map, static_cast<std::uint32_t>(x),
                                                  static_cast<std::uint32_t>(y), monsterMovementBlockedAttribute)) return Result::Failed;
    const auto* definition = monsterDefinitions_.Find(index);
    if (!definition || (index != 312 && index != 313) || definition->race != (index == 312 ? 7 : 8)) return Result::Failed;
    const auto country = static_cast<unsigned>(config_.country) & 31u;
    if (!(definition->countries & (std::uint32_t{1} << country))) return Result::CountOnly;
    const std::int64_t health = definition->health;
    const auto hp = static_cast<std::uint32_t>(std::int64_t{definition->hp} +
        52 * std::int64_t{definition->level} / 3 + 2 * health * health / 10 + 115);
    Monster child{AllocateWorldId(), parent.map, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y),
                  hp, hp, definition->level, definition->index, 0, 1, static_cast<std::uint8_t>(definition->race)};
    child.eggRole = index == 312 ? MonsterEggRole::Egg : MonsterEggRole::Larva;
    child.eggDeadline = tickSource_() + (index == 312 ? 140000u : 120000u);
    child.eggParentSummons = parent.eggSummons;
    child.nextAction = child.recoveryDeadline = tickSource_();
    if (index == 312) {
        try { child.eggSummons = std::make_shared<CSealBossSummons>(); }
        catch (const std::bad_alloc&) { return Result::Failed; }
    } else child.nextMovement = tickSource_();
    if (!world_.PlaceMonster(child)) return Result::Failed;
    if (index == 312) {
        // 439CA4 publishes the egg state before 43A09E assigns its location.
        // Tile (-1,-1) with radius 25 clips to [0,24] on both axes. The
        // subsequent creation frame uses the actual spawn coordinates.
        const auto state = protocol::EncodePlayerState(child.id, 0x2000u);
        world_.VisitPlayersInTileSquare(0, 0, 24, [&](std::uint32_t id) {
            const auto recipient = FindWorldCharacter(id);
            if (recipient && recipient->loadedCharacter && !recipient->finishAfterWrite &&
                recipient->loadedCharacter->properties.map == child.map) {
                QueueOutput(*recipient, state.data(), static_cast<DWORD>(state.size()), true);
            }
        });
    }
    const auto packet = protocol::EncodeMonsterCreated(child);
    BroadcastWorldSightPacket(child.x, child.y, packet.data(), static_cast<DWORD>(packet.size()));
    return Result::Created;
}

void CClientListener::VisitEggSummons(Monster& parent)
{
    if (!parent.eggSummons) return;
    parent.eggSummons->Visit(static_cast<std::int32_t>(parent.x), static_cast<std::int32_t>(parent.y),
        [this] { return random_.Next(); },
        [this, &parent](int index, std::int32_t x, std::int32_t y) { return SpawnEggChild(parent, index, x, y); });
}

void CClientListener::VisitEggLifecycle(Monster& monster, std::uint32_t now)
{
    if (monster.IsCorpse() || !monster.currentHp) return;
    if (monster.eggRole == MonsterEggRole::Egg || monster.eggRole == MonsterEggRole::Larva) {
        if (now < monster.eggDeadline) return;
        if (monster.eggRole == MonsterEggRole::Egg && monster.eggSummons) {
            monster.eggSummons->Add(313, 1, 3, 2, static_cast<std::int32_t>(monster.x), static_cast<std::int32_t>(monster.y));
            VisitEggSummons(monster);
            VisitEggSummons(monster);
        }
        const auto death = protocol::EncodeActorAction(monster.id, protocol::main_to_client::ActorAction::Death);
        BroadcastWorldSightPacket(monster.x, monster.y, death.data(), static_cast<DWORD>(death.size()));
        RemoveGeneratedMonster(monster);
        return;
    }
    if (monster.eggRole != MonsterEggRole::Parent) return;
    const auto* skill = skillDefinitions_.Find(-2, 16);
    if (!skill) return;
    if (monster.eggPreparing) {
        if (now < monster.eggPreparationDeadline) return;
        monster.eggPreparing = false;
        monster.nextAction = monster.nextMovement = now + static_cast<std::uint32_t>(skill->delay[2]);
        const auto result = protocol::EncodeSupportSkillResult(16, monster.id, monster.id, 1);
        BroadcastWorldSightPacket(monster.x, monster.y, result.data(), static_cast<DWORD>(result.size()));
        const auto packed = skill->packedValue2;
        if (monster.eggSummons) monster.eggSummons->Add(skill->transformationSpecies,
            static_cast<std::int32_t>(packed) >> 16, static_cast<std::int32_t>((packed >> 8) & 0xffu),
            static_cast<std::int32_t>(packed & 0xffu), static_cast<std::int32_t>(monster.x), static_cast<std::int32_t>(monster.y));
        return;
    }
    VisitEggSummons(monster);
    if (!monster.eggDeadline) monster.eggDeadline = now + 12000u;
    if (now < monster.eggDeadline) return;
    monster.eggDeadline = now + 120000u;
    if (monster.aiState == MonsterAiState::Attack) return;
    monster.eggPreparing = true;
    monster.eggPreparationDeadline = now + static_cast<std::uint32_t>(skill->delay[0]);
    const auto prepare = protocol::EncodeSkillPreparation(monster.id, 16, monster.id);
    BroadcastWorldSightPacket(monster.x, monster.y, prepare.data(), static_cast<DWORD>(prepare.size()));
}

} // namespace mainsvrt
