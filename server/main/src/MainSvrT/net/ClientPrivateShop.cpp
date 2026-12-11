#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/PrivateShop.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/world/ItemExchange.h"

namespace mainsvrt {
namespace {
namespace shop_message = protocol::main_to_client::privateShop::message;
namespace shop_control = protocol::main_to_client::privateShop::control;
constexpr std::uint32_t openAllowedState = 0x7ff02000;
constexpr std::uint32_t shopState = character_state::privateShop | character_state::resting;
constexpr std::uint32_t deniedShopTerrain = 0x100000;
constexpr auto itemReason = protocol::main_to_db::privateShop::itemReason;
}

bool CClientListener::QueuePrivateShopMessage(Connection& client, std::uint8_t code, bool control)
{
    const auto packet = protocol::EncodeShopMessage(code, control);
    return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::QueuePrivateShopQuery(Connection& seller, Connection& viewer, std::uint8_t mode)
{
    // Original45F3A0 sends this control to the seller, even for a different viewer.
    if (GeneralState(seller) & character_state::questControl) {
        return QueuePrivateShopMessage(seller, shop_control::unavailable, true);
    }
    std::vector<std::uint8_t> packet;
    if (mode == protocol::client_to_main::privateShop::query::listings) {
        packet = protocol::EncodeShopSnapshot(seller.worldCharacterId, seller.privateShop);
    } else if (mode == protocol::client_to_main::privateShop::query::title) {
        packet = protocol::EncodeShopTitle(seller.worldCharacterId, seller.privateShop.title);
    } else {
        return true;
    }
    return QueueOutput(viewer, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::SetPrivateShopOpen(Connection& client, std::uint8_t mode)
{
    auto& profile = *client.loadedCharacter;
    if (mode) {
        if ((GeneralState(client) & ~openAllowedState) || client.partyId || client.trade || (client.tradeFlags & 7u)) {
            return true;
        }
        profile.generalState |= shopState;
    } else {
        client.privateShop.listings.clear();
        if (!(GeneralState(client) & character_state::privateShop)) return true;
        profile.generalState &= ~shopState;
    }
    const auto packet = protocol::EncodeShopAction(client.worldCharacterId, mode, mode ? client.privateShop.title : std::string{});
    const auto& p = profile.properties;
    return BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), p.x, p.y);
}

bool CClientListener::HandlePrivateShopEdit(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (GeneralState(client) & character_state::questControl) {
        return QueuePrivateShopMessage(client, shop_control::unavailable, true);
    }
    const auto& p = client.loadedCharacter->properties;
    std::uint32_t terrain = 0;
    maps_.ReadTileAttributes(p.map, p.x, p.y, terrain);
    if (terrain & deniedShopTerrain) return QueuePrivateShopMessage(client, shop_message::terrain);
    protocol::ShopEditRequest request;
    if (!protocol::DecodeShopEdit(row, data, size, request)) return true;
    auto& shop = client.privateShop;
    const auto active = (GeneralState(client) & character_state::privateShop) != 0;
    if (request.mode == protocol::client_to_main::privateShop::edit::add) {
        if (request.quantity <= 0 || request.price <= 0) return true;
        if (active) ++shop.revision;
        if (shop.listings.size() >= PrivateShop::maximumListings) return true;
        auto& inventory = client.loadedCharacter->inventory;
        const auto item = protocol::FindInventoryPosition(inventory, request.itemId);
        if (item == inventory.end() || item->id != request.itemId) return true;
        const auto kind = itemDefinitions_.Find(item->index, config_.country).kind;
        if (!SupportsItemExchange(kind)) return true;
        if (!CanOfferItem(*item, kind, request.quantity, config_.systemFlags)) {
            return QueuePrivateShopQuery(client, client, protocol::client_to_main::privateShop::query::listings);
        }
        shop.listings.emplace(request.itemId, protocol::MakeShopListing(*item, static_cast<std::uint32_t>(request.quantity), request.price));
    } else if (request.mode == protocol::client_to_main::privateShop::edit::remove) {
        if (active) ++shop.revision;
        shop.listings.erase(request.itemId);
    } else if (request.mode == protocol::client_to_main::privateShop::edit::title) {
        shop.title = std::move(request.title);
        if (active) {
            const auto packet = protocol::EncodeShopTitle(client.worldCharacterId, shop.title);
            return BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), p.x, p.y);
        }
    }
    return true;
}

bool CClientListener::HandlePrivateShopQuery(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    std::uint8_t mode = 0;
    std::uint32_t sellerId = 0;
    if (!protocol::DecodeShopQuery(row, data, size, mode, sellerId)) return true;
    const auto seller = FindWorldCharacter(sellerId);
    return !seller || QueuePrivateShopQuery(*seller, client, mode);
}

