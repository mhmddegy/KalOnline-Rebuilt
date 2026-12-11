#include "dbsvrt/services/MailAttachmentService.h"

#include "dbsvrt/config/DBConfig.h"
#include "dbsvrt/database/Database.h"

#include <algorithm>
#include <cstring>
#include <ctime>
#include <mutex>
#include <new>
#include <unordered_map>
#include <unordered_set>

namespace dbsvrt { namespace services {
namespace {

struct AttachmentSnapshot {
    MailAttachmentSummary mail;
    MailAttachmentItem item;
    int status;
    i32 price;
    std::array<char, 17> seller;
    int version;
    bool redeemsProceeds;
};

struct Reservation {
    const MailAttachmentService* owner;
    i32 playerId;
    AttachmentSnapshot snapshot;
    bool inProgress;
};

std::mutex reservationMutex;
std::unordered_map<i32, Reservation> reservedMail;
std::unordered_set<i32> reservedItems;

bool CopyName(const char* name, std::array<char, 17>& output)
{
    const auto length = std::strlen(name);
    if (length == 0 || length >= output.size()) return false;
    std::memcpy(output.data(), name, length + 1);
    return true;
}

bool OwnsReservation(const MailAttachmentService* service, i32 playerId)
{
    return std::any_of(reservedMail.begin(), reservedMail.end(), [service, playerId](const auto& entry) {
        const auto& claim = entry.second;
        return claim.owner == service && claim.playerId == playerId && !claim.inProgress;
    });
}

bool SameSummary(const MailAttachmentSummary& left, const MailAttachmentSummary& right)
{
    return left.itemId == right.itemId && left.category == right.category && left.senderId == right.senderId &&
           left.index == right.index && left.prefix == right.prefix && left.number == right.number;
}

bool SameItem(const MailAttachmentItem& left, const MailAttachmentItem& right)
{
    return left.index == right.index && left.prefix == right.prefix && left.info == right.info &&
           left.number == right.number && left.extensions == right.extensions;
}

bool ReadAttachment(database::CDB& db, i32 playerId, i32 mailId, i32 itemId, bool lock,
                    AttachmentSnapshot& snapshot)
{
    const char* hint = lock ? " WITH (UPDLOCK, HOLDLOCK)" : "";
    if (!db.Execute(
            "SELECT m.[Type], m.[SPID], m.[Index], m.[Prefix], m.[Num], m.[Status], m.[Pay], m.[SName], m.[Ver], "
            "i.[Index], i.[Prefix], i.[Info], i.[Num], i.[MaxEnd], i.[CurEnd], i.[SetGem], "
            "i.[XAttack], i.[XMagic], i.[XDefense], i.[XHit], i.[XDodge], i.[Protect], i.* "
            "FROM Mail AS m%s LEFT JOIN Item AS i%s ON i.[IID] = m.[IID] AND m.[IID] > 0 "
            "WHERE m.[MID] = %d AND m.[RPID] = %d AND m.[IID] = %d AND m.[Type] IN (1, 2, 3) "
            "AND m.[Status] IN (0, 1) AND m.[TimetE] > 3 AND m.[Num] > 0 "
            "AND (m.[Pay] = 0 OR (m.[Pay] > 0 AND m.[Type] = 1 AND m.[SPID] > 0 AND m.[SPID] <> m.[RPID])) "
            "AND (m.[IID] = 0 OR (i.[PID] = 0 AND i.[Num] > 0 AND i.[Index] BETWEEN -32768 AND 65535 AND i.[Index] <> 0))",
            hint, hint, mailId, playerId, itemId) || !db.Fetch()) {
        return false;
    }

    snapshot.mail.itemId = itemId;
    snapshot.mail.category = static_cast<u8>(db.GetInteger(1));
    snapshot.mail.senderId = db.GetInteger(2);
    snapshot.mail.index = static_cast<u16>(db.GetInteger(3));
    snapshot.mail.prefix = static_cast<u8>(db.GetInteger(4));
    snapshot.mail.number = db.GetInteger(5);
    snapshot.status = db.GetInteger(6);
    snapshot.price = db.GetInteger(7);
    if (snapshot.price > 0 && !CopyName(db.GetString(8).c_str(), snapshot.seller)) return false;
    snapshot.version = db.GetInteger(9);
    const int proceedsIndex = itemId == 0 ? claimProceedsIndex : 0;
    snapshot.redeemsProceeds = snapshot.mail.category == claimProceedsCategory && snapshot.price == 0 &&
        snapshot.version == 0 && snapshot.mail.prefix == 0 && snapshot.mail.index == proceedsIndex &&
        snapshot.mail.senderId > 0 && snapshot.mail.senderId != playerId;
    if (itemId == 0) {
        return snapshot.redeemsProceeds ||
            ((snapshot.mail.category == 1 || snapshot.mail.category == 2) &&
             snapshot.mail.index != 0 && snapshot.mail.index != claimProceedsIndex);
    }

    snapshot.item.index = static_cast<u16>(db.GetInteger(10));
    snapshot.item.prefix = static_cast<u8>(db.GetInteger(11));
    snapshot.item.info = db.GetInteger(12);
    snapshot.item.number = db.GetInteger(13);
    for (std::size_t offset = 0; offset < 9; ++offset) {
        snapshot.item.extensions[offset] = static_cast<u8>(db.GetInteger(static_cast<SQLUSMALLINT>(14 + offset)));
    }
    // The final two wire bytes are Item ordinals 16/17.  Schemas call these
    // UpgrLevel/UpgrRate or Special/Scale; the original reads them by ordinal.
    snapshot.item.extensions[9] = static_cast<u8>(db.GetInteger(38));
    snapshot.item.extensions[10] = static_cast<u8>(db.GetInteger(39));
    return snapshot.item.number == snapshot.mail.number;
}

void BindName(database::CDB& db, SQLUSMALLINT slot, const std::array<char, 17>& name, SQLLEN& length)
{
    length = static_cast<SQLLEN>(std::strlen(name.data()));
    db.BindParam(slot, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, name.size() - 1, 0,
                 const_cast<char*>(name.data()), length + 1, &length);
}

bool MatchesPayment(const AttachmentSnapshot& snapshot, const MailClaimPayment& payment)
{
    const auto& wallet = payment.wallet;
    const auto& proceeds = payment.proceeds;
    if (snapshot.price == 0) return wallet.itemId == 0 && proceeds.amount == 0;
    if (wallet.itemId <= 0 || wallet.itemId == snapshot.mail.itemId || proceeds.amount != snapshot.price ||
        proceeds.seller != snapshot.seller) return false;

    return wallet.detached
        ? wallet.amount == 0 && proceeds.itemId == wallet.itemId && proceeds.index == 0
        : wallet.amount == snapshot.price && proceeds.itemId == 0 && proceeds.index == claimProceedsIndex;
}

bool VerifyParties(database::CDB& db, const Reservation& reservation, const MailClaimProceeds& proceeds)
{
    SQLLEN buyerLength = 0;
    SQLLEN sellerLength = 0;
    db.Reset();
    BindName(db, 1, proceeds.buyer, buyerLength);
    BindName(db, 2, proceeds.seller, sellerLength);
    const bool found = db.Execute(
        "SELECT 1 WHERE EXISTS (SELECT 1 FROM Player WITH (HOLDLOCK) WHERE [PID] = %d AND [Name] = ?) "
        "AND EXISTS (SELECT 1 FROM Player WITH (HOLDLOCK) WHERE [PID] = %d AND [Name] = ?)",
        reservation.playerId, reservation.snapshot.mail.senderId) && db.Fetch();
    db.Reset();
    return found;
}

bool SettlePayment(database::CDB& db, const Reservation& reservation, const MailClaimPayment& payment, int now)
{
    const auto& wallet = payment.wallet;
    const auto& proceeds = payment.proceeds;
    const i32 buyerId = reservation.playerId;
    const i32 price = reservation.snapshot.price;
    const int walletIndex = wallet.index;
    const int signedIndex = walletIndex > 32767 ? walletIndex - 65536 : walletIndex;
    const bool debited = wallet.detached
        ? db.ExecuteNoData(
            "UPDATE Item SET [PID] = 0 WHERE [IID] = %d AND [PID] = %d AND [Index] IN (%d, %d) AND [Num] = %d "
            "AND ([Info] & 16) = 0",
            wallet.itemId, buyerId, walletIndex, signedIndex, price)
        : db.ExecuteNoData(
            "UPDATE Item SET [Num] = [Num] - %d WHERE [IID] = %d AND [PID] = %d AND [Index] IN (%d, %d) AND [Num] > %d "
            "AND ([Info] & 16) = 0",
            price, wallet.itemId, buyerId, walletIndex, signedIndex, price);
    if (!debited) return false;

    SQLLEN buyerLength = 0;
    SQLLEN sellerLength = 0;
    db.Reset();
    BindName(db, 1, proceeds.buyer, buyerLength);
    BindName(db, 2, proceeds.seller, sellerLength);
    const bool inserted = db.ExecuteNoData(
        "INSERT INTO Mail ([TimetS], [TimetE], [Priority], [Type], [Status], [SPID], [SName], [RPID], [RName], "
        "[IID], [Ver], [Index], [Prefix], [Num], [Pay], [Msg]) "
        "VALUES (%d, 2147483647, 0, %d, 0, %d, ?, %d, ?, %d, 0, %d, 0, %d, 0, 0x)",
        now, claimProceedsCategory, buyerId, reservation.snapshot.mail.senderId, proceeds.itemId, proceeds.index, price);
    db.Reset();
    return inserted;
}

bool CommitClaimItems(database::CDB& db, const Reservation& reservation, const MailClaimItemWrites& writes, i32 lastItemId)
{
    using Kind = MailClaimWriteKind;
    const auto& snapshot = reservation.snapshot;
    const auto& target = writes.target;
    const auto& source = writes.source;
    const i32 playerId = reservation.playerId;
    const i32 sourceId = snapshot.mail.itemId;
    const i32 amount = snapshot.mail.number;
    const int index = sourceId == 0 ? snapshot.mail.index : snapshot.item.index;
    const int signedIndex = index > 32767 ? index - 65536 : index;
    if (!target.itemId || target.index != index || target.amount != amount) return false;
    const int mergeFlags = snapshot.redeemsProceeds ? 0 : 0x88;
    const int mergeInfo = snapshot.item.info & mergeFlags;
    const int compareVersion = !snapshot.redeemsProceeds && config::CDBConfig::s_nCountry == 2;
    const int version = snapshot.item.extensions[2];

    if (target.kind == Kind::CreditStack) {
        if (sourceId == 0 ? source.kind != Kind::None :
            (source.kind != Kind::EraseSource || source.itemId != sourceId || source.index != index ||
             source.amount != amount || source.versionedInfo != (snapshot.item.extensions[2] << 8))) return false;
        if (target.itemId == sourceId || !db.ExecuteNoData(
                "UPDATE Item SET [Num] = [Num] + %d WHERE [IID] = %d AND [PID] = %d AND [Index] IN (%d, %d) "
                "AND [Num] > 0 AND [Num] <= 2147483647 - %d AND ([Info] & 16) = 0 "
                "AND ([Info] & %d) = %d AND (%d = 0 OR [SetGem] = %d)",
                amount, target.itemId, playerId, index, signedIndex, amount, mergeFlags, mergeInfo, compareVersion, version)) {
            return false;
        }
        return sourceId == 0 || db.ExecuteNoData(
            "DELETE FROM Item WHERE [IID] = %d AND [PID] = 0 AND [Num] = %d", sourceId, amount);
    }

    if (source.kind != Kind::None) return false;
    if (target.kind == Kind::CreateItem && sourceId == 0) {
        const i64 distance = static_cast<i64>(target.itemId) - lastItemId;
        if (distance < -1000 || distance > 1000) return false;
        return db.ExecuteNoData(
            "INSERT INTO Item ([PID], [IID], [Index], [Prefix], [Info], [Num], [MaxEnd], [CurEnd], [SetGem]) "
            "SELECT %d, %d, %d, 0, 0, %d, 0, 0, 0 WHERE NOT EXISTS "
            "(SELECT 1 FROM Item WITH (UPDLOCK, HOLDLOCK) WHERE [PID] = %d AND [Index] IN (%d, %d) AND ([Info] & 16) = 0 "
            "AND ([Info] & %d) = %d AND (%d = 0 OR [SetGem] = %d))",
            playerId, target.itemId, index, amount, playerId, index, signedIndex, mergeFlags, mergeInfo, compareVersion, version);
    }

    return target.kind == Kind::TransferItem && sourceId != 0 && target.itemId == sourceId && db.ExecuteNoData(
        "UPDATE Item SET [PID] = %d WHERE [IID] = %d AND [PID] = 0 AND [Num] = %d "
        "AND NOT EXISTS (SELECT 1 FROM Item WITH (UPDLOCK, HOLDLOCK) "
        "WHERE %d = 1 AND [PID] = %d AND [Index] IN (%d, %d) AND ([Info] & 16) = 0)",
        playerId, sourceId, amount, static_cast<int>(snapshot.redeemsProceeds), playerId, index, signedIndex);
}

bool PersistAttachment(i32 mailId, const Reservation& reservation, bool abort, i32 lastItemId,
                       const MailClaimSettlement& settlement)
{
    const i32 playerId = reservation.playerId;
    const i32 itemId = reservation.snapshot.mail.itemId;
    database::CDB db;
    AttachmentSnapshot current = {};
    if (!db.BeginTransaction() || !ReadAttachment(db, playerId, mailId, itemId, true, current) ||
        !SameSummary(current.mail, reservation.snapshot.mail) || !SameItem(current.item, reservation.snapshot.item) ||
        current.price != reservation.snapshot.price || current.seller != reservation.snapshot.seller ||
        current.version != reservation.snapshot.version ||
        current.redeemsProceeds != reservation.snapshot.redeemsProceeds) {
        return false;
    }

    db.Reset();
    if (abort) {
        return (current.status == 1 || db.ExecuteNoData(
            "UPDATE Mail SET [Status] = 1 WHERE [MID] = %d AND [RPID] = %d AND [IID] = %d AND [Status] = 0",
            mailId, playerId, itemId)) && db.CommitTransaction();
    }

    const auto& payment = settlement.payment;
    if (!MatchesPayment(current, payment)) return false;
    const int now = static_cast<int>(std::time(nullptr));
    if (current.price > 0 && !VerifyParties(db, reservation, payment.proceeds)) return false;
    using Kind = MailClaimWriteKind;
    if (current.redeemsProceeds || !itemId || current.item.number > 1 || settlement.itemWrites.target.kind != Kind::None) {
        if (!CommitClaimItems(db, reservation, settlement.itemWrites, lastItemId)) return false;
    } else {
        if (settlement.itemWrites.source.kind != Kind::None) return false;
        if (!db.ExecuteNoData("UPDATE Item SET [PID] = %d WHERE [IID] = %d AND [PID] = 0", playerId, itemId)) return false;
    }
    if (current.price > 0 && !SettlePayment(db, reservation, payment, now)) return false;

    return db.ExecuteNoData(
        "UPDATE Mail SET [Type] = 0, [Status] = 1, [TimetE] = %d, [IID] = 0, [Index] = 0, "
        "[Prefix] = 0, [Num] = 0, [Pay] = 0 WHERE [MID] = %d AND [RPID] = %d AND [IID] = %d "
        "AND [Status] IN (0, 1) AND [Pay] = %d",
        now + 86400, mailId, playerId, itemId, current.price) && db.CommitTransaction();
}

} // namespace

MailAttachmentService::~MailAttachmentService()
{
    Close();
}

MailAttachmentResult MailAttachmentService::Reserve(i32 playerId, i32 mailId, i32 itemId, MailAttachmentItem& item)
{
    if (playerId <= 0 || mailId <= 0 || itemId < 0) return MailAttachmentResult::Missing;

    AttachmentSnapshot snapshot = {};
    snapshot.mail.itemId = itemId;
    bool ownsReservation = false;
    {
        std::lock_guard<std::mutex> guard(reservationMutex);
        if (closed_) return MailAttachmentResult::Missing;
        if (reservedMail.count(mailId) == 0 && reservedItems.count(itemId) == 0) {
            try {
                if (itemId != 0) reservedItems.insert(itemId);
                reservedMail.emplace(mailId, Reservation{this, playerId, snapshot, true});
            } catch (const std::bad_alloc&) {
                reservedItems.erase(itemId);
                return MailAttachmentResult::Missing;
            }
            ownsReservation = true;
        }
    }

    database::CDB db;
    const bool found = ReadAttachment(db, playerId, mailId, itemId, false, snapshot);
    if (!ownsReservation) return found ? MailAttachmentResult::Busy : MailAttachmentResult::Missing;

    std::lock_guard<std::mutex> guard(reservationMutex);
    auto pending = reservedMail.find(mailId);
    if (!found || closed_) {
        reservedItems.erase(itemId);
        reservedMail.erase(pending);
        return MailAttachmentResult::Missing;
    }
    pending->second.snapshot = snapshot;
    pending->second.inProgress = false;
    item = snapshot.item;
    return MailAttachmentResult::Ready;
}

void MailAttachmentService::StageWallet(i32 playerId, const MailClaimWallet& wallet)
{
    std::lock_guard<std::mutex> guard(reservationMutex);
    if (closed_ || !OwnsReservation(this, playerId)) return;
    try {
        auto& staged = payments_[playerId];
        if (staged.wallet.itemId == 0) staged.wallet = wallet;
    } catch (const std::bad_alloc&) {
        // A finalization without the payment cannot commit.
    }
}

void MailAttachmentService::StageProceeds(i32 playerId, const char* buyer, const char* seller, i32 itemId, u16 index, i32 amount)
{
    MailClaimProceeds proceeds = {itemId, index, amount, {}, {}};
    if (!CopyName(buyer, proceeds.buyer) || !CopyName(seller, proceeds.seller)) return;

    std::lock_guard<std::mutex> guard(reservationMutex);
    if (closed_ || !OwnsReservation(this, playerId)) return;
    try {
        auto& staged = payments_[playerId];
        if (staged.proceeds.amount == 0) staged.proceeds = proceeds;
    } catch (const std::bad_alloc&) {
        // A finalization without the proceeds cannot commit.
    }
}

void MailAttachmentService::StageItemWrite(i32 playerId, const MailClaimWrite& write)
{
    using Kind = MailClaimWriteKind;
    std::lock_guard<std::mutex> guard(reservationMutex);
    if (closed_) return;
    const auto matches = [this, playerId, &write](const auto& entry) {
        const auto& claim = entry.second;
        if (claim.owner != this || claim.playerId != playerId || claim.inProgress) return false;
        const auto& summary = claim.snapshot.mail;
        const auto index = summary.itemId == 0 ? summary.index : claim.snapshot.item.index;
        if (write.index != index || write.amount != summary.number) return false;
        if (write.kind == Kind::EraseSource || write.kind == Kind::TransferItem) return summary.itemId == write.itemId;
        if (write.kind == Kind::CreateItem) return summary.itemId == 0;
        return true;
    };
    if (std::none_of(reservedMail.begin(), reservedMail.end(), matches)) return;
    try {
        auto& staged = itemWrites_[playerId];
        auto& slot = write.kind == Kind::EraseSource ? staged.source : staged.target;
        if (slot.kind == Kind::None) slot = write;
    } catch (const std::bad_alloc&) {
        // A stack claim without its item writes cannot commit.
    }
}

void MailAttachmentService::DiscardWrites(i32 playerId)
{
    std::lock_guard<std::mutex> guard(reservationMutex);
    payments_.erase(playerId);
    itemWrites_.erase(playerId);
}

bool MailAttachmentService::Finish(i32 playerId, i32 mailId, bool abort, const MailAttachmentSummary* summary,
                                   i32 lastItemId, MailClaimSettlement& settlement)
{
    Reservation reservation = {};
    {
        std::lock_guard<std::mutex> guard(reservationMutex);
        // Each finalization consumes the preceding payment for this buyer and connection.
        auto payment = payments_.find(playerId);
        if (payment != payments_.end()) {
            settlement.payment = payment->second;
            payments_.erase(payment);
        }
        auto writes = itemWrites_.find(playerId);
        if (writes != itemWrites_.end()) {
            settlement.itemWrites = writes->second;
            itemWrites_.erase(writes);
        }
        auto pending = reservedMail.find(mailId);
        if (pending == reservedMail.end() || closed_ || pending->second.owner != this ||
            pending->second.playerId != playerId || pending->second.inProgress) return false;
        if (summary != nullptr ? !SameSummary(*summary, pending->second.snapshot.mail) : !abort) return false;
        pending->second.inProgress = true;
        reservation = pending->second;
    }

    const bool persisted = PersistAttachment(mailId, reservation, abort, lastItemId, settlement);
    {
        std::lock_guard<std::mutex> guard(reservationMutex);
        reservedItems.erase(reservation.snapshot.mail.itemId);
        reservedMail.erase(mailId);
    }
    settlement.item = reservation.snapshot.item;
    settlement.price = reservation.snapshot.price;
    return persisted && !abort;
}

void MailAttachmentService::Close()
{
    std::lock_guard<std::mutex> guard(reservationMutex);
    if (closed_) return;
    closed_ = true;
    payments_.clear();
    itemWrites_.clear();
    for (auto pending = reservedMail.begin(); pending != reservedMail.end();) {
        if (pending->second.owner == this && !pending->second.inProgress) {
            reservedItems.erase(pending->second.snapshot.mail.itemId);
            pending = reservedMail.erase(pending);
        } else {
            ++pending;
        }
    }
}

} } // namespace dbsvrt::services
