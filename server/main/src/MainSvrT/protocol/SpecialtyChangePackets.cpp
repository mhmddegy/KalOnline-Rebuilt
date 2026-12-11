#include "mainsvrt/protocol/SpecialtyChange.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/net/ClientHandshake.h"
namespace mainsvrt { namespace protocol {
bool DecodeSpecialtyChange(std::uint8_t row,const std::uint8_t* data,std::size_t size,std::uint8_t& selector) noexcept
{
    if(!data||!size)return false;
    selector=CClientHandshake::DecodeByte(row,data[0]);return true;
}
std::array<std::uint8_t,5> EncodeSpecialtyChanged(std::uint8_t specialty)
{return {{5,0,main_to_client::messageWithValue,main_to_client::specialty_change::changed,specialty}};}
std::array<std::uint8_t,5> EncodeSpecialtyChangeResult(main_to_client::specialty_change::Result result)
{return {{5,0,main_to_client::messageWithValue,main_to_client::specialty_change::result,static_cast<std::uint8_t>(result)}};}
std::array<std::uint8_t,8> EncodeSpecialtyChangeWrite(std::uint32_t playerId,std::uint8_t branchMask)
{
    std::array<std::uint8_t,8> packet{{8,0,main_to_db::changeSpecialty}};
    WriteU32(packet.data()+3,playerId);packet[7]=branchMask;return packet;
}
std::array<std::uint8_t,8> EncodeSpecialtyChangeAction(std::uint32_t actorId)
{
    std::array<std::uint8_t,8> packet{{8,0,main_to_client::playerAction}};
    WriteU32(packet.data()+3,actorId);packet[7]=main_to_client::specialty_change::completedAction;return packet;
}
}}
