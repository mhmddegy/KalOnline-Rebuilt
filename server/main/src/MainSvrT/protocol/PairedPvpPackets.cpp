#include "mainsvrt/protocol/PairedPvp.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <algorithm>
#include <utility>

namespace mainsvrt { namespace protocol {
namespace {
void Name(PairedPvpPacket& frame, const std::string& name)
{
    frame.insert(frame.end(), name.begin(), name.end());
    frame.push_back(0);
}
PairedPvpPacket Finish(PairedPvpPacket frame)
{
    WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    return frame;
}
}
bool DecodePairedPvpRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& actorId)
{
    if (size < 4) return false;
    actorId = CClientHandshake::DecodeDword(row, data);
    return true;
}
bool DecodePairedPvpAnswer(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    std::uint8_t& answer, std::uint32_t& actorId)
{
    if (size < 5) return false;
    answer = CClientHandshake::DecodeByte(row, data[0]);
    actorId = CClientHandshake::DecodeDword(row, data + 1);
    return true;
}
std::array<std::uint8_t,7> EncodePairedPvpRequest(std::uint32_t actorId)
{
    std::array<std::uint8_t,7> frame{{7,0,main_to_client::pairedPvpRequest}};
    WriteU32(frame.data()+3, actorId);
    return frame;
}
std::array<std::uint8_t,4> EncodePairedPvpTooFar()
{
    return {{4,0,main_to_client::message,main_to_client::paired_pvp::tooFar}};
}
std::array<std::uint8_t,5> EncodePairedPvpUnavailable(main_to_client::paired_pvp::Side side)
{
    return {{5,0,main_to_client::messageWithValue,main_to_client::paired_pvp::unavailable,
        static_cast<std::uint8_t>(side)}};
}
PairedPvpPacket EncodePairedPvpDeclined(const std::string& name)
{
    PairedPvpPacket frame{0,0,main_to_client::messageWithValue,main_to_client::paired_pvp::declined};
    Name(frame,name);return Finish(std::move(frame));
}
PairedPvpPacket EncodePairedPvpCountdown(const std::string& name, std::uint8_t remaining)
{
    PairedPvpPacket frame{0,0,main_to_client::messageWithValue,main_to_client::paired_pvp::control,
        static_cast<std::uint8_t>(main_to_client::paired_pvp::Mode::Countdown)};
    Name(frame,name);frame.push_back(remaining);return Finish(std::move(frame));
}
std::array<std::uint8_t,9> EncodePairedPvpStarted(std::uint32_t actorId)
{
    std::array<std::uint8_t,9> frame{{9,0,main_to_client::messageWithValue,main_to_client::paired_pvp::control,
        static_cast<std::uint8_t>(main_to_client::paired_pvp::Mode::Started)}};
    WriteU32(frame.data()+5,actorId);return frame;
}
PairedPvpPacket EncodePairedPvpResult(main_to_client::paired_pvp::Mode mode, const std::string& name)
{
    PairedPvpPacket frame{0,0,main_to_client::messageWithValue,main_to_client::paired_pvp::control,
        static_cast<std::uint8_t>(mode)};
    Name(frame,name);return Finish(std::move(frame));
}
PairedPvpPacket EncodePairedPvpNearby(main_to_client::paired_pvp::Mode mode,
    const std::string& first, const std::string& second)
{
    PairedPvpPacket frame{0,0,main_to_client::messageWithValue,main_to_client::paired_pvp::control,
        static_cast<std::uint8_t>(mode)};
    Name(frame,first);Name(frame,second);return Finish(std::move(frame));
}
bool IsPairedPvpSurrender(const std::uint8_t* text, std::size_t size, const std::string& configuredCommand)
{
    if (!size || text[0]!='/' || configuredCommand.empty()) return false;
    //460A50 handles these two literal prefixes before the language command table.
    if (size>=3 && (text[1]=='y' || text[1]=='s') && text[2]==' ') return false;
    const auto end=std::find(text,text+size,static_cast<std::uint8_t>(' '));
    return static_cast<std::size_t>(end-text)==configuredCommand.size() &&
        std::equal(text,end,configuredCommand.begin(),
            [](std::uint8_t left,char right) { return left==static_cast<std::uint8_t>(right); });
}
}} // namespace mainsvrt::protocol
