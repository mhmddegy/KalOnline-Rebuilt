#include "mainsvrt/protocol/PrivateShop.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>

namespace mainsvrt {
namespace protocol {
bool DecodeShopEdit(std::uint8_t row, const std::uint8_t* data, std::size_t size, ShopEditRequest& request)
{
    if (!data || !size) return false;
    request = {};
    request.mode = CClientHandshake::DecodeByte(row, *data);
    ++data; --size;
    if (request.mode == client_to_main::privateShop::edit::add) {
        if (size < 12) return false;
        request.itemId = CClientHandshake::DecodeDword(row, data);
        request.quantity = static_cast<std::int32_t>(CClientHandshake::DecodeDword(row, data + 4));
        request.price = static_cast<std::int32_t>(CClientHandshake::DecodeDword(row, data + 8));
    } else if (request.mode == client_to_main::privateShop::edit::remove) {
        if (size < 4) return false;
        request.itemId = CClientHandshake::DecodeDword(row, data);
    } else if (request.mode == client_to_main::privateShop::edit::title) {
        // Original497250 publishes the global empty string if no NUL occurs within65 bytes.
        const auto end = (std::min)(size, PrivateShop::maximumTitle + 1);
        for (std::size_t i = 0; i < end; ++i) {
            const auto c = CClientHandshake::DecodeByte(row, data[i]);
            if (!c) return true;
            request.title.push_back(static_cast<char>(c));
        }
        request.title.clear();
    }
    return true;
}
bool DecodeShopQuery(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint8_t& mode, std::uint32_t& seller)
{
    if (!data || size < 5) return false;
    mode = CClientHandshake::DecodeByte(row, data[0]);
    seller = CClientHandshake::DecodeDword(row, data + 1);
    return true;
}
bool DecodeShopPurchase(std::uint8_t row, const std::uint8_t* data, std::size_t size, ShopPurchaseRequest& request)
{
    if (!data || size < 9) return false;
    request = {};
    request.sellerId = CClientHandshake::DecodeDword(row, data);
    request.revision = CClientHandshake::DecodeDword(row, data + 4);
    const auto count = CClientHandshake::DecodeByte(row, data[8]);
    if (size - 9 < std::size_t{count} * 8) return false;
    request.rows.reserve(count);
    for (unsigned i = 0; i < count; ++i) {
        const auto entry = data + 9 + i * 8;
        request.rows.push_back({CClientHandshake::DecodeDword(row, entry),
            static_cast<std::int32_t>(CClientHandshake::DecodeDword(row, entry + 4))});
    }
    return true;
}
PrivateShop::Listing MakeShopListing(const InventoryItem& item, std::uint32_t quantity, std::int32_t price)
{
    PrivateShop::Listing row{};
    EncodeClientInventoryRow(item, row.data(), 26, quantity);
    WriteU32(row.data() + 26, static_cast<std::uint32_t>(price));
    return row;
}
std::int32_t ShopListingQuantity(const PrivateShop::Listing& row) noexcept
{
    return ReadU32(row.data() + 7) & 0x20u ? 1 : static_cast<std::int32_t>(ReadU32(row.data() + 11));
}
bool ReduceShopListing(PrivateShop::Listing& row, std::int32_t quantity) noexcept
{
    if (ReadU32(row.data() + 7) & 0x20u) return false;
    const auto remaining = ReadU32(row.data() + 11) - static_cast<std::uint32_t>(quantity);
    WriteU32(row.data() + 11, remaining);
    return remaining != 0;
}
std::vector<std::uint8_t> EncodeShopSnapshot(std::uint32_t seller, const PrivateShop& shop)
{
    std::vector<std::uint8_t> packet(13 + 30 * shop.listings.size());
    WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size())); packet[2] = main_to_client::privateShopSnapshot;
    packet[3] = main_to_client::privateShop::snapshot::listings; WriteU32(packet.data() + 4, seller);
    WriteU32(packet.data() + 8, shop.revision); packet[12] = static_cast<std::uint8_t>(shop.listings.size());
    auto output = packet.begin() + 13;
    for (const auto& listing : shop.listings) output = std::copy(listing.second.begin(), listing.second.end(), output);
    return packet;
}
std::vector<std::uint8_t> EncodeShopTitle(std::uint32_t seller, const std::string& title)
{
    std::vector<std::uint8_t> packet(9 + title.size());
    WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size())); packet[2] = main_to_client::privateShopSnapshot;
    packet[3] = main_to_client::privateShop::snapshot::title; WriteU32(packet.data() + 4, seller);
    std::copy(title.begin(), title.end(), packet.begin() + 8);
    return packet;
}
std::vector<std::uint8_t> EncodeShopAction(std::uint32_t seller, std::uint8_t mode, const std::string& title)
{
    std::vector<std::uint8_t> packet(10 + title.size());
    WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size())); packet[2] = main_to_client::actorAction;
    WriteU32(packet.data() + 3, seller); packet[7] = main_to_client::privateShop::action::shop; packet[8] = mode;
    std::copy(title.begin(), title.end(), packet.begin() + 9);
    return packet;
}
std::array<std::uint8_t, 4> EncodeShopMessage(std::uint8_t code, bool control)
{
    return {{4, 0, control ? main_to_client::questStateControl : main_to_client::message, code}};
}
std::array<std::uint8_t, 8> EncodeShopItemMessage(std::uint8_t code, std::uint32_t item)
{
    std::array<std::uint8_t, 8> packet{{8, 0, main_to_client::messageWithValue, code}};
    WriteU32(packet.data() + 4, item); return packet;
}
std::array<std::uint8_t, 8> EncodeShopItemRemoval(std::uint32_t item)
{
    std::array<std::uint8_t, 8> packet{{8, 0, main_to_client::itemRemoved}};
    WriteU32(packet.data() + 3, item); packet[7] = main_to_client::privateShop::item::reason; return packet;
}
} // namespace protocol
} // namespace mainsvrt
