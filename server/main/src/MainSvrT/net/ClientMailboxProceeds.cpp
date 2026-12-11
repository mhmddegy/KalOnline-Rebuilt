#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/MailboxProceeds.h"

#include <algorithm>
#include <new>

namespace mainsvrt {

bool CClientListener::DeliverMailboxProceeds(Connection& client, protocol::MailboxReference& mail,
                                             const DbMailboxReply& reply)
{
    protocol::InventoryItem source{};
    if (!protocol::DecodeMailboxProceedsOffer(mail, reply.payload, reply.size, itemDefinitions_, config_.country, source)) {
        database_.AbortMailboxClaim(client.characterId, mail);
        return true;
    }
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    const auto wallet = std::find_if(inventory.begin(), inventory.end(),
        [&](const protocol::InventoryItem& candidate) { return protocol::CanMergeCurrencyStacks(candidate, source); });

    bool queued;
    if (wallet != inventory.end()) {
        if (!database_.CommitMailboxProceeds(client.characterId, mail, source, &*wallet)) {
            database_.AbortMailboxClaim(client.characterId, mail);
            return true;
        }
        wallet->quantity += source.quantity;
        const auto quantity = protocol::EncodeItemQuantityNotice(wallet->id, wallet->quantity, protocol::item_reason::claimMail);
        queued = QueueOutput(client, quantity.data(), static_cast<DWORD>(quantity.size()), true);
    } else {
        if (profile.InventorySlotsUsed() >= static_cast<std::int64_t>(protocol::maxCharacterInventoryItems)) {
            return RejectMailboxClaimAtCapacity(client, mail);
        }
        try {
            inventory.reserve(inventory.size() + 1);
        } catch (const std::bad_alloc&) {
            database_.AbortMailboxClaim(client.characterId, mail);
            return false;
        }
        if (!source.id) {
            source.id = database_.AllocateItemId();
        }
        const auto position = protocol::FindInventoryPosition(inventory, source.id);
        if ((position != inventory.end() && position->id == source.id) ||
            !database_.CommitMailboxProceeds(client.characterId, mail, source, nullptr)) {
            database_.AbortMailboxClaim(client.characterId, mail);
            return true;
        }
        source.awaitingClaimReadback = true;
        inventory.insert(position, source);
        RecordCurrencyChange(static_cast<std::int32_t>(source.quantity));
        profile.currencyItemId = source.id;
        const auto item = protocol::EncodeGeneralItemInsertion(source);
        queued = QueueOutput(client, item.data(), static_cast<DWORD>(item.size()), true);
    }
    const auto claimed = protocol::EncodeMailboxClaimed(mail);
    mail.MarkClaimed();
    return queued && QueueOutput(client, claimed.data(), static_cast<DWORD>(claimed.size()), true);
}

} // namespace mainsvrt
