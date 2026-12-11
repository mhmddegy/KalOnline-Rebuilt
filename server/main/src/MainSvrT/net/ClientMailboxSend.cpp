#include "ClientConnection.h"

#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/CharacterNames.h"
#include "mainsvrt/protocol/MailboxSend.h"
#include "mainsvrt/system/Log.h"

#include <algorithm>
#include <limits>
#include <new>

namespace mainsvrt {
namespace {

bool IsMailRecipient(const std::string& recipient, const std::string& sender)
{
    return recipient != sender && protocol::IsValidCharacterLookupName(recipient.data(), recipient.size());
}

auto FindMailAttachment(CharacterProfile& profile, std::uint32_t id, std::uint32_t quantity)
{
    auto& inventory = profile.inventory;
    const auto item = protocol::FindInventoryPosition(inventory, id);
    constexpr auto maxItemId = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());
    constexpr std::uint32_t tradeRestrictionFlags = 0x88;
    constexpr auto unavailableItemFlags = tradeRestrictionFlags | protocol::item_info::equipped |
        protocol::item_info::stored;
    if (!id || id > maxItemId || !quantity || item == inventory.end() || item->id != id || item->currency ||
        item->weapon.present || item->armor.present || !item->SupportsMailboxAttachment() ||
        item->awaitingClaimReadback || item->quantity < quantity || item->quantity > maxItemId ||
        (!item->stackable && item->quantity != 1) || (item->info & unavailableItemFlags)) {
        return inventory.end();
    }
    return item;
}

} // namespace

bool CClientListener::SendMailboxDraft(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    try {
        protocol::MailSendDraft draft{};
        if (!protocol::DecodeMailSendDraft(row, data, size, draft)) {
            return true;
        }
        if (draft.category == protocol::mailbox_category::plain) {
            return SendPlainDraft(client, row, data, size, draft);
        }
        return SendAttachmentDraft(client, row, data, size, draft);
    } catch (const std::bad_alloc&) {
        return false;
    }
}

bool CClientListener::SendPlainDraft(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                    const protocol::MailSendDraft& draft)
{
    if (!size) {
        return true;
    }
    const auto count = CClientHandshake::DecodeByte(row, *data++);
    --size;
    const auto postage = count * protocol::ordinaryMailPostage;
    auto& profile = *client.loadedCharacter;
    std::string recipient;
    for (unsigned index = 0; index < count; ++index) {
        if (!protocol::DecodeMailSendRecipient(row, data, size, recipient) || !IsMailRecipient(recipient, profile.name)) {
            return true;
        }
        if (protocol::FindFundedWallet(profile.inventory, profile.currencyItemId, postage) == profile.inventory.end()) {
            return QueueMailboxNotice(client, protocol::main_to_client::mailbox_notice::insufficientFunds, 0);
        }
        if (!QueueMailDraft(client, recipient, draft, {})) {
            break;
        }
    }
    return true;
}

