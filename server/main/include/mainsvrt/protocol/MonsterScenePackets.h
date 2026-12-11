#pragma once

#include <array>
#include <cstdint>

namespace mainsvrt {

struct Monster;

namespace protocol {

namespace main_to_client {
namespace monster_movement {
enum class Mode : std::uint8_t { Walk = 0, Run = 1 };
}
namespace monster_property {
constexpr std::uint8_t currentHp = 7;
constexpr std::uint8_t movementModifier = 32;
}
}

std::array<std::uint8_t, 46> EncodeMonsterCreated(const Monster& monster);
std::array<std::uint8_t, 7> EncodeMonsterRemoved(std::uint32_t worldId);
std::array<std::uint8_t, 12> EncodeMonsterHealth(std::uint32_t worldId, std::uint32_t hp);
std::array<std::uint8_t, 15> EncodeMonsterMagicState(std::uint32_t worldId, std::uint64_t state);
std::array<std::uint8_t, 10> EncodeMonsterMovementModifier(std::uint32_t worldId, std::int32_t modifier);
std::array<std::uint8_t, 10> EncodeMonsterMovement(std::uint32_t worldId, std::int8_t dx, std::int8_t dy,
                                                  main_to_client::monster_movement::Mode mode, bool stopped);

} // namespace protocol
} // namespace mainsvrt