bool CClientListener::TransferPrivateShopItem(Connection& source, Connection& recipient, std::uint32_t itemId,
                                              std::int32_t quantity)
{
    auto& profile = *source.loadedCharacter;
    const auto item = protocol::FindInventoryPosition(profile.inventory, itemId);
    if (item == profile.inventory.end() || item->id != itemId) return true;
    auto incoming = *item;
    bool queued = true;
    if (static_cast<std::int32_t>(item->quantity) <= quantity) {
        incoming.info |= 4u;
        const auto packet = protocol::EncodeShopItemRemoval(itemId);
        queued = QueueOutput(source, packet.data(), static_cast<DWORD>(packet.size()), true);
        database_.TransferGroundItem(source.characterId, 0, *item, itemReason);
        if (profile.currencyItemId == itemId) profile.currencyItemId = 0;
        profile.inventory.erase(item);
    } else {
        queued = ChangeOwnedItem(source, itemId, -quantity, itemReason);
        incoming = {0, incoming.index, 0, 0, incoming.stackable ? static_cast<std::uint32_t>(quantity) : 1u,
                    0, incoming.stackable, incoming.currency};
    }
    // The original releases an unsuccessful incoming object and does not roll back either side.
    InsertOwnedItem(recipient, incoming, itemReason, queued);
    return queued;
}

bool CClientListener::HandlePrivateShopPurchase(Connection& buyer, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    protocol::ShopPurchaseRequest request;
    if (!protocol::DecodeShopPurchase(row, data, size, request) || request.rows.empty()) return true;
    const auto owner = FindWorldCharacter(request.sellerId);
    if (!owner) return true;
    auto& seller = *owner;
    auto& shop = seller.privateShop;
    if (!(GeneralState(seller) & character_state::privateShop)) return QueuePrivateShopMessage(buyer, shop_message::closed);
    if (shop.revision != request.revision) {
        const auto queued = QueuePrivateShopQuery(seller, buyer, protocol::client_to_main::privateShop::query::listings);
        return QueuePrivateShopMessage(buyer, shop_message::revisionChanged) && queued;
    }
    if (static_cast<std::int64_t>(request.rows.size()) + buyer.loadedCharacter->InventorySlotsUsed() >
        static_cast<std::int64_t>(protocol::maxCharacterInventoryItems)) {
        return QueuePrivateShopMessage(buyer, shop_message::capacity);
    }
    bool queued = true;
    for (const auto& requested : request.rows) {
        if (requested.quantity <= 0) continue;
        const auto listing = shop.listings.find(requested.itemId);
        const auto itemNotice = [&](std::uint8_t code) {
            const auto packet = protocol::EncodeShopItemMessage(code, requested.itemId);
            return QueueOutput(buyer, packet.data(), static_cast<DWORD>(packet.size()), true);
        };
        if (listing == shop.listings.end()) {
            queued = itemNotice(protocol::main_to_client::privateShop::itemMessage::missing) && queued;
            continue;
        }
        const auto available = protocol::ShopListingQuantity(listing->second);
        if (requested.quantity > available) {
            queued = itemNotice(protocol::main_to_client::privateShop::itemMessage::quantity) && queued;
            continue;
        }
        auto& inventory = seller.loadedCharacter->inventory;
        const auto item = protocol::FindInventoryPosition(inventory, requested.itemId);
        if (item == inventory.end() || item->id != requested.itemId || available > static_cast<std::int32_t>(item->quantity)) {
            queued = QueuePrivateShopMessage(buyer, shop_message::stockChanged) && queued;
            shop.listings.erase(listing);
            continue;
        }
        const auto cost = static_cast<std::int32_t>(protocol::ReadU32(listing->second.data() + 26) * static_cast<std::uint32_t>(requested.quantity));
        if (cost <= 0) break;
        auto& buyerProfile = *buyer.loadedCharacter;
        const auto walletId = buyerProfile.currencyItemId;
        const auto wallet = protocol::FindInventoryPosition(buyerProfile.inventory, walletId);
        if (!walletId || wallet == buyerProfile.inventory.end() || wallet->id != walletId || static_cast<std::int32_t>(wallet->quantity) < cost) break;
        queued = TransferPrivateShopItem(seller, buyer, requested.itemId, requested.quantity) && queued;
        // Refind the captured wallet object by IID after the first insertion (also supports self/Money purchases).
        queued = TransferPrivateShopItem(buyer, seller, walletId, cost) && queued;
        if (!protocol::ReduceShopListing(listing->second, requested.quantity)) shop.listings.erase(listing);
    }
    queued = QueuePrivateShopQuery(seller, buyer, protocol::client_to_main::privateShop::query::listings) && queued;
    return QueuePrivateShopQuery(seller, seller, protocol::client_to_main::privateShop::query::listings) && queued;
}
} // namespace mainsvrt