bool CClientListener::SendAttachmentDraft(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                         std::size_t size, const protocol::MailSendDraft& draft)
{
    using namespace protocol::main_to_client::mailbox_notice;
    auto& profile = *client.loadedCharacter;
    std::string recipient;
    protocol::MailSendAttachment request;
    if (!protocol::DecodeMailSendRecipient(row, data, size, recipient) ||
        !protocol::DecodeMailSendAttachment(row, data, size, request)) {
        return true;
    }
    const auto quantity = static_cast<std::int32_t>(request.quantity);
    const auto price = static_cast<std::int32_t>(request.payment);
    if (quantity < 0 || price < 0) {
        // Keep the original CP949 diagnostic independent of the compiler's source encoding.
        log_.Add(CLog::Error, "\xBC\xD2\xC6\xF7 \xB8\xDE\xB8\xF0\xB8\xAE \xC7\xD8\xC5\xB7"
                 "(MAIL_T_PARCEL)\tUID:\t%d\tName:%s\tPID:\t%d\tIndex:\t%d\tNum:\t%d,\tPay:\t%d",
                 static_cast<int>(client.accountId), profile.name.c_str(), static_cast<int>(client.characterId),
                 static_cast<int>(request.index), quantity, price);
        return CloseSession(client, CClientHandshake::CloseReason::InvalidMailAttachment,
                            protocol::logout_reason::invalidMailAttachment);
    }
    if (!IsMailRecipient(recipient, profile.name)) {
        return true;
    }
    const bool currencyHint = request.index == protocol::currencyMailItemIndex;
    const auto fundsRequired = protocol::attachmentMailPostage + (currencyHint ? request.quantity : 0);
    if (protocol::FindFundedWallet(profile.inventory, profile.currencyItemId, fundsRequired) == profile.inventory.end()) {
        return QueueMailboxNotice(client, insufficientFunds, 0);
    }
    if (!quantity) {
        return true;
    }
    const auto earlier = mailboxSends_.find(client.characterId);
    if (earlier != mailboxSends_.end() && std::any_of(earlier->second.begin(), earlier->second.end(),
        [&](const PendingMailSend& mail) { return mail.worldId == client.worldCharacterId && mail.item.id != 0; })) {
        return QueueMailboxNotice(client, attachmentPending, 0);
    }
    if (currencyHint) {
        return true;
    }
    if (client.privateShop.listings.count(request.id)) return true;
    const auto item = FindMailAttachment(profile, request.id, request.quantity);
    if (item != profile.inventory.end()) {
        const auto index = item->quantity == request.quantity ? std::uint16_t{0} : item->index;
        const protocol::MailSendAttachment attachment{item->id, item->version, index, static_cast<std::uint8_t>(item->prefix),
                                                       request.quantity, request.payment};
        QueueMailDraft(client, recipient, draft, attachment);
    }
    return true;
}

bool CClientListener::QueueMailDraft(Connection& client, const std::string& recipient, const protocol::MailSendDraft& draft,
                                    const protocol::MailSendAttachment& item)
{
    auto& pending = mailboxSends_[client.characterId];
    pending.push_back({client.worldCharacterId, recipient, draft.category, item});
    if (database_.SendMail(client.characterId, client.loadedCharacter->name, recipient, draft, item)) {
        return true;
    }
    pending.pop_back();
    if (pending.empty()) {
        mailboxSends_.erase(client.characterId);
    }
    return false;
}

void CClientListener::DeliverMailboxSendResult(const DbMailboxReply& reply)
{
    protocol::MailSendResult result{};
    if (!protocol::DecodeMailSendResult(reply.payload, reply.size, result)) {
        return;
    }
    const bool sent = result.outcome == protocol::db_to_main::mailbox_send_result::ready;
    if (sent && std::find(recentMailSendIds_.begin(), recentMailSendIds_.end(), result.mailId) != recentMailSendIds_.end()) {
        return;
    }
    const auto entry = mailboxSends_.find(reply.characterId);
    if (entry == mailboxSends_.end()) {
        return;
    }
    auto& pending = entry->second;
    const auto request = std::find_if(pending.begin(), pending.end(), [&](const PendingMailSend& mail) {
        return mail.category == result.category && mail.item == result.attachment &&
            mail.recipientName.compare(0, mail.recipientName.size(), result.recipientName, result.recipientNameSize) == 0;
    });
    if (request == pending.end()) {
        return;
    }
    if (sent) {
        recentMailSendIds_[nextMailSendId_] = result.mailId;
        nextMailSendId_ = (nextMailSendId_ + 1) % recentMailSendIds_.size();
    }
    const auto worldId = request->worldId;
    pending.erase(request);
    if (pending.empty()) {
        mailboxSends_.erase(entry);
    }

    const auto client = FindWorldCharacter(worldId);
    if (!client || client->characterId != reply.characterId || client->finishAfterWrite) {
        if (sent) {
            database_.CancelMail(reply.characterId, result.mailId);
        }
        return;
    }
    if (!CompleteMailboxSend(*client, result)) {
        Retire(*client);
    }
}

