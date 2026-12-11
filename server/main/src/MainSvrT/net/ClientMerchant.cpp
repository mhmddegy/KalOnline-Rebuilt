#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/NpcInteraction.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/ServiceActors.h"

#include <algorithm>
#include <limits>
#include <new>

namespace mainsvrt {
namespace {
constexpr std::uint16_t moneyIndex = 31;
constexpr std::uint32_t unrestrictedSaleSystemFlag = 2;

// Preserve the x86 multiply's low DWORD before signed division, without C++ signed-overflow UB.
std::int32_t PurchaseCost(std::int32_t buy, std::uint8_t rate, std::uint16_t quantity)
{
    const auto rated = static_cast<std::int32_t>(static_cast<std::uint32_t>(buy) * rate) / 100;
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(rated) * quantity);
}
}

bool CClientListener::HandleNpcBuy(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (client.trade) {
        return true;
    }
    protocol::NpcBuyRequest request{};
    auto& profile = *client.loadedCharacter;
    if (!protocol::DecodeNpcBuy(row, data, size, request) ||
        !serviceActors_.CanReply(request.actorId, profile.properties.x, profile.properties.y)) {
        return true;
    }
    const auto* actor = serviceActors_.Find(request.actorId);
    auto rate = protocol::main_to_client::npc::neutralTaxRate;
    // Only unowned castles currently load; their owner-dependent revenue branch is inactive.
    if (database_.TryGetCastleRate(actor->castleId, rate) && request.suppliedRate != rate) {
        const auto packet = protocol::EncodeNpcRateChanged(rate);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    bool outputReady = true;
    for (unsigned i = 0; i < request.count && profile.currencyItemId; ++i) {
        const auto& requested = request.items[i];
        if (!requested.quantity) {
            continue;
        }
        const auto definition = itemDefinitions_.Find(requested.index, config_.country);
        // The direct constructor below does not implement paid-item versioning.
        if (definition.kind != InventoryItemKind::General || definition.pay) {
            continue;
        }
        const auto cost = PurchaseCost(definition.buy, rate, requested.quantity);
        if (!cost) {
            log_.Add(CLog::Error, "[Kickout] At BuyItemEx() '%s' (PID:%d)", profile.name.c_str(),
                     static_cast<int>(client.characterId));
            return CloseSession(client, CClientHandshake::CloseReason::InvalidMerchantPrice,
                                protocol::logout_reason::connectionClosed);
        }
        if (cost < 0) {
            continue;
        }
        const auto wallet = protocol::FindFundedWallet(profile.inventory, profile.currencyItemId,
                                                       static_cast<std::uint32_t>(cost));
        if (wallet == profile.inventory.end()) {
            break;
        }
        protocol::InventoryItem item{0, requested.index, 0, 0, definition.stackable ? requested.quantity : 1u,
                                      0, definition.stackable};
        const auto inserted = InsertOwnedItem(client, item, protocol::main_to_db::merchant::buyReason, outputReady);
        if (inserted == 1) {
            outputReady = ChangeOwnedItem(client, profile.currencyItemId, -cost,
                                              protocol::main_to_db::merchant::buyReason) && outputReady;
        }
        if (inserted == 2 || !outputReady) {
            break;
        }
    }
    return outputReady;
}

bool CClientListener::HandleNpcSale(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (client.trade) {
        return true;
    }
    protocol::NpcSaleRequest request{};
    auto& profile = *client.loadedCharacter;
    if (!protocol::DecodeNpcSale(row, data, size, request) ||
        !serviceActors_.CanReply(request.actorId, profile.properties.x, profile.properties.y)) {
        return true;
    }
    bool outputReady = true;
    for (unsigned i = 0; i < request.count; ++i) {
        const auto& requested = request.items[i];
        auto& inventory = profile.inventory;
        const auto item = protocol::FindInventoryPosition(inventory, requested.id);
        if (!requested.quantity || item == inventory.end() || item->id != requested.id ||
            item->quantity < requested.quantity) {
            continue;
        }
        const auto definition = itemDefinitions_.Find(item->index, config_.country);
        if (definition.kind != InventoryItemKind::General || definition.sell <= 0 ||
            (!(config_.systemFlags & unrestrictedSaleSystemFlag) && (item->info & protocol::item_info::stackMergeMask))) {
            continue;
        }
        const auto proceeds = static_cast<std::int32_t>(static_cast<std::uint32_t>(definition.sell) * requested.quantity);
        outputReady = ChangeOwnedItem(client, item->id, -static_cast<std::int32_t>(requested.quantity),
                                          protocol::main_to_db::merchant::sellReason) && outputReady;
        const auto money = itemDefinitions_.Find(moneyIndex, config_.country);
        if (proceeds > 0 && money.kind == InventoryItemKind::Currency) {
            const protocol::InventoryItem credit{0, moneyIndex, 0, 0, static_cast<std::uint32_t>(proceeds), 0,
                                                  money.stackable, true};
            if (!InsertOwnedItem(client, credit, protocol::main_to_db::merchant::sellReason, outputReady)) {
                log_.Add(CLog::Error, "CPlayer::SellItem() Fail to insert money(%d).", proceeds);
            }
        }
        if (!outputReady) {
            break;
        }
    }
    return outputReady;
}
} // namespace mainsvrt
