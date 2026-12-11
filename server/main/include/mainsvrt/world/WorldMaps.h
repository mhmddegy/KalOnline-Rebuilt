#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace mainsvrt {

namespace surface_grid {
constexpr unsigned cellsPerAxis = 64;
constexpr unsigned tilesPerCell = 256;
constexpr unsigned pixelsPerTile = 32;
constexpr unsigned tilesPerAxis = cellsPerAxis * tilesPerCell;
constexpr unsigned subtilesPerAxis = 4;
constexpr unsigned pixelsPerSubtile = pixelsPerTile / subtilesPerAxis;

constexpr std::uint8_t SubtileIndex(std::uint32_t x, std::uint32_t y) noexcept
{
    const auto column = (x / pixelsPerSubtile) % subtilesPerAxis;
    const auto row = (y / pixelsPerSubtile) % subtilesPerAxis;
    return static_cast<std::uint8_t>(row * subtilesPerAxis + column);
}
}

constexpr std::uint16_t PackDirectionBytes(std::int64_t x, std::int64_t y) noexcept
{
    return static_cast<std::uint16_t>((static_cast<std::uint8_t>(x) << 8) | static_cast<std::uint8_t>(y));
}

std::uint16_t PackNormalizedDirection(std::int64_t dx, std::int64_t dy) noexcept;

struct WorldDestination {
    std::int32_t map = 0;
    std::int32_t x = 0, y = 0, z = 0;
};
struct WorldPortal {
    std::int32_t sourceMap = 0;
    std::int32_t left = 0, top = 0, right = 0, bottom = 0;
    WorldDestination destination;
};

class CWorldMaps {
public:
    bool LoadTile(const std::string& directory, int index, int kind, int x, int y);
    bool HasSurface(unsigned map) const noexcept;
    bool ContainsPosition(unsigned map, std::uint32_t x, std::uint32_t y) const noexcept;
    bool ReadTileAttributes(unsigned map, std::uint32_t x, std::uint32_t y,
                            std::uint32_t& attributes) const noexcept;
    bool IsTileAvailable(unsigned map, std::uint32_t x, std::uint32_t y,
                         std::uint32_t blockedAttributes) const noexcept;
    void RegisterDestination(std::string name, const WorldDestination& destination);
    void RegisterPortal(const WorldPortal& portal);
    const WorldDestination* FindDestination(const std::string& name) const noexcept;
    const WorldPortal* FindPortal(unsigned map, std::uint32_t x, std::uint32_t y) const noexcept;

private:
    using Cell = std::vector<std::uint32_t>;
    const Cell* FindCell(unsigned map, std::uint32_t x, std::uint32_t y) const noexcept;

    std::map<std::pair<int, int>, Cell> cells_;
    std::map<std::string, WorldDestination> destinations_;
    std::vector<WorldPortal> portals_;
};

} // namespace mainsvrt