bool CClientListener::SettleMailboxSend(Connection& client, const protocol::MailSendResult& result, std::uint8_t& outcome)
{
    using namespace protocol::main_to_client::mailbox_send_result;
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    const auto cost = protocol::MailPostage(result.category);
    const bool hasAttachment = result.category == protocol::mailbox_category::attachment;
    const auto item = hasAttachment ? FindMailAttachment(profile, result.attachment.id, result.attachment.quantity)
                                    : inventory.end();
    const auto wallet = protocol::FindFundedWallet(inventory, profile.currencyItemId, cost);
    if (hasAttachment && (item == inventory.end() || item->version != result.attachment.version ||
                          item->prefix != result.attachment.prefix ||
                          (item->quantity == result.attachment.quantity ? 0 : item->index) != result.attachment.index)) {
        outcome = unavailableItem;
        log_.Add(CLog::Normal, "CPlayer::MailSendResult()  not exist item(PID:%d), (index:%d) ",
                 static_cast<int>(client.characterId), static_cast<int>(result.attachment.index));
    } else if (wallet == inventory.end()) {
        outcome = insufficientFunds;
        log_.Add(CLog::Normal, "CPlayer::MailSendResult()  not enough money (PID:%d), (SRType:%d)",
                 static_cast<int>(client.characterId), static_cast<int>(outcome));
    } else if (!database_.PublishMail(client.characterId, result, *wallet, hasAttachment ? &*item : nullptr)) {
        outcome = storageError;
    }
    if (outcome != sent) {
        database_.RejectMail(client.characterId, result, outcome);
        return true;
    }

    const auto balance = wallet->quantity - cost;
    const auto postage = protocol::EncodeItemQuantityNotice(wallet->id, balance, protocol::item_reason::mailPostage);
    RecordCurrencyChange(-static_cast<std::int32_t>(cost));
    if (balance) {
        wallet->quantity = balance;
    } else {
        inventory.erase(wallet);
        profile.currencyItemId = 0;
    }
    bool queued = true;
    if (hasAttachment) {
        const auto source = protocol::FindInventoryPosition(inventory, result.attachment.id);
        const auto remaining = source->quantity - result.attachment.quantity;
        const auto notice = protocol::EncodeItemQuantityNotice(source->id, remaining, protocol::item_reason::sendMailItem);
        if (remaining) {
            source->quantity = remaining;
        } else {
            inventory.erase(source);
        }
        queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true);
    }
    return queued && QueueOutput(client, postage.data(), static_cast<DWORD>(postage.size()), true);
}

bool CClientListener::CompleteMailboxSend(Connection& client, const protocol::MailSendResult& result)
{
    using namespace protocol::main_to_client::mailbox_send_result;
    const bool ready = result.outcome == protocol::db_to_main::mailbox_send_result::ready;
    auto outcome = ready ? sent : result.outcome;
    const bool settled = !ready || SettleMailboxSend(client, result, outcome);
    const auto notice = protocol::EncodeMailSendResult(result, outcome);
    const bool queued = notice.size && settled && QueueOutput(client, notice.bytes.data(), notice.size, true);
    if (outcome == sent) {
        const auto recipient = FindLoadedCharacter(result.recipientId);
        if (recipient && !recipient->finishAfterWrite) {
            const auto arrival = protocol::EncodeMailArrival(client.loadedCharacter->name);
            if (arrival.size && !QueueOutput(*recipient, arrival.bytes.data(), arrival.size, true)) {
                if (recipient.get() == &client) {
                    return false;
                }
                Retire(*recipient);
            }
        }
    }
    return queued;
}

} // namespace mainsvrt
