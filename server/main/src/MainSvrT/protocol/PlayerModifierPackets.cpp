#include "mainsvrt/protocol/PlayerModifierPackets.h"

#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/PlayerModifiers.h"

namespace mainsvrt { namespace protocol {

std::vector<std::uint8_t> EncodePlayerModifierNotice(const PlayerModifierNotice& notice,
    std::uint32_t actorWorldId)
{
    if (!notice.count || notice.count > notice.values.size()) return {};
    const bool movement = notice.shape == PlayerModifierNoticeShape::Movement;
    const bool attribute = notice.shape == PlayerModifierNoticeShape::AttributeAndWords;
    if (movement && notice.count != 1) return {};
    const auto size = movement ? std::size_t{10} : 4 + notice.count * 2 - (attribute ? 1 : 0);
    std::vector<std::uint8_t> frame(size);
    WriteU16(frame.data(), static_cast<std::uint16_t>(size));
    frame[2] = movement ? main_to_client::updateObjectProperty : main_to_client::updateProperty;
    auto* output = frame.data() + 3;
    if (movement) output = WriteU32(output, actorWorldId);
    *output++ = static_cast<std::uint8_t>(notice.property);
    for (std::size_t index = 0; index < notice.count; ++index) {
        if (attribute && !index) *output++ = static_cast<std::uint8_t>(notice.values[index]);
        else output = WriteU16(output, static_cast<std::uint16_t>(notice.values[index]));
    }
    return frame;
}

} } // namespace mainsvrt::protocol
