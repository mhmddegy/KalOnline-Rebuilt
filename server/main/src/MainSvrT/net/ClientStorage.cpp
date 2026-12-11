#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/StorageTransfers.h"
#include "mainsvrt/world/ServiceActors.h"
#include "mainsvrt/system/Log.h"

#include <algorithm>
#include <limits>
#include <new>

namespace mainsvrt {
namespace {

constexpr auto maxTransferQuantity = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());
constexpr auto depositFee = protocol::storage_transfer::ownedEntryFee;

} // namespace

bool CClientListener::HandleStorageTransfer(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                             std::size_t size, bool withdrawal)
{
    protocol::StorageTransferHeader header{};
    const auto& profile = *client.loadedCharacter;
    if (!protocol::DecodeStorageTransferHeader(row, data, size, header) || !header.count ||
        !serviceActors_.CanReply(header.actorId, profile.properties.x, profile.properties.y)) {
        return true;
    }

    constexpr auto storageLimit = protocol::storage_transfer::storedCapacity;
    const auto currentSize = withdrawal ? profile.InventorySlotsUsed() : static_cast<std::int64_t>(profile.storage.size());
    if (currentSize + header.count > static_cast<std::int64_t>(withdrawal ? protocol::maxCharacterInventoryItems : storageLimit)) {
        const std::uint8_t response[] = {
            4, 0, protocol::main_to_client::message,
            withdrawal ? protocol::client_message::inventoryCapacity : protocol::client_message::storageCapacity
        };
        return QueueOutput(client, response, sizeof response, true);
    }

    const auto* items = data + protocol::storageTransferHeaderSize;
    const auto itemBytes = size - protocol::storageTransferHeaderSize;
    if (withdrawal) {
        return itemBytes < header.count * protocol::storageTransferRowSize ||
            WithdrawStorageItems(client, row, items, header.count);
    }
    return DepositStorageItems(client, row, items, itemBytes, header.count);
}

bool CClientListener::DepositStorageItems(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                         std::size_t size, std::uint8_t count)
{
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    const auto walletId = profile.currencyItemId;
    const auto wallet = protocol::FindInventoryPosition(inventory, walletId);
    if (!walletId || wallet == inventory.end() || wallet->id != walletId || !wallet->currency ||
        !wallet->quantity || wallet->quantity > maxTransferQuantity || size < protocol::storageTransferRowSize) {
        return true;
    }
    const auto leading = protocol::DecodeStorageTransferItem(row, data);
    const bool leadingWallet = leading.id == walletId && leading.quantity > 0;
    if (!leadingWallet) {
        if (leading.id) --count;
        data += protocol::storageTransferRowSize;
        size -= protocol::storageTransferRowSize;
    }
    const auto principal = leadingWallet ? static_cast<std::uint32_t>(leading.quantity) : 0;
    // Signed-overflow/malformed balances remain outside the recovered ordinary lane.
    if (size < count * protocol::storageTransferRowSize ||
        std::uint64_t{wallet->quantity} < std::uint64_t{principal} + count * depositFee) {
        return true;
    }
    // Decline a batch containing a carried-only item before changing any owner
    // or charging its wallet. The following loop retains normal fee behavior.
    for (unsigned i = 0; i < count; ++i) {
        const auto request = protocol::DecodeStorageTransferItem(row, data + i * protocol::storageTransferRowSize);
        const auto item = protocol::FindInventoryPosition(inventory, request.id);
        if (item != inventory.end() && item->id == request.id && !item->SupportsGenericItemOperations()) return true;
    }

    bool outputReady = true;
    std::uint32_t fee = 0;
    for (unsigned i = 0; i < count; ++i, data += protocol::storageTransferRowSize) {
        const auto request = protocol::DecodeStorageTransferItem(row, data);
        const auto found = protocol::FindInventoryPosition(inventory, request.id);
        if (request.quantity <= 0 || found == inventory.end() || found->id != request.id ||
            found->awaitingClaimReadback) continue;
        // The wrapper charges for a found owned object even when its virtual refuses storage.
        fee += depositFee;
        const auto source = *found;
        // Quest +98 is the original 41EB10 refusal; the wrapper already
        // counted this owned row for the fee, with no storage mutation.
        if (source.questCommon) continue;
        const bool equipment = source.weapon.present || source.armor.present;
        if (!source.quantity || source.quantity > maxTransferQuantity ||
            (equipment && (source.info & protocol::item_info::equipped))) continue;
        const auto amount = source.stackable ? (std::min)(static_cast<std::uint32_t>(request.quantity), source.quantity)
                                             : source.quantity;
        const auto remaining = source.quantity - amount;
        auto cached = profile.storage.end();
        if (source.stackable) {
            auto key = source;
            if (key.currency) key.version = 0;
            cached = std::find_if(profile.storage.begin(), profile.storage.end(), [&](const auto& stored) {
                return protocol::StorageRowMatchesStack(stored.second, key, config_.country);
            });
        }
        const bool merges = cached != profile.storage.end();
        auto destination = source;
        destination.quantity = amount;
        if (merges) {
            const auto quantity = protocol::ReadStoredItemQuantity(cached->second);
            if (!quantity || quantity > maxTransferQuantity - amount) continue;
            destination.id = static_cast<std::uint32_t>(cached->first);
        } else {
            if (remaining) destination.id = database_.AllocateItemId();
            const auto existing = protocol::FindInventoryPosition(inventory, destination.id);
            if (remaining && existing != inventory.end() && existing->id == destination.id) continue;
            try {
                const auto inserted = profile.storage.emplace(static_cast<std::int32_t>(destination.id),
                                                              protocol::MakeDepositedStorageRow(destination));
                if (!inserted.second) continue;
                cached = inserted.first;
            } catch (const std::bad_alloc&) { return false; }
        }
        const auto notice = protocol::EncodeItemQuantityNotice(source.id, remaining, protocol::item_reason::storageTransfer);
        // Equipment and nonstackable General publish before Data11; stackable General and Money publish after their writes.
        const bool noticeFirst = equipment || (!source.currency && !source.stackable);
        if (noticeFirst) outputReady = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && outputReady;
        if (remaining || merges) {
            (void)database_.DepositStorageStack(client.characterId, client.accountId, source, destination.id, amount, merges);
        } else {
            (void)database_.DepositStorageItem(source.id, client.characterId, client.accountId, static_cast<std::int32_t>(amount));
        }
        if (merges) protocol::WriteStoredItemQuantity(cached->second, protocol::ReadStoredItemQuantity(cached->second) + amount);
        if (remaining) {
            found->quantity = remaining;
        } else {
            if (source.currency) profile.currencyItemId = 0;
            inventory.erase(found);
        }
        if (!noticeFirst) outputReady = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && outputReady;
    }

    // A fully deposited captured Money object is deleted and receives no final fee call.
    // Deleting a different Money object can clear the cache without deleting this captured wallet.
    const auto captured = protocol::FindInventoryPosition(inventory, walletId);
    if (captured == inventory.end() || captured->id != walletId) return outputReady;
    const auto source = *captured;
    if (source.quantity < fee) return outputReady; // malformed/overflow balances are a separate family
    const auto remaining = source.quantity - fee;
    const auto notice = protocol::EncodeItemQuantityNotice(walletId, remaining, protocol::item_reason::storageTransfer);
    outputReady = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && outputReady;
    if (remaining) captured->quantity = remaining;
    else { inventory.erase(captured); profile.currencyItemId = 0; }
    RecordCurrencyChange(-static_cast<std::int32_t>(fee));
    (void)database_.ChargeStorageFee(client.characterId, source, fee);
    return outputReady;
}

