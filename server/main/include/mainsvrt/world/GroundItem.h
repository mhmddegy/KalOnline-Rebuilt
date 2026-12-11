#pragma once

#include "mainsvrt/protocol/CharacterInventory.h"

#include <cstdint>

namespace mainsvrt {

struct GroundItemOwner {
    enum class Kind { None, Player, Party };
    Kind kind;
    std::uint64_t id;
    constexpr GroundItemOwner(std::uint32_t player = 0) noexcept
        : kind(player ? Kind::Player : Kind::None), id(player) {}
    constexpr GroundItemOwner(Kind type, std::uint64_t value) noexcept : kind(type), id(value) {}
};

struct GroundItem {
    std::uint32_t sceneId;
    unsigned map;
    std::uint32_t x;
    std::uint32_t y;
    GroundItemOwner owner;
    std::uint32_t expiresAt;
    protocol::InventoryItem item;
    bool generatedMonsterDrop = false;
    // Bookkeeping owner retained by whole ground objects even while the durable row has PID zero.
    std::uint32_t sourcePlayerId = 0;
    std::uint64_t placementSequence = 0;
};

} // namespace mainsvrt
