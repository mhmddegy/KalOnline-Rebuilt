#include "mainsvrt/protocol/NpcInteraction.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {
namespace {
std::uint16_t ReadWord(std::uint8_t row, const std::uint8_t* data)
{
    return static_cast<std::uint16_t>(CClientHandshake::DecodeByte(row, data[0]) |
        (std::uint16_t{CClientHandshake::DecodeByte(row, data[1])} << 8));
}
}

bool DecodeNpcActorRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& actorId)
{
    if (!data || size < 4) {
        return false;
    }
    actorId = CClientHandshake::DecodeDword(row, data);
    return true;
}

bool DecodeNpcActionRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& actorId)
{
    if (!data || size < 6 || CClientHandshake::DecodeByte(row,data[4]) != 0 ||
        CClientHandshake::DecodeByte(row,data[5]) == 0) return false;
    return DecodeNpcActorRequest(row,data,size,actorId);
}

bool DecodeNpcBuy(std::uint8_t row, const std::uint8_t* data, std::size_t size, NpcBuyRequest& request)
{
    if (!DecodeNpcActorRequest(row, data, size, request.actorId) || size < 6) {
        return false;
    }
    request.suppliedRate = CClientHandshake::DecodeByte(row, data[4]);
    request.count = CClientHandshake::DecodeByte(row, data[5]);
    if (size - 6 < std::size_t{request.count} * 4) {
        return false;
    }
    for (unsigned i = 0; i < request.count; ++i) {
        request.items[i] = {ReadWord(row, data + 6 + i * 4), ReadWord(row, data + 8 + i * 4)};
    }
    return true;
}

bool DecodeNpcSale(std::uint8_t row, const std::uint8_t* data, std::size_t size, NpcSaleRequest& request)
{
    if (!DecodeNpcActorRequest(row, data, size, request.actorId) || size < 5) {
        return false;
    }
    request.count = CClientHandshake::DecodeByte(row, data[4]);
    if (size - 5 < std::size_t{request.count} * 6) {
        return false;
    }
    for (unsigned i = 0; i < request.count; ++i) {
        request.items[i] = {CClientHandshake::DecodeDword(row, data + 5 + i * 6), ReadWord(row, data + 9 + i * 6)};
    }
    return true;
}

std::array<std::uint8_t, 7> EncodeNpcPage(std::uint32_t html)
{
    std::array<std::uint8_t, 7> frame{7, 0, main_to_client::npcPage};
    WriteU32(frame.data() + 3, html);
    return frame;
}

std::array<std::uint8_t, 12> EncodeSiegeNpcPage(std::uint32_t state, std::uint32_t html)
{
    std::array<std::uint8_t, 12> frame{12, 0, main_to_client::siegeNpc, main_to_client::npc::siegePageMode};
    WriteU32(frame.data() + 4, state);
    WriteU32(frame.data() + 8, html);
    return frame;
}

std::array<std::uint8_t, 4> EncodeNpcTaxQuote(std::uint8_t rate)
{
    return {4, 0, main_to_client::npcTaxQuote, rate};
}

std::array<std::uint8_t, 5> EncodeNpcRateChanged(std::uint8_t rate)
{
    return {5, 0, main_to_client::messageWithValue, main_to_client::npc::rateChanged, rate};
}

std::array<std::uint8_t, 6> EncodeNpcScenarioNotice(std::uint8_t message, std::uint16_t value)
{
    std::array<std::uint8_t, 6> frame{6, 0, main_to_client::messageWithValue, message};
    WriteU16(frame.data() + 4, value);
    return frame;
}
} // namespace protocol
} // namespace mainsvrt
