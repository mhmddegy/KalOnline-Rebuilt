#include "mainsvrt/protocol/AuthRewardPackets.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt { namespace protocol {
bool DecodeAuthRewardDelivery(const std::uint8_t* frame, std::size_t size, AuthRewardDelivery& result)
{
    if (!frame || size < 19 || ReadU16(frame) != size || frame[2] != auth_to_main::rewardDelivery) return false;
    result.characterId = ReadU32(frame + 3);
    result.flags = ReadU32(frame + 11);
    result.score = static_cast<std::int32_t>(ReadU32(frame + 15));
    return true;
}

std::array<std::uint8_t, 11> EncodeAuthRewardQuery(std::uint32_t accountId, std::uint32_t characterId)
{
    std::array<std::uint8_t, 11> frame{};
    auto* out = WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    *out++ = main_to_auth::rewardQuery;
    out = WriteU32(out, accountId);
    WriteU32(out, characterId);
    return frame;
}

std::array<std::uint8_t, 19> EncodeAuthRewardAcknowledgement(std::uint32_t accountId, std::uint32_t flags,
                                                             std::int32_t score, std::uint32_t itemIndex)
{
    std::array<std::uint8_t, 19> frame{};
    auto* out = WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    *out++ = main_to_auth::rewardAcknowledgement;
    out = WriteU32(out, accountId);
    out = WriteU32(out, flags);
    out = WriteU32(out, static_cast<std::uint32_t>(score));
    WriteU32(out, itemIndex);
    return frame;
}
} }
