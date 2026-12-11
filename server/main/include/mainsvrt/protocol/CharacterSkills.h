#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mainsvrt {
namespace protocol {

struct PersistedSkill {
    std::uint8_t index;
    std::int32_t level; // Live DWORD rank; load zero-extends BYTE and codecs explicitly project BYTE.
};

namespace passive_skill {
constexpr std::uint8_t resting = 11;
constexpr std::uint8_t reinforceVitality = 30;
}

constexpr std::size_t skillSnapshotHeaderSize = 4;
constexpr std::size_t persistedSkillRowSize = 2;
constexpr std::size_t maxPersistedSkills = 255;
constexpr std::size_t maxSkillSnapshotSize = skillSnapshotHeaderSize + maxPersistedSkills * persistedSkillRowSize;

bool DecodePersistedSkills(const std::uint8_t*& cursor, const std::uint8_t* end, std::vector<PersistedSkill>& result);
std::uint16_t EncodeSkillSnapshot(const std::vector<PersistedSkill>& skills, std::uint8_t* packet, std::size_t capacity);
// A later row replaces an earlier registration for the same index.
std::size_t FindPersistedSkillSlot(const std::vector<PersistedSkill>& skills, std::uint8_t index);
std::array<std::uint8_t, 5> EncodeSkillUpdate(std::uint8_t index, std::int32_t rank);
std::array<std::uint8_t, 10> EncodeSkillLearn(std::uint32_t characterId, std::uint8_t index, std::uint16_t points);
std::array<std::uint8_t, 11> EncodeSkillUpgrade(std::uint32_t characterId, std::uint8_t index,
                                               std::int32_t rank, std::uint16_t points);

} // namespace protocol
} // namespace mainsvrt
