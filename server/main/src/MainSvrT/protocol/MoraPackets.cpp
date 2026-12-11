#include "mainsvrt/protocol/Mora.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/net/ClientHandshake.h"

namespace mainsvrt { namespace protocol {
bool DecodeMoraRequest(std::uint8_t row,const std::uint8_t* data,std::size_t size,MoraRequest& request) noexcept
{
    if(!data || !size)return false;
    MoraRequest decoded;
    decoded.mode=CClientHandshake::DecodeByte(row,data[0]);
    if(decoded.mode==static_cast<std::uint8_t>(client_to_main::mora::Mode::Play)) {
        if(size<2)return false;
        decoded.hand=CClientHandshake::DecodeByte(row,data[1]);
    }
    request=decoded;
    return true;
}
std::array<std::uint8_t,4> EncodeMoraQuery(main_to_client::mora::QueryResult result)
{return {{4,0,main_to_client::eventResponse,static_cast<std::uint8_t>(result)}};}
std::array<std::uint8_t,7> EncodeMoraRound(const MoraRound& round)
{return {{7,0,main_to_client::eventResponse,main_to_client::mora::round,round.hand,round.drawn,
    static_cast<std::uint8_t>(round.replyStreak)}};}
}} // namespace mainsvrt::protocol
