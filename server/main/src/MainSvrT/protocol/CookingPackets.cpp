#include "mainsvrt/protocol/Cooking.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt { namespace protocol {
CookingDecode DecodeCookingRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    CookingRequest& result)
{
    if (!data || !size) return CookingDecode::Malformed;
    CookingRequest request;
    request.mode=CClientHandshake::DecodeByte(row,data[0]);
    std::size_t columns=0;
    if (request.mode==static_cast<std::uint8_t>(client_to_main::cooking::Mode::SevenColumns)) columns=7;
    else if (request.mode==static_cast<std::uint8_t>(client_to_main::cooking::Mode::ThreeColumns)) columns=3;
    else { result=request;return CookingDecode::InvalidMode; }
    if (size<1+2*columns) return CookingDecode::Malformed;
    for (std::size_t i=0;i<columns;++i) {
        const auto low=CClientHandshake::DecodeByte(row,data[1+2*i]);
        const auto high=CClientHandshake::DecodeByte(row,data[2+2*i]);
        request.amounts[i]=static_cast<std::uint16_t>(low | (std::uint16_t{high}<<8));
    }
    result=request;
    return CookingDecode::Complete;
}

std::array<std::uint8_t,4> EncodeCookingStarted()
{
    return {{4,0,main_to_client::message,main_to_client::cooking::started}};
}

std::array<std::uint8_t,5> EncodeCookingFailure(std::uint8_t mode)
{
    return {{5,0,main_to_client::messageWithValue,main_to_client::cooking::failed,mode}};
}
}} // namespace mainsvrt::protocol
