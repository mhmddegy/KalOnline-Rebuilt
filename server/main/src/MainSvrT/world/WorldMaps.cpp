#include "mainsvrt/world/WorldMaps.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <new>

namespace mainsvrt {
namespace {

constexpr unsigned surfaceMapLimit = 32;
using surface_grid::cellsPerAxis;
using surface_grid::pixelsPerTile;
using surface_grid::tilesPerCell;
constexpr unsigned pixelsPerCell = tilesPerCell * pixelsPerTile;

} // namespace

std::uint16_t PackNormalizedDirection(std::int64_t dx, std::int64_t dy) noexcept
{
    if (dx == 0 && dy == 0) {
        return 1;
    }
    constexpr std::int64_t maxComponent = 127;
    const auto absoluteX = std::abs(dx);
    const auto absoluteY = std::abs(dy);
    if (absoluteX >= absoluteY && absoluteX > maxComponent) {
        dy = maxComponent * dy / absoluteX;
        dx = dx < 0 ? -maxComponent : maxComponent;
    } else if (absoluteY > absoluteX && absoluteY > maxComponent) {
        dx = maxComponent * dx / absoluteY;
        dy = dy < 0 ? -maxComponent : maxComponent;
    }
    return PackDirectionBytes(dx, dy);
}

bool CWorldMaps::LoadTile(const std::string& directory, int index, int /*kind*/, int x, int y)
{
    if (directory.empty() || index < 0 || static_cast<unsigned>(index) >= surfaceMapLimit ||
        x < 0 || static_cast<unsigned>(x) >= cellsPerAxis ||
        y < 0 || static_cast<unsigned>(y) >= cellsPerAxis) {
        return false;
    }

    char name[24] = {};
    std::snprintf(name, sizeof name, "n_%03d_%03d.ksm", x, y);
    const auto separator = directory.back() == '\\' || directory.back() == '/' ? "" : "\\";
    const auto path = directory + separator + name;
    std::FILE* opened = nullptr;
    if (fopen_s(&opened, path.c_str(), "rb") != 0) {
        return false;
    }
    const std::unique_ptr<std::FILE, decltype(&std::fclose)> file(opened, std::fclose);

    std::uint8_t header[4] = {};
    if (std::fread(header, 1, sizeof header, opened) != sizeof header) {
        return false;
    }

    try {
        Cell attributes(tilesPerCell * tilesPerCell);
        // 48FFB0 reads attributes only for header 1; other headers retain
        // the zero-initialized tiles constructed by 4964B0.
        if (protocol::ReadU32(header) != 1) {
            cells_[{x, y}] = std::move(attributes);
            return true;
        }
        std::array<std::uint8_t, tilesPerCell * 4> row = {};
        for (unsigned tileY = 0; tileY < tilesPerCell; ++tileY) {
            if (std::fread(row.data(), 1, row.size(), opened) != row.size()) {
                return false;
            }
            for (unsigned tileX = 0; tileX < tilesPerCell; ++tileX) {
                attributes[tileY * tilesPerCell + tileX] = protocol::ReadU32(row.data() + tileX * 4);
            }
        }
        cells_[{x, y}] = std::move(attributes);
    } catch (const std::bad_alloc&) {
        return false;
    }
    return true;
}

bool CWorldMaps::HasSurface(unsigned map) const noexcept
{
    return map < surfaceMapLimit && !cells_.empty();
}

void CWorldMaps::RegisterDestination(std::string name, const WorldDestination& destination)
{
    destinations_.emplace(std::move(name), destination); // Original map insertion keeps the first key.
}

void CWorldMaps::RegisterPortal(const WorldPortal& portal)
{
    portals_.push_back(portal); // Original list preserves authored order.
}

const WorldDestination* CWorldMaps::FindDestination(const std::string& name) const noexcept
{
    const auto found = destinations_.find(name);
    return found == destinations_.end() ? nullptr : &found->second;
}

const WorldPortal* CWorldMaps::FindPortal(unsigned map, std::uint32_t x, std::uint32_t y) const noexcept
{
    std::uint32_t attributes = 0;
    if (!ReadTileAttributes(map, x, y, attributes) || !(attributes & 0x10000u)) return nullptr;
    const auto tileX = static_cast<std::int32_t>(x / surface_grid::pixelsPerTile);
    const auto tileY = static_cast<std::int32_t>(y / surface_grid::pixelsPerTile);
    for (const auto& portal : portals_) {
        // 40EC70 uses PtInRect and does not inspect sourceMap.
        if (tileX >= portal.left && tileX < portal.right && tileY >= portal.top && tileY < portal.bottom)
            return &portal;
    }
    return nullptr;
}

bool CWorldMaps::ContainsPosition(unsigned map, std::uint32_t x, std::uint32_t y) const noexcept
{
    return FindCell(map, x, y) != nullptr;
}

bool CWorldMaps::ReadTileAttributes(unsigned map, std::uint32_t x, std::uint32_t y,
                                     std::uint32_t& attributes) const noexcept
{
    const auto* cell = FindCell(map, x, y);
    if (!cell) {
        return false;
    }

    const auto tileX = (x / pixelsPerTile) % tilesPerCell;
    const auto tileY = (y / pixelsPerTile) % tilesPerCell;
    attributes = (*cell)[tileY * tilesPerCell + tileX];
    return true;
}

bool CWorldMaps::IsTileAvailable(unsigned map, std::uint32_t x, std::uint32_t y,
                                  std::uint32_t blockedAttributes) const noexcept
{
    std::uint32_t attributes;
    if (!ReadTileAttributes(map, x, y, attributes)) {
        return false;
    }
    const auto mask = blockedAttributes | (std::uint32_t{1} << surface_grid::SubtileIndex(x, y));
    return (attributes & mask) == 0;
}

const CWorldMaps::Cell* CWorldMaps::FindCell(unsigned map, std::uint32_t x, std::uint32_t y) const noexcept
{
    const auto cellX = x / pixelsPerCell;
    const auto cellY = y / pixelsPerCell;
    if (map >= surfaceMapLimit || cellX >= cellsPerAxis || cellY >= cellsPerAxis) {
        return nullptr;
    }
    const auto found = cells_.find({static_cast<int>(cellX), static_cast<int>(cellY)});
    return found == cells_.end() ? nullptr : &found->second;
}

} // namespace mainsvrt
