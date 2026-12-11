#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {

bool DecodePersistedSkills(const std::uint8_t*& cursor, const std::uint8_t* end, std::vector<PersistedSkill>& result)
{
    if (cursor == end) {
        return false;
    }
    const auto count = *cursor;
    const auto rowsSize = count * persistedSkillRowSize;
    if (static_cast<std::size_t>(end - cursor) < 1 + rowsSize) {
        return false;
    }

    std::vector<PersistedSkill> decoded;
    decoded.reserve(count);
    const auto* row = cursor + 1;
    const auto* rowsEnd = row + rowsSize;
    for (; row != rowsEnd; row += persistedSkillRowSize) {
        decoded.push_back({row[0], row[1]});
    }
    cursor = rowsEnd;
    result.swap(decoded);
    return true;
}

std::uint16_t EncodeSkillSnapshot(const std::vector<PersistedSkill>& skills, std::uint8_t* packet, std::size_t capacity)
{
    if (skills.empty() || skills.size() > maxPersistedSkills) {
        return 0;
    }
    const auto size = skillSnapshotHeaderSize + skills.size() * persistedSkillRowSize;
    if (!packet || size > capacity) {
        return 0;
    }

    WriteU16(packet, static_cast<std::uint16_t>(size));
    packet[2] = main_to_client::skills;
    packet[3] = static_cast<std::uint8_t>(skills.size());
    auto* row = packet + skillSnapshotHeaderSize;
    for (const auto& skill : skills) {
        row[0] = skill.index;
        row[1] = static_cast<std::uint8_t>(skill.level);
        row += persistedSkillRowSize;
    }
    return static_cast<std::uint16_t>(size);
}

std::size_t FindPersistedSkillSlot(const std::vector<PersistedSkill>& skills, std::uint8_t index)
{
    for (auto count = skills.size(); count != 0; --count) {
        if (skills[count - 1].index == index) {
            return count - 1;
        }
    }
    return skills.size();
}

std::array<std::uint8_t, 5> EncodeSkillUpdate(std::uint8_t index, std::int32_t rank)
{
    return {5, 0, main_to_client::updateSkill, index, static_cast<std::uint8_t>(rank)};
}

std::array<std::uint8_t, 10> EncodeSkillLearn(std::uint32_t characterId, std::uint8_t index, std::uint16_t points)
{
    std::array<std::uint8_t, 10> packet{10, 0, main_to_db::learnSkill};
    auto* output = WriteU32(packet.data() + 3, characterId);
    *output++ = index;
    WriteU16(output, points);
    return packet;
}

std::array<std::uint8_t, 11> EncodeSkillUpgrade(std::uint32_t characterId, std::uint8_t index,
                                               std::int32_t rank, std::uint16_t points)
{
    std::array<std::uint8_t, 11> packet{11, 0, main_to_db::upgradeSkill};
    auto* output = WriteU32(packet.data() + 3, characterId);
    *output++ = index;
    *output++ = static_cast<std::uint8_t>(rank);
    WriteU16(output, points);
    return packet;
}

} // namespace protocol
} // namespace mainsvrt
