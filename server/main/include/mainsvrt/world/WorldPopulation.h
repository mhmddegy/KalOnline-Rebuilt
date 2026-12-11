#pragma once

#include "mainsvrt/world/GroundItem.h"
#include "mainsvrt/world/Monster.h"
#include "mainsvrt/world/WorldMaps.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

namespace mainsvrt {

class CServiceActors;

enum class SceneResidentKind { ServiceActor, Player, Monster, GroundItem };
enum class SceneOrder { TileScan, ReverseTileScan };
enum class SceneChange { Left, Common, Entered };

struct SceneResident {
    std::uint32_t id;
    SceneResidentKind kind;
    std::uint8_t subtile;
};

class CWorldPopulation {
public:
    explicit CWorldPopulation(const CWorldMaps& maps);

    bool LoadServiceActors(const CServiceActors& actors);
    bool Place(std::uint32_t id, unsigned map, std::uint32_t x, std::uint32_t y);
    bool Move(std::uint32_t id, unsigned map, std::uint32_t x, std::uint32_t y);
    bool Remove(std::uint32_t id);
    bool PlaceMonster(const Monster& monster);
    bool MoveMonster(std::uint32_t id, std::uint32_t x, std::uint32_t y);
    bool CanMonsterOccupy(unsigned map, std::uint32_t id, std::uint32_t x, std::uint32_t y,
                          MonsterCollision collision) const noexcept;
    Monster* FindMonster(std::uint32_t id);
    bool RemoveMonster(std::uint32_t id);
    void ClearMonsters();
    bool PlaceGroundItem(const GroundItem& item);
    GroundItem* FindGroundItem(std::uint32_t sceneId);
    bool RemoveGroundItem(std::uint32_t sceneId);
    void ClearGroundItems();
    std::size_t Count() const noexcept;
    bool IsInSight(std::uint32_t observerX, std::uint32_t observerY, std::uint32_t x, std::uint32_t y) const noexcept;

    template<class Predicate>
    std::uint32_t FindPlayerInTileRings(std::uint32_t x, std::uint32_t y, int radiusLimit, Predicate matches) const
    {
        return FindResidentInTileRings(x, y, radiusLimit, SceneResidentKind::Player, matches);
    }

    template<class Predicate>
    std::uint32_t FindMonsterInTileRings(std::uint32_t x, std::uint32_t y, int radiusLimit, Predicate matches) const
    {
        return FindResidentInTileRings(x, y, radiusLimit, SceneResidentKind::Monster, matches);
    }

    template<class Predicate>
    std::uint32_t FindResidentInTileRings(std::uint32_t x, std::uint32_t y, int radiusLimit,
                                          SceneResidentKind kind, Predicate matches) const
    {
        const auto center = PixelTile(x, y);
        if (!IsSurfaceTile(center) || tiles_.empty() || radiusLimit <= 0) {
            return 0;
        }

        constexpr int lastTile = surface_grid::tilesPerAxis - 1;
        const auto firstInRow = [&](int row, int left, int right) -> std::uint32_t {
            if (left > lastTile || right < 0) {
                return 0;
            }
            const auto rowIndex = static_cast<unsigned>(row);
            const auto begin = tiles_.lower_bound({rowIndex, static_cast<unsigned>((std::max)(0, left))});
            const auto end = tiles_.upper_bound({rowIndex, static_cast<unsigned>((std::min)(lastTile, right))});
            for (auto tile = begin; tile != end; ++tile) {
                for (auto resident = tile->second.rbegin(); resident != tile->second.rend(); ++resident) {
                    if (resident->kind == kind && matches(resident->id)) {
                        return resident->id;
                    }
                }
            }
            return 0;
        };
        const auto centerX = static_cast<int>(center.second);
        const auto centerY = static_cast<int>(center.first);
        for (int radius = 1; radius <= (std::min)(radiusLimit, lastTile); ++radius) {
            const int top = centerY - radius;
            const int bottom = centerY + radius;
            const int left = centerX - radius;
            const int right = centerX + radius;
            for (int row = (std::max)(0, top); row <= (std::min)(lastTile, bottom); ++row) {
                if (row == top || row == bottom) {
                    if (const auto id = firstInRow(row, left, right)) {
                        return id;
                    }
                } else {
                    if (const auto id = firstInRow(row, left, left)) {
                        return id;
                    }
                    if (const auto id = firstInRow(row, right, right)) {
                        return id;
                    }
                }
            }
        }
        return 0;
    }

    template<class Visitor>
    void VisitMonsters(Visitor visit)
    {
        // A visitor may erase its current monster, including an expired corpse.
        for (auto current = monsters_.begin(); current != monsters_.end();) {
            visit((current++)->second);
        }
    }

