#include "mainsvrt/protocol/PlayerEvents.h"
#include "mainsvrt/protocol/CharacterNames.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <stdexcept>
#include <algorithm>
#include <utility>

namespace mainsvrt { namespace protocol {
namespace {
constexpr std::uint8_t diceCategory = 43;
constexpr std::uint8_t sponsorEventCode = 3;

std::array<std::uint8_t,9> EncodeAppearance(std::uint8_t opcode, std::uint32_t id, PlayerAppearance appearance)
{
    std::array<std::uint8_t,9> frame{{9,0,opcode,0,0,0,0,appearance.face,appearance.hair}};
    WriteU32(frame.data()+3,id);
    return frame;
}
}

client_to_main::player_events::Mode DecodeClientEventMode(std::uint8_t row, const std::uint8_t* data,
    std::size_t size) noexcept
{
    using Mode = client_to_main::player_events::Mode;
    return data && size ? static_cast<Mode>(CClientHandshake::DecodeByte(row,*data)) : Mode::None;
}

bool DecodeDiceEventRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    DiceEventRequest& request) noexcept
{
    if (!data || size < 2) return false;
    const DiceEventRequest parsed{CClientHandshake::DecodeByte(row,data[0]),CClientHandshake::DecodeByte(row,data[1])};
    if (parsed.choice > dice_event::maximumChoice || !parsed.stake || parsed.stake > dice_event::maximumStake) return false;
    request = parsed;
    return true;
}

std::array<std::uint8_t,5> EncodeDiceEventRefusal(main_to_client::dice_event::Result result)
{
    return {{5,0,main_to_client::messageWithValue,diceCategory,static_cast<std::uint8_t>(result)}};
}

std::array<std::uint8_t,8> EncodeDiceEventRound(const DiceEventRound& round)
{
    return {{8,0,main_to_client::messageWithValue,diceCategory,
        static_cast<std::uint8_t>(main_to_client::dice_event::Result::Rolled),
        static_cast<std::uint8_t>(round.payout != 0),round.first,round.second}};
}

std::array<std::uint8_t,10> EncodeEventExchangeMissingToken()
{
    constexpr std::uint8_t requiredItemMessage = 104;
    std::array<std::uint8_t,10> frame{{10,0,main_to_client::messageWithValue,requiredItemMessage}};
    WriteU32(WriteU16(frame.data()+4,mainsvrt::event_exchange::token),1);
    return frame;
}

std::array<std::uint8_t,4> EncodeEventExchangeInventoryFull()
{
    constexpr std::uint8_t fullInventoryMessage = 17;
    return {{4,0,main_to_client::message,fullInventoryMessage}};
}

bool DecodeAppearanceEvent(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    PlayerAppearance& appearance) noexcept
{
    if (!data || size < 2) return false;
    appearance = {CClientHandshake::DecodeByte(row,data[0]),CClientHandshake::DecodeByte(row,data[1])};
    return true;
}

std::array<std::uint8_t,4> EncodeAppearanceCooldownNotice()
{
    constexpr std::uint8_t appearanceOnCooldown = 102;
    return {{4,0,main_to_client::message,appearanceOnCooldown}};
}

std::array<std::uint8_t,9> EncodeAppearanceNotice(std::uint32_t actorId, PlayerAppearance appearance)
{
    return EncodeAppearance(main_to_client::playerAppearance,actorId,appearance);
}

std::array<std::uint8_t,9> EncodeAppearanceSave(std::uint32_t characterId, PlayerAppearance appearance)
{
    return EncodeAppearance(main_to_db::saveAppearance,characterId,appearance);
}

bool DecodeSponsorEventReply(const std::uint8_t* frame, std::size_t size, SponsorReplySource source,
    SponsorEventReply& reply) noexcept
{
    const bool auth = source == SponsorReplySource::Auth;
    const std::size_t length = auth ? 10u : 14u;
    const auto opcode = auth ? auth_to_main::event : db_to_main::event;
    if (!frame || size != length || static_cast<std::size_t>(ReadU16(frame)) != length || frame[2] != opcode ||
        frame[7] != sponsorEventCode || (frame[8] != 0) != auth) return false;
    reply = {ReadU32(frame+3), auth ? 0u : ReadU32(frame+10), frame[9], source};
    return true;
}

std::vector<std::uint8_t> EncodeSponsorLookup(std::uint32_t actorId, const std::string& name)
{
    if (!IsValidCharacterLookupName(name.data(),name.size())) return {};
    const auto length = static_cast<std::uint16_t>(9 + name.size());
    std::vector<std::uint8_t> frame(length);
    auto* out = WriteU16(frame.data(),length);
    *out++ = main_to_db::lookupEventSponsor;
    out = WriteU32(out,actorId);
    *out++ = sponsorEventCode;
    std::copy(name.begin(),name.end(),out);
    return frame;
}

std::array<std::uint8_t,16> EncodeSponsorRegistration(std::uint32_t actorId, std::uint32_t requesterAccountId,
    std::uint32_t sponsorAccountId)
{
    std::array<std::uint8_t,16> frame{{16,0,main_to_auth::event,sponsorEventCode}};
    auto* out = WriteU32(frame.data()+4,actorId);
    out = WriteU32(out,requesterAccountId);
    WriteU32(out,sponsorAccountId);
    return frame;
}

std::array<std::uint8_t,6> EncodeSponsorEventNotice(std::uint8_t result)
{
    constexpr std::uint8_t eventCategory = 43;
    return {{6,0,main_to_client::messageWithValue,eventCategory,result,0}};
}

bool DecodePlayerEvents(const std::uint8_t*& cursor,const std::uint8_t* end,PlayerEventList& events)
{
    if(!cursor || !end || cursor>=end)return false;
    const auto count=*cursor;
    const std::size_t bytes=1+static_cast<std::size_t>(count)*5;
    if(static_cast<std::size_t>(end-cursor)<bytes)return false;
    PlayerEventList decoded;
    const auto* row=cursor+1;
    for(unsigned i=0;i<count;++i,row+=5)
        decoded.Prepend(PlayerEvent{0,row[0],ReadU32(row+1)});
    events=std::move(decoded);
    cursor+=bytes;
    return true;
}
std::vector<std::uint8_t> EncodePlayerEventSave(std::uint32_t characterId,const PlayerEventList& events)
{
    if(events.Empty())return {};
    if(events.Size()>(0xffffu-8)/5)throw std::length_error("Player event frame exceeds WORD size");
    std::vector<std::uint8_t> packet(8+events.Size()*5);
    auto* out=WriteU16(packet.data(),static_cast<std::uint16_t>(packet.size()));
    *out++=main_to_db::savePlayerEvents;
    out=WriteU32(out,characterId);
    *out++=static_cast<std::uint8_t>(events.Size());
    for(const auto& event:events) {
        *out++=static_cast<std::uint8_t>(event.type);
        out=WriteU32(out,event.tick);
    }
    return packet;
}
}} // namespace mainsvrt::protocol
