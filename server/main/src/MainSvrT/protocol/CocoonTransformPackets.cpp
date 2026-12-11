#include "mainsvrt/protocol/CocoonTransformPackets.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {

bool DecodeCocoonTransformRequest(std::uint8_t row, const std::uint8_t* bytes, std::size_t size,
                                  CocoonTransformRequest& request)
{
    if (!bytes || size < 2) return false;
    request = {static_cast<client_to_main::cocoon_transform::Mode>(CClientHandshake::DecodeByte(row, bytes[0])),
        CClientHandshake::DecodeByte(row, bytes[1])};
    return true;
}

bool DecodeCocoonSkill(std::uint8_t row, const std::uint8_t* bytes, std::size_t size, std::uint8_t& slot)
{
    if (!bytes || !size) return false;
    slot = CClientHandshake::DecodeByte(row, bytes[0]);
    return true;
}

std::array<std::uint8_t, 9> EncodeCocoonTransformAction(std::uint32_t actor,
    main_to_client::cocoon_transform::Action action, std::uint8_t value)
{
    std::array<std::uint8_t, 9> frame{9, 0, main_to_client::actorAction};
    auto* output = WriteU32(frame.data() + 3, actor);
    *output++ = static_cast<std::uint8_t>(action);
    *output = value;
    return frame;
}

std::array<std::uint8_t, 4> EncodeCocoonTransformRefusal(main_to_client::cocoon_transform::Refusal refusal)
{
    return {4, 0, main_to_client::message, static_cast<std::uint8_t>(refusal)};
}

} // namespace protocol
} // namespace mainsvrt
