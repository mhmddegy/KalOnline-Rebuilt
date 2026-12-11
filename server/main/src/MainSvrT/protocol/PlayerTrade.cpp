#include "mainsvrt/protocol/PlayerTrade.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {

bool DecodeTradeTarget(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& target)
{
    if (!data || size < 4) {
        return false;
    }
    target = CClientHandshake::DecodeDword(row, data);
    return true;
}

bool DecodeTradeAnswer(std::uint8_t row, const std::uint8_t* data, std::size_t size, TradeAnswerRequest& result)
{
    if (!data || size < 5) {
        return false;
    }
    result.accepted = CClientHandshake::DecodeByte(row, data[0]);
    result.targetId = CClientHandshake::DecodeDword(row, data + 1);
    return true;
}

bool DecodeTradeOffers(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                       std::vector<PlayerTradeOffer>& offers)
{
    if (!data || !size) {
        return false;
    }
    const auto count = CClientHandshake::DecodeByte(row, data[0]);
    if (size - 1 < std::size_t{count} * 8) {
        return false;
    }
    offers.clear();
    offers.reserve(count);
    for (unsigned i = 0; i < count; ++i) {
        const auto* entry = data + 1 + i * 8;
        offers.push_back({CClientHandshake::DecodeDword(row, entry),
                          static_cast<std::int32_t>(CClientHandshake::DecodeDword(row, entry + 4))});
    }
    return true;
}

std::array<std::uint8_t, 7> EncodeTradeRequest(std::uint32_t requesterId)
{
    std::array<std::uint8_t, 7> packet{{7, 0, main_to_client::tradeRequest}};
    WriteU32(packet.data() + 3, requesterId);
    return packet;
}

std::array<std::uint8_t, 8> EncodeTradeAnswer(std::uint8_t mode, std::uint32_t otherId)
{
    std::array<std::uint8_t, 8> packet{{8, 0, main_to_client::tradeAnswer, mode}};
    WriteU32(packet.data() + 4, otherId);
    return packet;
}

std::array<std::uint8_t, 4> EncodeTradeEnd(std::uint8_t mode)
{
    return {{4, 0, main_to_client::tradeEnd, mode}};
}

std::array<std::uint8_t, 4> EncodeTradeMessage(std::uint8_t code, bool control)
{
    return {{4, 0, control ? main_to_client::questStateControl : main_to_client::message, code}};
}

std::array<std::uint8_t, 8> EncodeTradedItemRemoval(std::uint32_t itemId)
{
    std::array<std::uint8_t, 8> packet{{8, 0, main_to_client::itemRemoved}};
    WriteU32(packet.data() + 3, itemId);
    packet[7] = main_to_client::trade::itemReason;
    return packet;
}

std::vector<std::uint8_t> EncodeTradeOffers(const std::vector<InventoryItem>& items)
{
    std::vector<std::uint8_t> packet(maxInventoryPacketSize);
    const auto length = EncodeCharacterInventory(items, packet.data(), packet.size());
    if (!length) {
        return {};
    }
    packet.resize(length);
    packet[2] = main_to_client::tradeOffers;
    return packet;
}

} // namespace protocol
} // namespace mainsvrt
