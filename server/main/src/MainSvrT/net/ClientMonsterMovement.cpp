#include "ClientConnection.h"

#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/MonsterMovement.h"

#include <new>

namespace mainsvrt {
namespace {

bool FindChaseStep(Monster& monster, MonsterPoint start, MonsterPoint target, int range,
                   std::uint32_t baseInterval, const MonsterPositionCheck& check, MonsterStep& step)
{
    if (monster.nextChasePoint < monster.chasePath.size()) {
        step.interval = baseInterval;
    } else {
        step = ComputeMonsterDirectStep(start, target, range, baseInterval);
        if (IsMonsterSegmentClear(start, step.delta, check)) {
            return true;
        }
        monster.nextChasePoint = 0;
        if (!FindMonsterPath(start, target, range, check, monster.chasePath)) {
            return false;
        }
    }

    const auto point = monster.chasePath[monster.nextChasePoint++];
    step.delta = {point.x - start.x, point.y - start.y};
    if (step.delta.x && step.delta.y) {
        step.interval = 14 * baseInterval / 10;
    }
    return true;
}

} // namespace

void CClientListener::MoveChasingMonster(Monster& monster, const CharacterProperties& target,
                                         const CMonsterDefinitions::Definition& definition, std::uint32_t now)
{
    const MonsterPoint start{static_cast<int>(monster.x), static_cast<int>(monster.y)};
    const MonsterPoint destination{static_cast<int>(target.x), static_cast<int>(target.y)};
    MonsterStep step{};
    bool found = false;
    try {
        const MonsterPositionCheck available = [&](MonsterPoint point, MonsterCollision collision) {
            return CanMonsterTraverse(monster, point, collision);
        };
        found = FindChaseStep(monster, start, destination, definition.attackRange,
                             monster.MovementInterval(static_cast<std::uint32_t>(definition.runInterval)), available, step);
    } catch (const std::bad_alloc&) {
        log_.Add(CLog::Error, "Could not plan monster chase.");
    }

    using protocol::main_to_client::monster_movement::Mode;
    if (found && MoveMonsterAndBroadcast(monster, step.delta, Mode::Run, false)) {
        monster.nextMovement = monster.nextAction = now + step.interval;
    } else {
        MoveMonsterAndBroadcast(monster, {0, 0}, Mode::Walk, true);
        ClearMonsterTarget(monster);
    }
}

bool CClientListener::CanMonsterTraverse(const Monster& monster, MonsterPoint point,
                                         MonsterCollision collision) const noexcept
{
    return point.x >= 0 && point.y >= 0 &&
        world_.CanMonsterOccupy(monster.map, monster.id, static_cast<std::uint32_t>(point.x),
                                static_cast<std::uint32_t>(point.y), collision);
}

bool CClientListener::MoveMonsterAndBroadcast(Monster& monster, MonsterPoint delta,
                                              protocol::main_to_client::monster_movement::Mode mode, bool stopped)
{
    if (delta.x < -128 || delta.x > 127 || delta.y < -128 || delta.y > 127) {
        log_.Add(CLog::Error, "invalid monster move(%d : %d, %d)", static_cast<int>(monster.id), delta.x, delta.y);
        return false;
    }
    const auto oldX = monster.x;
    const auto oldY = monster.y;
    const auto x = oldX + static_cast<std::uint32_t>(delta.x);
    const auto y = oldY + static_cast<std::uint32_t>(delta.y);
    if (!world_.MoveMonster(monster.id, x, y)) {
        return false;
    }
    if (delta.x || delta.y) {
        monster.direction = PackNormalizedDirection(delta.x, delta.y);
    }

    const auto movement = protocol::EncodeMonsterMovement(monster.id, static_cast<std::int8_t>(delta.x),
        static_cast<std::int8_t>(delta.y), mode, stopped);
    const auto removed = protocol::EncodeMonsterRemoved(monster.id);
    const auto created = protocol::EncodeMonsterCreated(monster);
    world_.VisitMovement(oldX, oldY, x, y, [&](SceneResident resident, SceneChange change) {
        if (resident.kind != SceneResidentKind::Player) {
            return;
        }
        const auto viewer = FindWorldCharacter(resident.id);
        if (!viewer || viewer->finishAfterWrite) {
            return;
        }
        switch (change) {
        case SceneChange::Common:
            QueueOutput(*viewer, movement.data(), static_cast<DWORD>(movement.size()), true);
            break;
        case SceneChange::Entered:
            QueueOutput(*viewer, created.data(), static_cast<DWORD>(created.size()), true);
            break;
        case SceneChange::Left:
            QueueOutput(*viewer, removed.data(), static_cast<DWORD>(removed.size()), true);
            break;
        }
    });
    return true;
}

} // namespace mainsvrt