    // Snapshot residents before invoking gameplay effects: an attack may remove a resident.
    // Reverse tile scan corresponds to the original collector's ascending scan and prepend.
    template<class Visitor>
    void VisitCharactersInTileSquare(std::uint32_t x, std::uint32_t y, unsigned radius, Visitor visit) const
    {
        const auto center = PixelTile(x, y);
        if (!IsSurfaceTile(center)) return;
        constexpr unsigned last = surface_grid::tilesPerAxis - 1;
        radius = (std::min)(radius, last);
        const SightRectangle bounds{center.second > radius ? center.second - radius : 0,
            center.first > radius ? center.first - radius : 0, (std::min)(last, center.second + radius),
            (std::min)(last, center.first + radius)};
        std::vector<SceneResident> residents;
        VisitRectangle(bounds, [&](const Tile&, SceneResident resident) {
            if (resident.kind == SceneResidentKind::Player || resident.kind == SceneResidentKind::Monster)
                residents.push_back(resident);
        }, SceneOrder::ReverseTileScan);
        for (const auto resident : residents) visit(resident);
    }

    template<class Visitor>
    void VisitPlayersInTileSquare(std::uint32_t x, std::uint32_t y, unsigned radius, Visitor visit) const
    {
        const auto center = PixelTile(x, y);
        if (!IsSurfaceTile(center)) return;
        constexpr unsigned last = surface_grid::tilesPerAxis - 1;
        radius = (std::min)(radius, last);
        const SightRectangle bounds{center.second > radius ? center.second - radius : 0,
            center.first > radius ? center.first - radius : 0, (std::min)(last, center.second + radius),
            (std::min)(last, center.first + radius)};
        VisitRectangle(bounds, [&](const Tile&, SceneResident resident) {
            if (resident.kind == SceneResidentKind::Player) visit(resident.id);
        }, SceneOrder::ReverseTileScan);
    }

    template<class Visitor>
    void VisitVisible(std::uint32_t x, std::uint32_t y, Visitor visit, SceneOrder order = SceneOrder::TileScan) const
    {
        const auto center = PixelTile(x, y);
        if (IsSurfaceTile(center)) {
            VisitRectangle(SightFrom(center), [&](const Tile&, SceneResident resident) { visit(resident); }, order);
        }
    }

    template<class Visitor>
    void VisitMovement(std::uint32_t oldX, std::uint32_t oldY, std::uint32_t x, std::uint32_t y, Visitor visit) const
    {
        const auto oldCenter = PixelTile(oldX, oldY);
        const auto newCenter = PixelTile(x, y);
        if (!IsSurfaceTile(oldCenter) || !IsSurfaceTile(newCenter)) {
            return;
        }
        const auto previous = SightFrom(oldCenter);
        if (oldCenter == newCenter) {
            VisitRectangle(previous, [&](const Tile&, SceneResident resident) {
                visit(resident, SceneChange::Common);
            }, SceneOrder::TileScan);
            return;
        }
        const auto current = SightFrom(newCenter);
        const SightRectangle bounds{
            (std::min)(previous.left, current.left), (std::min)(previous.bottom, current.bottom),
            (std::max)(previous.right, current.right), (std::max)(previous.top, current.top)
        };
        VisitRectangle(bounds, [&](const Tile& tile, SceneResident resident) {
            const bool wasVisible = previous.Contains(tile);
            const bool isVisible = current.Contains(tile);
            if (wasVisible || isVisible) {
                visit(resident, wasVisible ? (isVisible ? SceneChange::Common : SceneChange::Left)
                                           : SceneChange::Entered);
            }
        }, SceneOrder::TileScan);
    }

private:
    // Tile keys are (Y, X). Each vector retains placement order.
    using Tile = std::pair<unsigned, unsigned>;
    struct SightRectangle {
        unsigned left;
        unsigned bottom;
        unsigned right;
        unsigned top;

        bool Contains(const Tile& tile) const noexcept
        {
            return tile.first >= bottom && tile.first <= top && tile.second >= left && tile.second <= right;
        }
    };

    static Tile PixelTile(std::uint32_t x, std::uint32_t y) noexcept;
    static bool IsSurfaceTile(const Tile& tile) noexcept;
    static SightRectangle SightFrom(const Tile& tile) noexcept;
    bool AppendResident(const Tile& tile, SceneResident resident);
    bool MoveResident(std::uint32_t id, SceneResidentKind kind, const Tile& source,
                      const Tile& target, std::uint8_t subtile);

    template<class Visitor>
    void VisitRectangle(const SightRectangle& bounds, Visitor visit, SceneOrder order) const
    {
        const bool reverse = order == SceneOrder::ReverseTileScan;
        for (unsigned offset = 0; offset <= bounds.top - bounds.bottom; ++offset) {
            const auto row = reverse ? bounds.top - offset : bounds.bottom + offset;
            const auto begin = tiles_.lower_bound({row, bounds.left});
            const auto end = tiles_.upper_bound({row, bounds.right});
            if (reverse) {
                for (auto tile = end; tile != begin;) {
                    --tile;
                    for (const auto& resident : tile->second) {
                        visit(tile->first, resident);
                    }
                }
            } else {
                for (auto tile = begin; tile != end; ++tile) {
                    for (auto resident = tile->second.rbegin(); resident != tile->second.rend(); ++resident) {
                        visit(tile->first, *resident);
                    }
                }
            }
        }
    }

    const CWorldMaps& maps_;
    std::map<Tile, std::vector<SceneResident>> tiles_;
    std::map<std::uint32_t, Tile> characters_;
    std::map<std::uint32_t, Monster> monsters_;
    std::map<std::uint32_t, GroundItem> groundItems_;
};

} // namespace mainsvrt