bool CClientListener::WithdrawStorageItems(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                          std::uint8_t count)
{
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    try { inventory.reserve(inventory.size() + count); }
    catch (const std::bad_alloc&) { return false; }
    bool outputReady = true;
    for (unsigned i = 0; i < count; ++i, data += protocol::storageTransferRowSize) {
        const auto request = protocol::DecodeStorageTransferItem(row, data);
        if (request.quantity <= 0) continue;
        const auto stored = profile.storage.find(static_cast<std::int32_t>(request.id));
        protocol::InventoryItem item{};
        if (stored == profile.storage.end() ||
            !protocol::DecodeStoredTransferItem(stored->second, itemDefinitions_, config_.country, item) ||
            !item.quantity || item.quantity > maxTransferQuantity) continue;
        const auto amount = item.stackable ? (std::min)(static_cast<std::uint32_t>(request.quantity), item.quantity)
                                           : item.quantity;
        const auto remaining = item.quantity - amount;
        const auto merge = std::find_if(inventory.begin(), inventory.end(), [&](const auto& target) {
            return item.currency ? protocol::CanMergeCurrencyStacks(target, item)
                                 : protocol::CanMergeGeneralStacks(target, item, config_.country);
        });
        const bool merges = merge != inventory.end();
        auto destination = item;
        destination.quantity = amount;
        if (merges) {
            if (merge->quantity > maxTransferQuantity) continue; // negative old-quantity branch remains separate
            const auto total = std::uint64_t{merge->quantity} + amount;
            if (total > maxTransferQuantity) {
                log_.Add(CLog::Error, "Excess of Item Num : PID(%d), Index(%d), IID(%d), Num(%d), AddNum(%d)",
                         static_cast<int>(client.characterId), static_cast<int>(merge->index), static_cast<int>(merge->id),
                         static_cast<int>(merge->quantity), static_cast<int>(amount));
            }
            merge->quantity = static_cast<std::uint32_t>((std::min)(total, std::uint64_t{maxTransferQuantity}));
            const auto packet = protocol::EncodeStorageInventoryQuantity(merge->id, merge->quantity);
            outputReady = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && outputReady;
            (void)database_.WithdrawStorageStack(client.characterId, item, merge->id, amount, true);
        } else {
            if (remaining) {
                destination.id = database_.AllocateItemId();
                destination.info = protocol::ReadStoredItemInfo(stored->second);
            }
            const auto position = protocol::FindInventoryPosition(inventory, destination.id);
            if (position != inventory.end() && position->id == destination.id) continue;
            const auto packet = protocol::EncodeStorageItemAddition(destination);
            outputReady = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && outputReady;
            if (remaining) (void)database_.WithdrawStorageStack(client.characterId, item, destination.id, amount, false);
            else (void)database_.WithdrawStorageItem(item.id, client.characterId, static_cast<std::int32_t>(amount));
            inventory.insert(position, destination);
            if (destination.currency) profile.currencyItemId = destination.id;
        }
        if (remaining) protocol::WriteStoredItemQuantity(stored->second, remaining);
        else profile.storage.erase(stored);
    }
    return outputReady;
}

} // namespace mainsvrt
