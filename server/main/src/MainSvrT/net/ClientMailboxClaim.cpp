#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/MailboxProceeds.h"

#include <algorithm>
#include <limits>
#include <new>
#include <tuple>

namespace mainsvrt {
namespace {

constexpr auto maxAttachmentId = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());

auto ClaimFields(const protocol::MailboxReference& mail)
{
    return std::tie(mail.category, mail.attachmentId, mail.senderId, mail.attachmentIndex,
                    mail.attachmentPrefix, mail.attachmentQuantity, mail.price, mail.attachmentVersion);
}

} // namespace

bool CClientListener::HandleMailboxClaimRequest(Connection& client, const protocol::MailboxReference& mail)
{
    using namespace protocol::main_to_client::mailbox_notice;
    if (mail.category < protocol::mailbox_category::attachment || mail.category > protocol::mailbox_category::proceeds) {
        return true;
    }
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    if (mail.price) {
        if (mail.category != protocol::mailbox_category::attachment) {
            return true;
        }
        if (protocol::FindFundedWallet(inventory, profile.currencyItemId, mail.price) == inventory.end()) {
            return QueueMailboxNotice(client, insufficientFunds, mail.mailId);
        }
        if (!mail.senderId || !mail.senderName.front()) {
            return true;
        }
    }
    if (profile.InventorySlotsUsed() >= static_cast<std::int64_t>(protocol::maxCharacterInventoryItems)) {
        return QueueMailboxNotice(client, inventoryFull, mail.mailId);
    }
    const bool proceeds = protocol::IsMailboxProceeds(mail);
    if (!mail.attachmentQuantity || mail.attachmentQuantity > maxAttachmentId || mail.attachmentId > maxAttachmentId ||
        (proceeds && mail.senderId == client.characterId) ||
        (!proceeds && !mail.attachmentId && !protocol::IsGeneratedMailboxAttachment(mail))) {
        return true;
    }

    try {
        mailboxClaims_.emplace(mail.mailId, PendingMailboxClaim{client.characterId, client.worldCharacterId, mail});
    } catch (const std::bad_alloc&) {
        return false;
    }
    if (!database_.ReserveMailboxClaim(client.characterId, mail)) {
        mailboxClaims_.erase(mail.mailId);
    }
    return true;
}

void CClientListener::DeliverMailboxClaimReply(const DbMailboxReply& reply)
{
    if (reply.size < sizeof(std::uint32_t)) {
        return;
    }
    const auto mailId = protocol::ReadU32(reply.payload);
    const auto pending = mailboxClaims_.find(mailId);
    if (pending == mailboxClaims_.end() || pending->second.characterId != reply.characterId) {
        return;
    }
    const auto reservation = pending->second;
    mailboxClaims_.erase(pending);

    const auto owner = FindWorldCharacter(reservation.worldId);
    if (!owner || owner->characterId != reply.characterId) {
        if (FindLoadedCharacter(reply.characterId)) {
            database_.AbortMailboxClaim(reply.characterId, mailId);
        } else {
            protocol::MailboxReference abandoned{};
            abandoned.mailId = mailId;
            database_.AbortMailboxClaim(reply.characterId, abandoned);
        }
        return;
    }
    if (!DeliverOwnedMailboxClaim(*owner, reservation.mail, reply)) {
        Retire(*owner);
    }
}

