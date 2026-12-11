#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/protocol/NpcInteraction.h"
#include "mainsvrt/protocol/QuestInteraction.h"
#include "mainsvrt/protocol/PlayerTrade.h"
#include "mainsvrt/protocol/PrivateShop.h"
#include "mainsvrt/protocol/PartyLoot.h"
#include "mainsvrt/protocol/Mora.h"
#include "mainsvrt/system/Log.h"

#include <algorithm>
#include <limits>
#include <new>

namespace mainsvrt {
namespace {
constexpr auto maximumCount = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());
}

bool CClientListener::ChangeOwnedItem(Connection& client, std::uint32_t itemId, std::int32_t change,
                                         std::uint8_t reason, bool allowCarriedGeneral)
{
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    const auto item = protocol::FindInventoryPosition(inventory, itemId);
    if (item == inventory.end() || item->id != itemId ||
        (!item->SupportsGenericItemOperations() && !(allowCarriedGeneral && item->carriedOnly && !item->cocoon.present))) {
        return true;
    }
    const auto original = *item;
    const auto total = std::int64_t{item->quantity} + change;
    if (change > 0 && total > maximumCount) {
        log_.Add(CLog::Error, "Excess of Item Num : PID(%d), Index(%d), IID(%d), Num(%d), AddNum(%d)",
                 static_cast<int>(client.characterId), static_cast<int>(item->index), static_cast<int>(item->id),
                 static_cast<int>(item->quantity), static_cast<int>(change));
    }
    item->quantity = total <= 0 ? 0u : static_cast<std::uint32_t>((std::min)(total, std::int64_t{maximumCount}));
    if (item->currency && reason != protocol::main_to_db::trade::itemReason && reason != protocol::main_to_db::privateShop::itemReason) {
        RecordCurrencyChange(change);
    }
    const auto packet = protocol::EncodeItemQuantityNotice(item->id, item->quantity, reason);
    const bool queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    database_.PersistItemQuantityChange(client.characterId, original, change, reason);
    if (!item->quantity) {
        if (profile.currencyItemId == item->id) {
            profile.currencyItemId = 0;
        }
        inventory.erase(item);
    }
    return queued;
}

int CClientListener::InsertOwnedItem(Connection& client, protocol::InventoryItem item, std::uint8_t reason,
                                       bool& outputReady, bool generatedCurrency, std::uint32_t* insertedItemId,
                                       bool allowCarriedGeneral)
{
    if (insertedItemId) *insertedItemId=0;
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    const auto merge = std::find_if(inventory.begin(), inventory.end(), [&](const auto& owned) {
        if (item.currency) return protocol::CanMergeCurrencyStacks(owned, item);
        if (allowCarriedGeneral && item.carriedOnly && owned.carriedOnly) {
            auto permittedSource = item;
            auto permittedTarget = owned;
            permittedSource.carriedOnly = false;
            permittedTarget.carriedOnly = false;
            return protocol::CanMergeGeneralStacks(permittedTarget, permittedSource, config_.country);
        }
        return protocol::CanMergeGeneralStacks(owned, item, config_.country);
    });
    if (merge != inventory.end()) {
        if (insertedItemId) *insertedItemId=merge->id;
        outputReady = ChangeOwnedItem(client, merge->id, static_cast<std::int32_t>(item.quantity), reason, allowCarriedGeneral) && outputReady;
        if (item.currency && generatedCurrency) profile.pendingMentorMoney += item.quantity;
        if ((reason == protocol::main_to_db::trade::itemReason || reason == protocol::main_to_db::privateShop::itemReason) && item.id) {
            database_.DeleteGroundItem(client.characterId, item, reason);
        }
        return 1;
    }
    if (profile.InventorySlotsUsed() >= static_cast<std::int64_t>(protocol::maxCharacterInventoryItems) && reason != protocol::main_to_db::merchant::sellReason &&
        reason != protocol::main_to_db::quest::itemReason && reason != protocol::main_to_db::fishTrap::itemReason &&
        reason != protocol::main_to_db::trade::itemReason && reason != protocol::main_to_db::partyLoot::itemReason &&
        reason != protocol::main_to_db::mora::moneyReason &&
        reason != protocol::main_to_db::equipment_salvage::destructionReason &&
        reason != protocol::main_to_db::equipment_salvage::armorRewardReason) {
        const std::uint8_t packet[] = {4, 0, protocol::main_to_client::message, protocol::client_message::inventoryCapacity};
        outputReady = QueueOutput(client, packet, sizeof packet, true) && outputReady;
        return 2;
    }
    try {
        inventory.reserve(inventory.size() + 1);
    } catch (const std::bad_alloc&) {
        return 0;
    }
    const bool retainedExchangeItem = (reason == protocol::main_to_db::trade::itemReason ||
        reason == protocol::main_to_db::privateShop::itemReason) && item.id;
    if (!retainedExchangeItem) {
        item.id = database_.AllocateItemId();
    }
    if (reason == protocol::main_to_db::trade::itemReason) {
        item.info &= ~std::uint32_t{4};
    }
    const auto position = protocol::FindInventoryPosition(inventory, item.id);
    if (!item.id || (position != inventory.end() && position->id == item.id)) {
        return 0;
    }
    inventory.insert(position, item);
    if (insertedItemId) *insertedItemId=item.id;
    if (item.currency) {
        profile.currencyItemId = item.id;
        if (generatedCurrency) profile.pendingMentorMoney += item.quantity;
        if (reason != protocol::main_to_db::trade::itemReason) {
            RecordCurrencyChange(static_cast<std::int32_t>(item.quantity));
        }
    }
    const auto packet = protocol::EncodeClientItemInsertion(item);
    outputReady = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && outputReady;
    if (retainedExchangeItem) {
        database_.TransferGroundItem(0, client.characterId, item, reason);
    } else {
        database_.PersistItemInsertion(client.characterId, item, reason);
    }
    return 1;
}

} // namespace mainsvrt
