#include "mainsvrt/world/MonsterGenerator.h"

#include <algorithm>

namespace mainsvrt {
namespace {

constexpr std::uint32_t timerPeriod = 1000;
constexpr std::uint32_t tickSignBit = std::uint32_t{1} << 31;
constexpr unsigned maximumFailedSpawns = 3;

int PickCoordinate(int minimum, int maximum, const CMonsterGenerator::RandomDraw& draw)
{
    if (minimum >= maximum) return minimum;

    const auto span = static_cast<std::uint32_t>(maximum) - static_cast<std::uint32_t>(minimum) + 1u;
    const auto value = draw();
    // A zero span represents the full signed 32-bit coordinate range.
    const auto offset = span ? value % span : value;
    return static_cast<int>(static_cast<std::int64_t>(minimum) + offset);
}

} // namespace

void CMonsterGenerator::Start(const CMonsterDefinitions& definitions, std::uint32_t tick)
{
    std::vector<AreaState> areas;
    areas.reserve(definitions.Areas().size());
    for (const auto& entry : definitions.Areas()) {
        areas.push_back({entry.second, tick, 0});
    }
    areas_.swap(areas);
}

void CMonsterGenerator::Reset() noexcept
{
    std::vector<AreaState>().swap(areas_);
}

void CMonsterGenerator::Release(int areaId) noexcept
{
    const auto area = std::lower_bound(areas_.begin(), areas_.end(), areaId,
        [](const AreaState& state, int id) { return state.area.id < id; });
    if (area != areas_.end() && area->area.id == areaId && area->live > 0) {
        --area->live;
    }
}

void CMonsterGenerator::Advance(const Tick& tick, const Spawn& spawn, const RandomDraw& draw)
{
    for (auto& state : areas_) {
        const auto now = tick();
        const auto remaining = state.nextTick - now;
        const auto& area = state.area;
        if (area.cycle != timerPeriod && remaining != 0 && remaining < tickSignBit) continue;

        unsigned failures = 0;
        while (state.live < area.maximum && failures < maximumFailedSpawns) {
            const auto x = PickCoordinate(area.left, area.right, draw);
            const auto y = PickCoordinate(area.top, area.bottom, draw);
            if (spawn(area, x, y)) {
                ++state.live;
            } else {
                ++failures;
            }
        }
        if (failures < maximumFailedSpawns) state.nextTick = now + area.cycle;
    }
}

} // namespace mainsvrt
