#include "mainsvrt/world/MonsterMovement.h"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace mainsvrt {
namespace {

constexpr int tileStep = 32;
constexpr int sampleStep = 8;
constexpr std::uint32_t edgeCost = 0x10000;
constexpr std::size_t evaluationLimit = 51;
constexpr int minimumCompletionDistanceSquared = 2304;
constexpr MonsterPoint neighborOffsets[] = {
    {32, 0}, {32, 32}, {0, 32}, {-32, 32}, {-32, 0}, {-32, -32}, {0, -32}, {32, -32}
};
constexpr MonsterPoint directionTable[] = {
    {32, 0}, {31, 1}, {31, 1}, {31, 2}, {31, 3}, {31, 4}, {31, 5}, {31, 6}, {31, 7},
    {30, 8}, {30, 9}, {30, 10}, {29, 11}, {29, 12}, {29, 12}, {28, 13}, {28, 14}, {28, 15},
    {27, 15}, {27, 16}, {27, 16}, {26, 17}, {26, 18}, {25, 18}, {25, 19}, {25, 19},
    {24, 20}, {24, 20}, {24, 21}, {23, 21}, {23, 21}, {22, 22}, {22, 22}
};
constexpr std::size_t neighborCount = sizeof neighborOffsets / sizeof neighborOffsets[0];
constexpr std::size_t searchCapacity = 1 + (evaluationLimit - 1) * neighborCount;

bool SamePoint(MonsterPoint first, MonsterPoint second)
{
    return first.x == second.x && first.y == second.y;
}

std::uint32_t EstimatePathCost(MonsterPoint point, MonsterPoint target)
{
    const auto dx = static_cast<std::uint32_t>(std::abs(target.x - point.x));
    const auto dy = static_cast<std::uint32_t>(std::abs(target.y - point.y));
    return ((std::max)(dx, dy) << 16) + dx * dx + dy * dy;
}

using NodeIndex = std::uint16_t;

struct SearchNode {
    MonsterPoint position;
    std::uint32_t distance;
    std::uint32_t estimate;
    std::uint32_t cost;
    NodeIndex parent;
    NodeIndex nextKnown;
    NodeIndex nextOpen;
    std::array<NodeIndex, neighborCount> children;
    std::size_t childCount;
    bool open;
    bool propagating;
};

class MonsterPathSearch {
public:
    MonsterPathSearch(MonsterPoint target, const MonsterPositionCheck& check)
        : target_(target), check_(check) {}

    bool Search(MonsterPoint start, int range, std::vector<MonsterPoint>& path)
    {
        const auto root = AddNode(start, 0, EstimatePathCost(start, target_), 0);
        auto current = PopOpen();
        auto best = root;
        const auto radius = std::int64_t{range};
        const auto completionDistance = (std::max)(radius * radius, std::int64_t{minimumCompletionDistanceSquared});
        for (std::size_t visited = 1; current; ++visited) {
            const auto& node = nodes_[current];
            const MonsterPoint delta{target_.x - node.position.x, target_.y - node.position.y};
            if (std::int64_t{delta.x} * delta.x + std::int64_t{delta.y} * delta.y <= completionDistance &&
                IsMonsterSegmentClear(node.position, delta, check_)) {
                return MakePath(current, path);
            }
            if (node.estimate <= nodes_[best].estimate) {
                best = current;
            }
            if (visited == evaluationLimit) {
                return MakePath(best, path);
            }

            for (const auto offset : neighborOffsets) {
                VisitNeighbor(current, offset);
            }
            current = PopOpen();
        }
        return false;
    }

private:
    NodeIndex AddNode(MonsterPoint point, std::uint32_t distance, std::uint32_t estimate, NodeIndex parent)
    {
        const auto index = ++count_;
        auto& node = nodes_[index];
        node.position = point;
        node.distance = distance;
        node.estimate = estimate;
        node.cost = distance + estimate;
        node.parent = parent;
        node.open = true;

        auto* known = &known_;
        while (*known && nodes_[*known].estimate < node.estimate) {
            known = &nodes_[*known].nextKnown;
        }
        node.nextKnown = *known;
        *known = index;

        auto* open = &open_;
        while (*open && nodes_[*open].cost < node.cost) {
            open = &nodes_[*open].nextOpen;
        }
        node.nextOpen = *open;
        *open = index;
        return index;
    }

    NodeIndex FindKnown(MonsterPoint point, std::uint32_t estimate) const
    {
        for (auto index = known_; index && nodes_[index].estimate <= estimate; index = nodes_[index].nextKnown) {
            if (SamePoint(nodes_[index].position, point)) {
                return index;
            }
        }
        return 0;
    }

    NodeIndex PopOpen()
    {
        const auto index = open_;
        if (index) {
            open_ = nodes_[index].nextOpen;
            nodes_[index].open = false;
        }
        return index;
    }

    static void SetShorterPath(SearchNode& node, std::uint32_t distance, NodeIndex parent)
    {
        node.distance = distance;
        node.cost = distance + node.estimate;
        node.parent = parent;
    }

