#include "mainsvrt/protocol/SkillReset.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/net/ClientHandshake.h"
namespace mainsvrt {namespace protocol {
bool DecodeIndividualSkillReset(std::uint8_t row,const std::uint8_t* data,std::size_t size,std::uint8_t& index) noexcept
{
    if(!data||!size)return false;
    index=CClientHandshake::DecodeByte(row,data[0]);return true;
}
std::array<std::uint8_t,5> EncodeSkillResetNotice(std::uint8_t index,main_to_client::skill_reset::NoticeMode mode)
{return {{5,0,main_to_client::skillResetNotice,index,static_cast<std::uint8_t>(mode)}};}
std::array<std::uint8_t,11> EncodeSkillResetWrite(std::uint32_t playerId,std::uint8_t index,std::int32_t rank,std::int32_t points)
{
    std::array<std::uint8_t,11> result{{11,0,main_to_db::resetSkill}};
    auto* out=WriteU32(result.data()+3,playerId);*out++=index;*out++=static_cast<std::uint8_t>(rank);
    WriteU16(out,static_cast<std::uint16_t>(points));return result;
}
std::array<std::uint8_t,5> EncodeBulkSkillResetResult(main_to_client::skill_reset::Result result)
{return {{5,0,main_to_client::messageWithValue,main_to_client::skill_reset::result,static_cast<std::uint8_t>(result)}};}
std::array<std::uint8_t,8> EncodeBulkSkillResetAction(std::uint32_t actorId)
{
    std::array<std::uint8_t,8> result{{8,0,main_to_client::playerAction}};
    WriteU32(result.data()+3,actorId);result[7]=main_to_client::skill_reset::completedAction;return result;
}
}}
