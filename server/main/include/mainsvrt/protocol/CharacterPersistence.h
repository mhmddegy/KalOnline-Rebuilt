#pragma once

#include <array>
#include <cstdint>

namespace mainsvrt {

struct CharacterProperties;

namespace protocol {

namespace main_to_db {
enum class CharacterSaveMode : std::uint8_t { Ordinary = 0, LevelChanged = 1 };
}

using CharacterSavePacket = std::array<std::uint8_t, 52>;

CharacterSavePacket EncodeCharacterSave(std::uint32_t characterId, const CharacterProperties& properties,
                                        main_to_db::CharacterSaveMode mode = main_to_db::CharacterSaveMode::Ordinary);

} // namespace protocol
} // namespace mainsvrt
