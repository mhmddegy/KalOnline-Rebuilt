#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/PlayerTrade.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/ItemExchange.h"

#include <algorithm>
#include <new>

namespace mainsvrt {
namespace {
namespace trade_message = protocol::main_to_client::trade::message;
namespace trade_answer = protocol::main_to_client::trade::answer;
namespace trade_end = protocol::main_to_client::trade::end;
namespace trade_control = protocol::main_to_client::trade::control;
constexpr std::uint32_t pendingRequest = 1;
constexpr std::uint32_t confirmed = 4;
constexpr std::uint32_t stagingBlocked = 6;
constexpr std::uint32_t unavailableState = 0xb0;

bool InTradeRange(const CharacterProperties& a, const CharacterProperties& b)
{
    // Original448870 subtracts and abs() on signed x86 DWORDs, including INT_MIN.
    const auto distance = [](std::uint32_t left, std::uint32_t right) {
        const auto bits = left - right;
        return static_cast<std::int32_t>(static_cast<std::int32_t>(bits) < 0 ? 0u - bits : bits);
    };
    return (std::max)(distance(a.x, b.x), distance(a.y, b.y)) <= 64;
}
}

bool CClientListener::QueueTradeMessage(Connection& client, std::uint8_t code, bool control)
{
    const auto packet = protocol::EncodeTradeMessage(code, control);
    return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::HandleTradeRequest(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                         std::size_t size)
{
    std::uint32_t id = 0;
    if (!protocol::DecodeTradeTarget(row, data, size, id) || id == client.worldCharacterId) {
        return true;
    }
    if (GeneralState(client) & character_state::questControl) {
        return QueueTradeMessage(client, trade_control::ownerControl, true);
    }
    const auto target = FindWorldCharacter(id);
    if (!target) {
        return true;
    }
    if (GeneralState(*target) & character_state::questControl) {
        return QueueTradeMessage(client, trade_control::targetControl, true);
    }
    if (client.loadedCharacter->deleting || target->loadedCharacter->deleting ||
        (GeneralState(client) & unavailableState) || (GeneralState(*target) & unavailableState) ||
        !InTradeRange(client.loadedCharacter->properties, target->loadedCharacter->properties)) {
        return true;
    }
    if (target->trade || (target->tradeFlags & pendingRequest)) {
        return QueueTradeMessage(client, trade_message::busy);
    }
    target->tradeFlags |= pendingRequest;
    const auto packet = protocol::EncodeTradeRequest(client.worldCharacterId);
    return QueueOutput(*target, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::HandleTradeAnswer(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                        std::size_t size)
{
    protocol::TradeAnswerRequest answer{};
    if (!protocol::DecodeTradeAnswer(row, data, size, answer) || answer.targetId == client.worldCharacterId) {
        return true;
    }
    bool queued = true;
    if (!(GeneralState(client) & unavailableState)) {
        const auto target = FindWorldCharacter(answer.targetId);
        if (target) {
            if (GeneralState(*target) & unavailableState) {
                queued = QueueTradeMessage(client, trade_message::answerTargetState);
            } else if (!answer.accepted) {
                const auto packet = protocol::EncodeTradeAnswer(trade_answer::refused, client.worldCharacterId);
                queued = QueueOutput(*target, packet.data(), static_cast<DWORD>(packet.size()), true);
            } else if (!target->loadedCharacter->deleting && !client.loadedCharacter->deleting) {
                if (!InTradeRange(target->loadedCharacter->properties, client.loadedCharacter->properties)) {
                    queued = QueueTradeMessage(*target, trade_message::tooFar) && queued;
                    queued = QueueTradeMessage(client, trade_message::tooFar) && queued;
                } else if (target->trade) {
                    queued = QueueTradeMessage(client, trade_message::busy);
                } else if (client.trade) {
                    queued = QueueTradeMessage(*target, trade_message::busy);
                } else {
                    const auto trade = std::make_shared<PlayerTrade>();
                    trade->participants = {{{target->sessionId, target->loadedCharacter},
                                             {client.sessionId, client.loadedCharacter}}};
                    target->trade = client.trade = trade;
                    const auto first = protocol::EncodeTradeAnswer(trade_answer::accepted, client.worldCharacterId);
                    const auto second = protocol::EncodeTradeAnswer(trade_answer::accepted, target->worldCharacterId);
                    queued = QueueOutput(*target, first.data(), static_cast<DWORD>(first.size()), true) && queued;
                    queued = QueueOutput(client, second.data(), static_cast<DWORD>(second.size()), true) && queued;
                }
            }
        }
    }
    client.tradeFlags &= ~pendingRequest;
    return queued;
}

bool CClientListener::HandleTradeOffers(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                        std::size_t size)
{
    std::vector<PlayerTradeOffer> offers;
    if (!protocol::DecodeTradeOffers(row, data, size, offers) || offers.empty() || !client.trade ||
        client.trade->ending || (client.tradeFlags & stagingBlocked)) {
        return true;
    }
    const auto& trade = *client.trade;
    const auto id = trade.participants[0].sessionId == client.sessionId ?
        trade.participants[1].sessionId : trade.participants[0].sessionId;
    const auto other = clients_.find(id);
    if (other == clients_.end() || !other->second->loadedCharacter) {
        return true;
    }
    auto& target = *other->second;
    if (static_cast<std::int64_t>(offers.size()) + target.loadedCharacter->InventorySlotsUsed() >
        static_cast<std::int64_t>(protocol::maxCharacterInventoryItems)) {
        return QueueTradeMessage(client, trade_message::capacity);
    }
    const auto& inventory = client.loadedCharacter->inventory;
    std::vector<protocol::InventoryItem> rows;
    rows.reserve(offers.size());
    for (const auto& offer : offers) {
        const auto item = protocol::FindInventoryPosition(inventory, offer.itemId);
        const auto kind = item == inventory.end() ? InventoryItemKind::Missing :
            itemDefinitions_.Find(item->index, config_.country).kind;
        if (!offer.itemId || offer.quantity <= 0 || item == inventory.end() || item->id != offer.itemId ||
            !CanOfferItem(*item, kind, offer.quantity, config_.systemFlags)) {
            client.tradeOffers.clear();
            return QueueTradeMessage(client, trade_message::invalidOffer);
        }
        auto offered = *item;
        offered.quantity = static_cast<std::uint32_t>(offer.quantity);
        rows.push_back(offered);
        client.tradeOffers.push_back(offer);
    }
    const auto packet = protocol::EncodeTradeOffers(rows);
    return !packet.empty() && QueueOutput(target, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::ValidateTradeOffers(const Connection& client) const
{
    if (!client.trade || client.trade->deleted) {
        return false;
    }
    const auto& inventory = client.loadedCharacter->inventory;
    for (const auto& offer : client.tradeOffers) {
        const auto item = protocol::FindInventoryPosition(inventory, offer.itemId);
        if (offer.quantity < 0 || item == inventory.end() || item->id != offer.itemId ||
            static_cast<std::int32_t>(item->quantity) < offer.quantity) {
            return false;
        }
    }
    return true;
}

bool CClientListener::TransferTradeOffers(Connection& source, Connection& destination)
{
    bool queued = true;
    auto& profile = *source.loadedCharacter;
    for (const auto& offer : source.tradeOffers) {
        const auto item = protocol::FindInventoryPosition(profile.inventory, offer.itemId);
        if (item == profile.inventory.end() || item->id != offer.itemId) {
            continue;
        }
        auto transferred = *item;
        if (static_cast<std::int32_t>(item->quantity) <= offer.quantity) {
            transferred.info |= 4;
            const auto packet = protocol::EncodeTradedItemRemoval(item->id);
            queued = QueueOutput(source, packet.data(), static_cast<DWORD>(packet.size()), true) && queued;
            database_.TransferGroundItem(source.characterId, 0, *item, protocol::main_to_db::trade::itemReason);
            if (profile.currencyItemId == item->id) {
                profile.currencyItemId = 0;
            }
            profile.inventory.erase(item);
        } else {
            queued = ChangeOwnedItem(source, item->id, -offer.quantity, protocol::main_to_db::trade::itemReason) && queued;
            transferred = {0, transferred.index, 0, 0,
                transferred.stackable ? static_cast<std::uint32_t>(offer.quantity) : 1u,
                0, transferred.stackable, transferred.currency};
        }
        const auto inserted = InsertOwnedItem(destination, transferred, protocol::main_to_db::trade::itemReason, queued);
        if (inserted != 1) {
            log_.Add(CLog::Error, "Fail to insert trade item.(iid:%d, index:%d, prefix:%d, num:%d)",
                static_cast<int>(transferred.id), static_cast<int>(transferred.index),
                static_cast<int>(transferred.prefix), static_cast<int>(transferred.quantity));
        }
    }
    return queued;
}

bool CClientListener::FinishTrade(const std::shared_ptr<PlayerTrade>& trade, std::uint8_t mode)
{
    if (!trade || trade->deleted) {
        return true;
    }
    trade->ending = true;
    trade->deleted = true;
    bool queued = true;
    const auto packet = protocol::EncodeTradeEnd(mode);
    for (const auto& participant : trade->participants) {
        const auto found = clients_.find(participant.sessionId);
        if (found == clients_.end() || found->second->trade != trade) {
            continue;
        }
        auto& client = *found->second;
        queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && queued;
        client.tradeOffers.clear();
        client.trade.reset();
        client.tradeFlags &= ~stagingBlocked;
    }
    return queued;
}

bool CClientListener::CancelTrade(Connection& client, bool explicitCancel)
{
    const auto trade = client.trade;
    if (!trade || (explicitCancel && trade->canceled)) {
        return true;
    }
    if (explicitCancel) {
        trade->canceled = true;
    }
    return FinishTrade(trade, explicitCancel ? trade_end::canceled : trade_end::failed);
}

bool CClientListener::HandleTradeConfirmation(Connection& client)
{
    const auto trade = client.trade;
    if (!trade) {
        return true;
    }
    client.tradeFlags |= confirmed;
    const auto otherId = trade->participants[0].sessionId == client.sessionId ?
        trade->participants[1].sessionId : trade->participants[0].sessionId;
    const auto other = clients_.find(otherId);
    if (other == clients_.end() || !other->second->loadedCharacter) {
        return CancelTrade(client, false);
    }
    auto& counterpart = *other->second;
    bool queued = QueueTradeMessage(counterpart, trade_message::confirmed);
    if (!(counterpart.tradeFlags & confirmed) || trade->ending) {
        return queued;
    }
    auto& first = *clients_.at(trade->participants[0].sessionId);
    auto& second = *clients_.at(trade->participants[1].sessionId);
    trade->ending = true;
    if (!InTradeRange(first.loadedCharacter->properties, second.loadedCharacter->properties) ||
        !ValidateTradeOffers(first) || !ValidateTradeOffers(second)) {
        return FinishTrade(trade, trade_end::failed) && queued;
    }
    queued = TransferTradeOffers(first, second) && queued;
    queued = TransferTradeOffers(second, first) && queued;
    return FinishTrade(trade, trade_end::completed) && queued;
}

} // namespace mainsvrt
