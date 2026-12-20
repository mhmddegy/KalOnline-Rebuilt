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

bool DecodeShadowFangRequest(std::uint8_t row, const std::uint8_t* bytes, std::size_t size, ShadowFangRequest& request)
{
    if (!bytes || size != 9 || CClientHandshake::DecodeByte(row, bytes[0]) !=
        client_to_main::cocoon_transform::shadowFangSkill) return false;
    request.targetKind = CClientHandshake::DecodeByte(row, bytes[1]);
    request.targetId = 0;
    for (unsigned i = 0; i != 4; ++i)
        request.targetId |= std::uint32_t{CClientHandshake::DecodeByte(row, bytes[2 + i])} << (8u * i);
    return DecodeMovementDelta(row, bytes + 6, 3, request.delta);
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