    void PropagateShorterPath(NodeIndex parent)
    {
        std::array<NodeIndex, searchCapacity> pending;
        std::size_t count = 0;
        do {
            const auto& node = nodes_[parent];
            const auto distance = node.distance + edgeCost;
            for (std::size_t i = 0; i < node.childCount; ++i) {
                const auto index = node.children[i];
                auto& child = nodes_[index];
                if (distance < child.distance) {
                    SetShorterPath(child, distance, parent);
                    if (!child.open && !child.propagating) {
                        child.propagating = true;
                        pending[count++] = index;
                    }
                }
            }
            if (!count) {
                return;
            }
            parent = pending[--count];
            nodes_[parent].propagating = false;
        } while (parent);
    }

    void VisitNeighbor(NodeIndex parent, MonsterPoint offset)
    {
        auto& node = nodes_[parent];
        const MonsterPoint position{node.position.x + offset.x, node.position.y + offset.y};
        const auto estimate = EstimatePathCost(position, target_);
        if (estimate && !IsMonsterSegmentClear(node.position, offset, check_)) {
            return;
        }

        const auto distance = node.distance + edgeCost;
        auto index = FindKnown(position, estimate);
        if (!index) {
            index = AddNode(position, distance, estimate, parent);
        }
        node.children[node.childCount++] = index;
        if (distance < nodes_[index].distance) {
            auto& child = nodes_[index];
            SetShorterPath(child, distance, parent);
            // Lowering an open node's cost leaves it where it was inserted.
            if (!child.open) {
                PropagateShorterPath(index);
            }
        }
    }

    bool MakePath(NodeIndex final, std::vector<MonsterPoint>& path) const
    {
        for (auto index = final; nodes_[index].parent; index = nodes_[index].parent) {
            path.push_back(nodes_[index].position);
        }
        std::reverse(path.begin(), path.end());
        return !path.empty();
    }

    MonsterPoint target_;
    const MonsterPositionCheck& check_;
    std::array<SearchNode, searchCapacity + 1> nodes_{};
    NodeIndex count_ = 0;
    NodeIndex known_ = 0;
    NodeIndex open_ = 0;
};

} // namespace

bool WithinMonsterRadius(std::int64_t dx, std::int64_t dy, std::int64_t radius)
{
    return dx >= -radius && dx <= radius && dy >= -radius && dy <= radius &&
        dx * dx + dy * dy <= radius * radius;
}

MonsterPoint NormalizeMonsterStep(MonsterPoint delta)
{
    const auto x = std::abs(delta.x);
    const auto y = std::abs(delta.y);
    const bool horizontal = x >= y;
    const auto major = horizontal ? x : y;
    const auto minor = horizontal ? y : x;
    if (!major) {
        return {};
    }
    const auto& direction = directionTable[tileStep * minor / major];
    const auto stepX = horizontal ? direction.x : direction.y;
    const auto stepY = horizontal ? direction.y : direction.x;
    return {delta.x < 0 ? -stepX : stepX, delta.y < 0 ? -stepY : stepY};
}

MonsterStep ComputeMonsterDirectStep(MonsterPoint source, MonsterPoint target, int range, std::uint32_t baseInterval)
{
    const MonsterPoint delta{target.x - source.x, target.y - source.y};
    const auto step = NormalizeMonsterStep(delta);
    if ((!step.x && !step.y) || !WithinMonsterRadius(delta.x, delta.y, std::int64_t{range} + tileStep)) {
        return {step, baseInterval};
    }

    const auto normalizeAxis = [range](int distance, int direction) {
        return distance - static_cast<int>(std::int64_t{range} * direction / tileStep);
    };
    const MonsterPoint shortened{normalizeAxis(delta.x, step.x), normalizeAxis(delta.y, step.y)};
    const bool horizontal = std::abs(delta.x) >= std::abs(delta.y);
    const auto major = horizontal ? delta.x : delta.y;
    const auto advance = horizontal ? shortened.x : shortened.y;
    const auto magnitude = major < 0 ? -advance : advance;
    const auto fullStep = std::abs(horizontal ? step.x : step.y);
    return {shortened, static_cast<std::uint32_t>(magnitude) * baseInterval / fullStep};
}

bool IsMonsterSegmentClear(MonsterPoint start, MonsterPoint delta, const MonsterPositionCheck& check)
{
    const auto major = (std::max)(std::abs(delta.x), std::abs(delta.y));
    for (int distance = sampleStep; distance <= tileStep; distance += sampleStep) {
        const bool endpoint = distance >= major;
        const MonsterPoint sample{
            start.x + (endpoint ? delta.x : delta.x * distance / major),
            start.y + (endpoint ? delta.y : delta.y * distance / major)
        };
        if (!check(sample, MonsterCollision::IncludeResidents)) {
            return false;
        }
        if (endpoint) {
            return true;
        }
    }
    return true;
}

bool FindMonsterPath(MonsterPoint start, MonsterPoint target, int range, const MonsterPositionCheck& check,
                     std::vector<MonsterPoint>& path)
{
    path.clear();
    if (SamePoint(start, target) || !check(target, MonsterCollision::TerrainOnly)) {
        return false;
    }
    return MonsterPathSearch(target, check).Search(start, range, path);
}

} // namespace mainsvrt
