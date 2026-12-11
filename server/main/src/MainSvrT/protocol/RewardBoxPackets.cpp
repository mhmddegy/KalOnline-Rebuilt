#include "mainsvrt/protocol/RewardBoxes.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/net/ClientHandshake.h"

namespace mainsvrt { namespace protocol {
bool DecodeRewardBoxRequest(std::uint8_t row,const std::uint8_t* data,
    std::size_t size,RewardBoxRequest& request) noexcept
{
    if(!data || !size)return false;
    RewardBoxRequest decoded;
    decoded.selector=CClientHandshake::DecodeByte(row,data[0]);
    decoded.command=decoded.selector==client_to_main::rewardBox::armSelector
        ?RewardBoxCommand::Arm:RewardBoxCommand::Open;
    decoded.variant=decoded.selector?RewardBoxVariant::Alternate:RewardBoxVariant::Regular;
    request=decoded;
    return true;
}
std::array<std::uint8_t,4> EncodeRewardBoxCapacityMessage(
    main_to_client::rewardBox::CapacityMessage message)
{return {{4,0,main_to_client::message,static_cast<std::uint8_t>(message)}};}
}} // namespace mainsvrt::protocol
