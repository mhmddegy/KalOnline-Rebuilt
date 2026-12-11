#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace mainsvrt {
namespace protocol {

struct QuestFlag {
    std::uint16_t questId;
    std::uint8_t flag;
    std::uint8_t cleared;
};

constexpr std::size_t questFlagRowSize = 4;
constexpr std::size_t maxQuestFlags = 255;
constexpr std::size_t questSnapshotHeaderSize = 4;
constexpr std::size_t maxQuestSnapshotSize = questSnapshotHeaderSize + questFlagRowSize * maxQuestFlags;

bool DecodeQuestFlags(const std::uint8_t*& cursor, const std::uint8_t* end, std::vector<QuestFlag>& flags);
std::uint16_t EncodeQuestSnapshot(const std::vector<QuestFlag>& flags, std::uint8_t* packet, std::size_t capacity);

} // namespace protocol
} // namespace mainsvrt
