#include "dbsvrt/services/MailSendService.h"

#include "dbsvrt/database/Database.h"

#include <algorithm>
#include <cstring>
#include <ctime>
#include <new>

namespace dbsvrt { namespace services {
namespace {

constexpr std::size_t maxNameBytes = 16;
constexpr std::size_t maxBodyBytes = 512;
constexpr int liveInboxLimit = 100;
constexpr int plainMailLifetimeSeconds = 2592000;
constexpr int attachmentMailLifetimeSeconds = 172800;
constexpr int payableAttachmentLifetimeSeconds = 3600;
constexpr int unavailableAttachmentInfo = 0x88 | 0x11;

bool HasAttachment(const MailSendAttachment& attachment)
{
    return attachment.itemId > 0;
}

int StoredAttachmentIndex(const MailSendAttachment& attachment)
{
    const int index = attachment.index;
    return index > 32767 ? index - 65536 : index;
}

int StoredAttachmentId(const MailSendAttachment& attachment)
{
    return attachment.index == 0 ? attachment.itemId : 0;
}

void BindName(database::CDB& db, SQLUSMALLINT parameter, const char* name, SQLLEN& length)
{
    length = static_cast<SQLLEN>(std::strlen(name));
    db.BindParam(parameter, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, maxNameBytes, 0,
                 const_cast<char*>(name), length + 1, &length);
}

MailSendOffer InsertPendingMail(i32 senderId, u8 priority, const char* sender, const char* recipient, const char* body,
                                const MailSendAttachment& attachment, int& attachmentIndex, int& attachmentInfo)
{
    MailSendOffer offer = {MailSendResult::InsertFailed, 0, 0};
    const auto senderLength = std::strlen(sender);
    const auto recipientLength = std::strlen(recipient);
    if (recipientLength == 0 || recipientLength > maxNameBytes) {
        offer.result = MailSendResult::UnknownRecipient;
        return offer;
    }
    const auto bodyLength = std::strlen(body);
    if (senderId <= 0 || senderLength == 0 || senderLength > maxNameBytes || bodyLength > maxBodyBytes) return offer;

    SQLLEN senderIndicator = 0;
    SQLLEN recipientIndicator = 0;
    SQLLEN bodyIndicator = static_cast<SQLLEN>(bodyLength);
    database::CDB db;
    if (!db.BeginTransaction()) return offer;

    BindName(db, 1, sender, senderIndicator);
    if (!db.Execute("SELECT [PID] FROM Player WHERE [PID] = %d AND [Name] = ?", senderId) || !db.Fetch()) return offer;

    db.Reset();
    // Serialize the ordinary inbox count and insert for one recipient.
    BindName(db, 1, recipient, recipientIndicator);
    if (!db.Execute("SELECT [PID] FROM Player WITH (UPDLOCK, HOLDLOCK) WHERE [Name] = ?") || !db.Fetch()) {
        offer.result = MailSendResult::UnknownRecipient;
        return offer;
    }
    offer.recipientId = db.GetInteger(1);
    if (offer.recipientId <= 0) {
        offer.result = MailSendResult::UnknownRecipient;
        offer.recipientId = 0;
        return offer;
    }

    const int now = static_cast<int>(std::time(nullptr));
    db.Reset();
    if (!db.Execute("SELECT COUNT(*) FROM Mail WHERE [RPID] = %d AND [TimetE] > %d", offer.recipientId, now) || !db.Fetch()) {
        return offer;
    }
    if (db.GetInteger(1) >= liveInboxLimit) {
        offer.result = MailSendResult::InboxFull;
        return offer;
    }

    const bool attached = HasAttachment(attachment);
    if (attached) {
        db.Reset();
        if (!db.Execute(
                "SELECT [Index], [Info], [Num] FROM Item WHERE [IID] = %d AND [PID] = %d "
                "AND [Prefix] = %d AND [SetGem] = %d AND [Index] BETWEEN -32768 AND 65535 AND [Index] <> 0 "
                "AND ([Info] & %d) = 0",
                attachment.itemId, senderId, attachment.prefix, attachment.version, unavailableAttachmentInfo) || !db.Fetch()) {
            return offer;
        }
        attachmentIndex = db.GetInteger(1);
        attachmentInfo = db.GetInteger(2);
        const int sourceNumber = db.GetInteger(3);
        if (attachment.index == 0 ? sourceNumber != attachment.number :
            (sourceNumber <= attachment.number || static_cast<u16>(attachmentIndex) != attachment.index)) return offer;
    }

    db.Reset();
    BindName(db, 1, sender, senderIndicator);
    BindName(db, 2, recipient, recipientIndicator);
    db.BindParam(3, SQL_PARAM_INPUT, SQL_C_BINARY, SQL_VARBINARY, maxBodyBytes, 0,
                 const_cast<char*>(body), bodyIndicator, &bodyIndicator);
    const int lifetime = attached ? (attachment.price > 0 ? payableAttachmentLifetimeSeconds : attachmentMailLifetimeSeconds)
                                  : plainMailLifetimeSeconds;
    if (!db.Execute(
            "DECLARE @created TABLE (MID int NOT NULL); "
            "INSERT INTO Mail ([TimetS], [TimetE], [Priority], [Type], [Status], [SPID], [SName], [RPID], [RName], "
            "[IID], [Ver], [Index], [Prefix], [Num], [Pay], [Msg]) OUTPUT INSERTED.[MID] INTO @created "
            "VALUES (%d, %d, %d, %d, 2, %d, ?, %d, ?, %d, %d, %d, %d, %d, %d, ?); SELECT [MID] FROM @created;",
            now, now + lifetime, priority, attached ? 1 : 0, senderId, offer.recipientId,
            StoredAttachmentId(attachment), attachment.version, StoredAttachmentIndex(attachment),
            attachment.prefix, attachment.number, attachment.price) ||
        !db.SeekRowset() || !db.Fetch()) {
        return offer;
    }
    const int mailId = db.GetInteger(1);
    if (mailId > 0 && db.CommitTransaction()) {
        offer.result = MailSendResult::Ready;
        offer.mailId = mailId;
    }
    return offer;
}

void DeletePendingMail(i32 mailId, i32 senderId, i32 recipientId, const MailSendAttachment& attachment)
{
    database::CDB db;
    const bool attached = HasAttachment(attachment);
    db.ExecuteNoData(
        "DELETE FROM Mail WHERE [MID] = %d AND [SPID] = %d AND [RPID] = %d AND [Type] = %d AND [Status] = 2 "
        "AND [IID] = %d AND [Ver] = %d AND [Index] = %d AND [Prefix] = %d AND [Num] = %d AND [Pay] = %d",
        mailId, senderId, recipientId, attached ? 1 : 0, StoredAttachmentId(attachment), attachment.version,
        StoredAttachmentIndex(attachment), attachment.prefix, attachment.number, attachment.price);
}

bool MoveAttachment(database::CDB& db, i32 senderId, const MailSendAttachment& attachment, int itemIndex, int itemInfo)
{
    if (attachment.index != 0) {
        return db.ExecuteNoData(
            "UPDATE Item SET [Num] = [Num] - %d WHERE [IID] = %d AND [PID] = %d AND [Num] > %d AND [Index] = %d "
            "AND [Prefix] = %d AND [SetGem] = %d AND [Info] = %d",
            attachment.number, attachment.itemId, senderId, attachment.number, itemIndex,
            attachment.prefix, attachment.version, itemInfo);
    }
    return db.ExecuteNoData(
        "UPDATE Item SET [PID] = 0 WHERE [IID] = %d AND [PID] = %d AND [Num] = %d AND [Index] = %d "
        "AND [Prefix] = %d AND [SetGem] = %d AND [Info] = %d",
        attachment.itemId, senderId, attachment.number, itemIndex, attachment.prefix, attachment.version, itemInfo);
}

bool PublishMail(i32 mailId, i32 senderId, i32 recipientId, const MailSendAttachment& attachment,
                 int attachmentIndex, int attachmentInfo, const MailSendWrites& writes)
{
    database::CDB db;
    if (!db.BeginTransaction()) return false;

    const auto& debit = writes.debit;
    const bool attached = HasAttachment(attachment);
    if (attached && !MoveAttachment(db, senderId, attachment, attachmentIndex, attachmentInfo)) return false;

    const int positiveIndex = debit.index;
    const int signedIndex = positiveIndex > 32767 ? positiveIndex - 65536 : positiveIndex;
    const bool charged = debit.exhaustsItem
        ? db.ExecuteNoData(
            "DELETE FROM Item WHERE [IID] = %d AND [PID] = %d AND [Index] IN (%d, %d) AND [Num] = %d",
            debit.itemId, senderId, positiveIndex, signedIndex, debit.amount)
        : db.ExecuteNoData(
            "UPDATE Item SET [Num] = [Num] - %d WHERE [IID] = %d AND [PID] = %d AND [Index] IN (%d, %d) AND [Num] > %d",
            debit.amount, debit.itemId, senderId, positiveIndex, signedIndex, debit.amount);
    if (!charged) return false;

    return db.ExecuteNoData(
        "UPDATE Mail SET [Status] = 0 WHERE [MID] = %d AND [SPID] = %d AND [RPID] = %d AND [Type] = %d AND [Status] = 2 "
        "AND [IID] = %d AND [Ver] = %d AND [Index] = %d AND [Prefix] = %d AND [Num] = %d AND [Pay] = %d",
        mailId, senderId, recipientId, attached ? 1 : 0, StoredAttachmentId(attachment), attachment.version,
        StoredAttachmentIndex(attachment), attachment.prefix, attachment.number, attachment.price) && db.CommitTransaction();
}

} // namespace

MailSendService::~MailSendService()
{
    Close();
}

MailSendOffer MailSendService::Stage(i32 senderId, u8 priority, const char* sender, const char* recipient, const char* body,
                                    const MailSendAttachment& attachment)
{
    {
        std::lock_guard<std::mutex> guard(mutex_);
        if (closed_) return {MailSendResult::InsertFailed, 0, 0};
    }
    PendingMail pending = {senderId, 0, attachment, 0, 0};
    const auto offer = InsertPendingMail(senderId, priority, sender, recipient, body, attachment,
                                         pending.itemIndex, pending.itemInfo);
    if (offer.result != MailSendResult::Ready) return offer;
    pending.recipientId = offer.recipientId;

    {
        std::lock_guard<std::mutex> guard(mutex_);
        if (!closed_) {
            try {
                if (pending_.emplace(offer.mailId, pending).second) return offer;
            } catch (const std::bad_alloc&) {
                // The unpublished row is removed below even when registration fails.
            }
        }
    }

    DeletePendingMail(offer.mailId, senderId, offer.recipientId, attachment);
    return {MailSendResult::InsertFailed, 0, offer.recipientId};
}

void MailSendService::StageDebit(i32 senderId, const MailSendDebit& debit)
{
    if (senderId <= 0 || debit.itemId <= 0 || debit.index == 0) return;

    std::lock_guard<std::mutex> guard(mutex_);
    if (closed_) return;
    const auto found = std::find_if(pending_.begin(), pending_.end(),
        [senderId, &debit](const auto& mail) {
            const auto amount = HasAttachment(mail.second.attachment) ? attachmentMailPostage : plainMailPostage;
            return mail.second.senderId == senderId && amount == debit.amount;
        });
    if (found == pending_.end()) return;
    try {
        auto& staged = writes_[senderId];
        if (staged.debit.itemId == 0) staged.debit = debit;
    } catch (const std::bad_alloc&) {
        // A settlement without a staged debit cancels the pending row.
    }
}

void MailSendService::StageSource(i32 senderId, const MailSendSourceWrite& source)
{
    std::lock_guard<std::mutex> guard(mutex_);
    if (closed_) return;
    const auto found = std::find_if(pending_.begin(), pending_.end(), [senderId, &source](const auto& mail) {
        const auto& attachment = mail.second.attachment;
        if (mail.second.senderId != senderId || attachment.itemId != source.itemId ||
            static_cast<u16>(mail.second.itemIndex) != source.index || (attachment.index != 0) != source.split) return false;
        return source.split ? source.number == -attachment.number :
            (source.number == 0 || (attachment.number == 1 && source.number == 1));
    });
    if (found == pending_.end()) return;
    try {
        auto& staged = writes_[senderId];
        if (staged.source.itemId == 0) staged.source = source;
    } catch (const std::bad_alloc&) {
        // A settlement without a staged detach cancels the pending row.
    }
}

void MailSendService::DiscardWrites(i32 senderId)
{
    std::lock_guard<std::mutex> guard(mutex_);
    writes_.erase(senderId);
}

bool MailSendService::Settle(i32 senderId, i32 mailId, i32 recipientId, const MailSendAttachment& terms, bool cancel,
                             MailSendWrites& writes)
{
    PendingMail pending = {};
    {
        std::lock_guard<std::mutex> guard(mutex_);
        // Each settlement consumes its preceding writes even if its MID is stale.
        auto staged = writes_.find(senderId);
        if (staged != writes_.end()) {
            writes = staged->second;
            writes_.erase(staged);
        }
        auto mail = pending_.find(mailId);
        if (closed_ || mail == pending_.end() || mail->second.senderId != senderId ||
            (recipientId == 0 ? !cancel : (mail->second.recipientId != recipientId ||
                                          mail->second.attachment.itemId != terms.itemId ||
                                          mail->second.attachment.index != terms.index ||
                                          mail->second.attachment.number != terms.number ||
                                          mail->second.attachment.price != terms.price))) return false;

        pending = mail->second;
        pending_.erase(mail);
    }

    const bool attached = HasAttachment(pending.attachment);
    const i32 expectedFee = attached ? attachmentMailPostage : plainMailPostage;
    const bool validSource = writes.source.itemId == pending.attachment.itemId &&
        (!attached || writes.debit.itemId != writes.source.itemId);
    if (!cancel && writes.debit.itemId > 0 && writes.debit.amount == expectedFee && validSource &&
        PublishMail(mailId, senderId, pending.recipientId, pending.attachment, pending.itemIndex, pending.itemInfo, writes)) {
        return true;
    }
    DeletePendingMail(mailId, senderId, pending.recipientId, pending.attachment);
    return false;
}

bool MailSendService::CanStageAttachment(i32 senderId)
{
    std::lock_guard<std::mutex> guard(mutex_);
    if (closed_ || senderId <= 0 || legacyAttachments_.count(senderId) != 0) return false;
    return std::none_of(pending_.begin(), pending_.end(), [senderId](const auto& mail) {
        return mail.second.senderId == senderId && HasAttachment(mail.second.attachment);
    });
}

void MailSendService::TrackLegacyAttachment(i32 senderId, i32 mailId, i32 itemId)
{
    std::lock_guard<std::mutex> guard(mutex_);
    if (closed_) return;
    try {
        legacyAttachments_.emplace(senderId, LegacyAttachment{mailId, itemId});
    } catch (const std::bad_alloc&) {
        // Scoped item writes still require a known draft for this connection.
    }
}

bool MailSendService::UsesLegacyAttachment(i32 senderId, i32 itemId)
{
    std::lock_guard<std::mutex> guard(mutex_);
    const auto found = legacyAttachments_.find(senderId);
    return !closed_ && found != legacyAttachments_.end() && (itemId == 0 || found->second.itemId == itemId);
}

bool MailSendService::RetireLegacyAttachment(i32 senderId, i32 mailId)
{
    std::lock_guard<std::mutex> guard(mutex_);
    const auto found = legacyAttachments_.find(senderId);
    if (found == legacyAttachments_.end() || found->second.mailId != mailId) return false;
    legacyAttachments_.erase(found);
    return true;
}

void MailSendService::Close()
{
    std::unordered_map<i32, PendingMail> pending;
    {
        std::lock_guard<std::mutex> guard(mutex_);
        if (closed_) return;
        closed_ = true;
        pending.swap(pending_);
        writes_.clear();
        legacyAttachments_.clear();
    }
    for (const auto& mail : pending) {
        DeletePendingMail(mail.first, mail.second.senderId, mail.second.recipientId, mail.second.attachment);
    }
}

} } // namespace dbsvrt::services
