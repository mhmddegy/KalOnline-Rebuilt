#include "mainsvrt/protocol/QuestFlags.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {

bool DecodeQuestFlags(const std::uint8_t*& cursor, const std::uint8_t* end, std::vector<QuestFlag>& flags)
{
    if (!cursor || !end || cursor >= end) {
        return false;
    }
    const auto count = *cursor;
    const auto size = 1 + count * questFlagRowSize;
    if (size > static_cast<std::size_t>(end - cursor)) {
        return false;
    }

    std::vector<QuestFlag> decoded;
    decoded.reserve(count);
    const auto* rowsEnd = cursor + size;
    for (auto* row = cursor + 1; row != rowsEnd; row += questFlagRowSize) {
        decoded.push_back({ReadU16(row), row[2], row[3]});
    }
    flags.swap(decoded);
    cursor = rowsEnd;
    return true;
}

std::uint16_t EncodeQuestSnapshot(const std::vector<QuestFlag>& flags, std::uint8_t* packet, std::size_t capacity)
{
    if (flags.empty() || flags.size() > maxQuestFlags) {
        return 0;
    }
    const auto size = questSnapshotHeaderSize + flags.size() * questFlagRowSize;
    if (!packet || size > capacity) {
        return 0;
    }

    auto* output = WriteU16(packet, static_cast<std::uint16_t>(size));
    *output++ = main_to_client::questInfo;
    *output++ = static_cast<std::uint8_t>(flags.size());
    for (const auto& entry : flags) {
        output = WriteU16(output, entry.questId);
        *output++ = entry.flag;
        *output++ = entry.cleared;
    }
    return static_cast<std::uint16_t>(size);
}

} // namespace protocol
} // namespace mainsvrt