bool CClientListener::DeliverOwnedMailboxClaim(Connection& client, const protocol::MailboxReference& reservation,
                                               const DbMailboxReply& reply)
{
    const auto cached = client.mailbox.find(reservation.mailId);
    if (cached == client.mailbox.end() || ClaimFields(cached->second) != ClaimFields(reservation) ||
        (reservation.price && cached->second.senderName != reservation.senderName)) {
        database_.AbortMailboxClaim(client.characterId, reservation.mailId);
        return true;
    }
    auto& mail = cached->second;
    if (protocol::IsMailboxProceeds(mail)) {
        return DeliverMailboxProceeds(client, mail, reply);
    }
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    protocol::InventoryItem payment{};
    if (mail.price) {
        const auto wallet = protocol::FindFundedWallet(inventory, profile.currencyItemId, mail.price);
        if (wallet == inventory.end()) {
            const auto queued = QueueMailboxNotice(client, protocol::main_to_client::mailbox_notice::insufficientFunds,
                                                   mail.mailId);
            database_.AbortMailboxClaim(client.characterId, mail);
            return queued;
        }
        // Keep the original wallet fields across the potential inventory reallocation.
        payment = *wallet;
    }
    protocol::InventoryItem item{};
    if (!protocol::DecodeMailboxGeneralClaim(mail, reply.payload, reply.size, itemDefinitions_, config_.country, item)) {
        database_.AbortMailboxClaim(client.characterId, mail);
        return true;
    }

    const auto merge = item.stackable ? std::find_if(inventory.begin(), inventory.end(),
        [&](const protocol::InventoryItem& target) { return protocol::CanMergeGeneralStacks(target, item, config_.country); })
        : inventory.end();
    const bool mergeStack = merge != inventory.end();
    if (!mergeStack) {
        if (profile.InventorySlotsUsed() >= static_cast<std::int64_t>(protocol::maxCharacterInventoryItems)) {
            return RejectMailboxClaimAtCapacity(client, mail);
        }
        try {
            inventory.reserve(inventory.size() + 1);
        } catch (const std::bad_alloc&) {
            database_.AbortMailboxClaim(client.characterId, mail);
            return false;
        }
        if (!item.id) {
            item.id = database_.AllocateItemId();
        }
    }

    const auto* wallet = payment.id ? &payment : nullptr;
    const auto position = protocol::FindInventoryPosition(inventory, item.id);
    if ((item.id && position != inventory.end() && position->id == item.id) ||
        !database_.CommitMailboxClaim(client.characterId, profile.name, mail, item, wallet, mergeStack ? &*merge : nullptr)) {
        database_.AbortMailboxClaim(client.characterId, mail);
        return true;
    }

    protocol::ItemQuantityNoticeFrame mergeFrame;
    if (mergeStack) {
        merge->quantity += item.quantity;
        mergeFrame = protocol::EncodeItemQuantityNotice(merge->id, merge->quantity, protocol::item_reason::claimMail);
    }

    protocol::ItemQuantityNoticeFrame paymentFrame;
    if (wallet) {
        const auto remaining = payment.quantity - mail.price;
        const auto walletPosition = protocol::FindInventoryPosition(inventory, payment.id);
        if (remaining) {
            walletPosition->quantity = remaining;
        } else {
            inventory.erase(walletPosition);
            profile.currencyItemId = 0;
        }
        paymentFrame = protocol::EncodeItemQuantityNotice(payment.id, remaining, protocol::item_reason::claimMail);
    }

    bool queued;
    if (mergeStack) {
        queued = QueueOutput(client, mergeFrame.data(), static_cast<DWORD>(mergeFrame.size()), true);
    } else {
        // The original finalize packet is one-way. A character load confirms the new owner.
        item.awaitingClaimReadback = true;
        inventory.insert(protocol::FindInventoryPosition(inventory, item.id), item);
        const auto itemFrame = protocol::EncodeGeneralItemInsertion(item);
        queued = QueueOutput(client, itemFrame.data(), static_cast<DWORD>(itemFrame.size()), true);
    }
    const auto mailFrame = protocol::EncodeMailboxClaimed(mail);
    mail.MarkClaimed();
    return queued &&
        (!wallet || QueueOutput(client, paymentFrame.data(), static_cast<DWORD>(paymentFrame.size()), true)) &&
        QueueOutput(client, mailFrame.data(), static_cast<DWORD>(mailFrame.size()), true);
}

bool CClientListener::RejectMailboxClaimAtCapacity(Connection& client, const protocol::MailboxReference& mail)
{
    database_.AbortMailboxClaim(client.characterId, mail);
    const std::uint8_t message[] = {4, 0, protocol::main_to_client::message, protocol::client_message::inventoryCapacity};
    return QueueOutput(client, message, sizeof message, true) &&
        QueueMailboxNotice(client, protocol::main_to_client::mailbox_notice::inventoryFull, mail.mailId);
}

} // namespace mainsvrt
