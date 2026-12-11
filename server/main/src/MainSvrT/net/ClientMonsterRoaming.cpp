#include "ClientConnection.h"

#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/world/MonsterMovement.h"

namespace mainsvrt {

void CClientListener::MoveRoamingMonster(Monster& monster, const CMonsterDefinitions::Definition& definition,
                                         std::uint32_t now)
{
    constexpr int tileSize = surface_grid::pixelsPerTile;
    constexpr unsigned coordinateChoices = 2 * tileSize + 1;
    constexpr std::uint32_t stopInterval = 20000;
    const auto dx = static_cast<int>(random_.Next() % coordinateChoices) - tileSize;
    const auto dy = static_cast<int>(random_.Next() % coordinateChoices) - tileSize;
    const auto step = NormalizeMonsterStep({dx, dy});
    const MonsterPoint start{static_cast<int>(monster.x), static_cast<int>(monster.y)};
    const auto available = [&](MonsterPoint point, MonsterCollision collision) {
        return CanMonsterTraverse(monster, point, collision);
    };
    if ((!step.x && !step.y) || !IsMonsterSegmentClear(start, step, available)) {
        // The original decrements even when the candidate failed before incrementing.
        --monster.roamStepCount;
        return;
    }

    const bool stopped = (++monster.roamStepCount & 3u) == 0;
    if (!MoveMonsterAndBroadcast(monster, step, protocol::main_to_client::monster_movement::Mode::Walk, stopped)) {
        --monster.roamStepCount;
        return;
    }
    monster.nextMovement = now + (stopped ? stopInterval : monster.MovementInterval(static_cast<std::uint32_t>(definition.walkInterval)));
    if (!stopped || definition.ai != 2) {
        return;
    }

    // Loaded ordinary profiles have no admin grade or magic-state effects.
    const auto targetId = world_.FindPlayerInTileRings(monster.x, monster.y, definition.sightRange / tileSize,
        [&](std::uint32_t id) {
            const auto player = FindWorldCharacter(id);
            return player && IsNormalMonsterTarget(*player) && !player->entryProtected;
        });
    if (targetId) {
        SelectMonsterTarget(monster, targetId);
    }
}

} // namespace mainsvrt
