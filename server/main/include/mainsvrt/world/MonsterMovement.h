#pragma once

#include <cstdint>
#include <functional>
#include <vector>

namespace mainsvrt {

constexpr std::uint32_t monsterMovementBlockedAttribute = 0x20000;

struct MonsterPoint {
    int x;
    int y;
};

struct MonsterStep {
    MonsterPoint delta;
    std::uint32_t interval;
};

enum class MonsterCollision { TerrainOnly, IncludeResidents };
using MonsterPositionCheck = std::function<bool(MonsterPoint, MonsterCollision)>;

bool WithinMonsterRadius(std::int64_t dx, std::int64_t dy, std::int64_t radius);
MonsterPoint NormalizeMonsterStep(MonsterPoint delta);
MonsterStep ComputeMonsterDirectStep(MonsterPoint source, MonsterPoint target, int range,
                                    std::uint32_t baseInterval);
bool IsMonsterSegmentClear(MonsterPoint start, MonsterPoint delta, const MonsterPositionCheck& check);
bool FindMonsterPath(MonsterPoint start, MonsterPoint target, int range, const MonsterPositionCheck& check,
                     std::vector<MonsterPoint>& path);

} // namespace mainsvrt
