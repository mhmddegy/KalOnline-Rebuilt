#include "mainsvrt/world/WorldPopulation.h"
#include "mainsvrt/world/ServiceActors.h"

#include <new>

namespace mainsvrt {
namespace {

auto FindResident(std::vector<SceneResident>& residents, std::uint32_t id, SceneResidentKind kind)
{
    return std::find_if(residents.begin(), residents.end(), [id, kind](SceneResident entry) {
        return entry.id == id && entry.kind == kind;
    });
}

} // namespace

CWorldPopulation::CWorldPopulation(const CWorldMaps& maps) : maps_(maps)
{
}

CWorldPopulation::Tile CWorldPopulation::PixelTile(std::uint32_t x, std::uint32_t y) noexcept
{
    return {y / surface_grid::pixelsPerTile, x / surface_grid::pixelsPerTile};
}

bool CWorldPopulation::IsSurfaceTile(const Tile& tile) noexcept
{
    return tile.first < surface_grid::tilesPerAxis && tile.second < surface_grid::tilesPerAxis;
}

CWorldPopulation::SightRectangle CWorldPopulation::SightFrom(const Tile& tile) noexcept
{
    constexpr unsigned sightRadius = 25;
    constexpr unsigned lastTile = surface_grid::tilesPerAxis - 1;
    return {tile.second > sightRadius ? tile.second - sightRadius : 0,
            tile.first > sightRadius ? tile.first - sightRadius : 0,
            (std::min)(lastTile, tile.second + sightRadius), (std::min)(lastTile, tile.first + sightRadius)};
}

bool CWorldPopulation::LoadServiceActors(const CServiceActors& actors)
{
    if (!characters_.empty() || !monsters_.empty() || !groundItems_.empty()) {
        return false;
    }
    decltype(tiles_) tiles;
    try {
        for (const auto& actor : actors.Actors()) {
            if (actor.placed) {
                tiles[PixelTile(actor.x, actor.y)].push_back(
                    {actor.id, SceneResidentKind::ServiceActor, surface_grid::SubtileIndex(actor.x, actor.y)});
            }
        }
    } catch (const std::bad_alloc&) {
        return false;
    }
    tiles_.swap(tiles);
    return true;
}

bool CWorldPopulation::AppendResident(const Tile& tile, SceneResident resident)
{
    try {
        tiles_[tile].push_back(resident);
    } catch (const std::bad_alloc&) {
        const auto empty = tiles_.find(tile);
        if (empty != tiles_.end() && empty->second.empty()) {
            tiles_.erase(empty);
        }
        return false;
    }
    return true;
}

bool CWorldPopulation::Place(std::uint32_t id, unsigned map, std::uint32_t x, std::uint32_t y)
{
    if (!id || monsters_.count(id) || groundItems_.count(id) || !maps_.ContainsPosition(map, x, y)) {
        return false;
    }
    const auto tile = PixelTile(x, y);
    try {
        if (!characters_.emplace(id, tile).second) {
            return false;
        }
    } catch (const std::bad_alloc&) {
        return false;
    }
    if (!AppendResident(tile, {id, SceneResidentKind::Player, surface_grid::SubtileIndex(x, y)})) {
        characters_.erase(id);
        return false;
    }
    return true;
}

bool CWorldPopulation::Move(std::uint32_t id, unsigned map, std::uint32_t x, std::uint32_t y)
{
    const auto character = characters_.find(id);
    if (character == characters_.end() || !maps_.ContainsPosition(map, x, y)) {
        return false;
    }
    const auto target = PixelTile(x, y);
    if (!MoveResident(id, SceneResidentKind::Player, character->second, target, surface_grid::SubtileIndex(x, y))) {
        return false;
    }
    character->second = target;
    return true;
}

bool CWorldPopulation::MoveResident(std::uint32_t id, SceneResidentKind kind, const Tile& oldTile,
                                    const Tile& target, std::uint8_t subtile)
{
    const auto source = tiles_.find(oldTile);
    if (source == tiles_.end()) {
        return false;
    }
    auto& residents = source->second;
    const auto resident = FindResident(residents, id, kind);
    if (resident == residents.end()) {
        return false;
    }
    if (source->first == target) {
        resident->subtile = subtile;
        std::rotate(resident, resident + 1, residents.end());
        return true;
    }

    if (!AppendResident(target, {id, kind, subtile})) {
        return false;
    }
    residents.erase(resident);
    if (residents.empty()) {
        tiles_.erase(source);
    }
    return true;
}

bool CWorldPopulation::Remove(std::uint32_t id)
{
    const auto character = characters_.find(id);
    if (character == characters_.end()) {
        return false;
    }
    const auto tile = tiles_.find(character->second);
    auto& residents = tile->second;
    residents.erase(FindResident(residents, id, SceneResidentKind::Player));
    if (residents.empty()) {
        tiles_.erase(tile);
    }
    characters_.erase(character);
    return true;
}

bool CWorldPopulation::PlaceMonster(const Monster& monster)
{
    if (!monster.id || characters_.count(monster.id) || groundItems_.count(monster.id) ||
        !maps_.ContainsPosition(monster.map, monster.x, monster.y)) {
        return false;
    }
    try {
        if (!monsters_.emplace(monster.id, monster).second) {
            return false;
        }
    } catch (const std::bad_alloc&) {
        return false;
    }
    if (!AppendResident(PixelTile(monster.x, monster.y),
        {monster.id, SceneResidentKind::Monster, surface_grid::SubtileIndex(monster.x, monster.y)})) {
        monsters_.erase(monster.id);
        return false;
    }
    return true;
}

bool CWorldPopulation::MoveMonster(std::uint32_t id, std::uint32_t x, std::uint32_t y)
{
    auto* monster = FindMonster(id);
    if (!monster || !maps_.ContainsPosition(monster->map, monster->x, monster->y) ||
        !maps_.ContainsPosition(monster->map, x, y) ||
        !MoveResident(id, SceneResidentKind::Monster, PixelTile(monster->x, monster->y),
                      PixelTile(x, y), surface_grid::SubtileIndex(x, y))) {
        return false;
    }
    monster->x = x;
    monster->y = y;
    return true;
}

bool CWorldPopulation::CanMonsterOccupy(unsigned map, std::uint32_t id, std::uint32_t x, std::uint32_t y,
                                        MonsterCollision collision) const noexcept
{
    if (!maps_.IsTileAvailable(map, x, y, monsterMovementBlockedAttribute)) {
        return false;
    }
    if (collision == MonsterCollision::TerrainOnly) {
        return true;
    }

    const auto tile = tiles_.find(PixelTile(x, y));
    const auto subtile = surface_grid::SubtileIndex(x, y);
    return tile == tiles_.end() || std::none_of(tile->second.begin(), tile->second.end(),
        [id, subtile](SceneResident resident) {
            return resident.kind != SceneResidentKind::GroundItem && resident.id != id && resident.subtile == subtile;
        });
}

Monster* CWorldPopulation::FindMonster(std::uint32_t id)
{
    const auto found = monsters_.find(id);
    return found == monsters_.end() ? nullptr : &found->second;
}

bool CWorldPopulation::RemoveMonster(std::uint32_t id)
{
    const auto entry = monsters_.find(id);
    if (entry == monsters_.end()) {
        return false;
    }
    const auto& monster = entry->second;
    const auto tile = tiles_.find(PixelTile(monster.x, monster.y));
    auto& residents = tile->second;
    residents.erase(FindResident(residents, id, SceneResidentKind::Monster));
    if (residents.empty()) {
        tiles_.erase(tile);
    }
    monsters_.erase(entry);
    return true;
}

void CWorldPopulation::ClearMonsters()
{
    while (!monsters_.empty()) {
        RemoveMonster(monsters_.begin()->first);
    }
}

bool CWorldPopulation::PlaceGroundItem(const GroundItem& item)
{
    if (!item.sceneId || characters_.count(item.sceneId) || monsters_.count(item.sceneId) ||
        !maps_.ContainsPosition(item.map, item.x, item.y)) {
        return false;
    }
    try {
        if (!groundItems_.emplace(item.sceneId, item).second) {
            return false;
        }
    } catch (const std::bad_alloc&) {
        return false;
    }
    if (!AppendResident(PixelTile(item.x, item.y),
        {item.sceneId, SceneResidentKind::GroundItem, surface_grid::SubtileIndex(item.x, item.y)})) {
        groundItems_.erase(item.sceneId);
        return false;
    }
    return true;
}

GroundItem* CWorldPopulation::FindGroundItem(std::uint32_t sceneId)
{
    const auto found = groundItems_.find(sceneId);
    return found == groundItems_.end() ? nullptr : &found->second;
}

bool CWorldPopulation::RemoveGroundItem(std::uint32_t sceneId)
{
    const auto entry = groundItems_.find(sceneId);
    if (entry == groundItems_.end()) {
        return false;
    }
    const auto& item = entry->second;
    const auto tile = tiles_.find(PixelTile(item.x, item.y));
    auto& residents = tile->second;
    residents.erase(FindResident(residents, sceneId, SceneResidentKind::GroundItem));
    if (residents.empty()) {
        tiles_.erase(tile);
    }
    groundItems_.erase(entry);
    return true;
}

void CWorldPopulation::ClearGroundItems()
{
    while (!groundItems_.empty()) {
        RemoveGroundItem(groundItems_.begin()->first);
    }
}

bool CWorldPopulation::IsInSight(std::uint32_t observerX, std::uint32_t observerY,
                                 std::uint32_t x, std::uint32_t y) const noexcept
{
    const auto observer = PixelTile(observerX, observerY);
    return IsSurfaceTile(observer) && SightFrom(observer).Contains(PixelTile(x, y));
}

std::size_t CWorldPopulation::Count() const noexcept
{
    return characters_.size();
}

} // namespace mainsvrt
