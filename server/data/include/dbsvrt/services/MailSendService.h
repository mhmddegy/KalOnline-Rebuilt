#pragma once

#include "dbsvrt/compat/Types.h"

#include <mutex>
#include <unordered_map>

namespace dbsvrt { namespace services {

constexpr i32 plainMailPostage = 5;
constexpr i32 attachmentMailPostage = 100;
constexpr u8 mailPostageReason = 49;
constexpr u8 mailDetachReason = 50;

enum class MailSendResult : u8 { Ready = 0, InboxFull = 1, UnknownRecipient = 2, InsertFailed = 5 };

struct MailSendOffer {
    MailSendResult result;
    i32 mailId;
    i32 recipientId;
};

struct MailSendDebit {
    i32 itemId;
    u16 index;
    i32 amount;
    bool exhaustsItem;
};

struct MailSendAttachment {
    i32 itemId;
    u8 version;
    u8 prefix;
    u16 index;
    i32 number;
    i32 price;
};

struct MailSendSourceWrite {
    i32 itemId;
    u16 index;
    i32 number;
    bool split;
};

struct MailSendWrites {
    MailSendDebit debit;
    MailSendSourceWrite source;
};

class MailSendService {
public:
    ~MailSendService();

    MailSendOffer Stage(i32 senderId, u8 priority, const char* sender, const char* recipient, const char* body,
                        const MailSendAttachment& attachment);
    void StageDebit(i32 senderId, const MailSendDebit& debit);
    void StageSource(i32 senderId, const MailSendSourceWrite& source);
    void DiscardWrites(i32 senderId);
    bool Settle(i32 senderId, i32 mailId, i32 recipientId, const MailSendAttachment& terms, bool cancel, MailSendWrites& writes);

    bool CanStageAttachment(i32 senderId);
    void TrackLegacyAttachment(i32 senderId, i32 mailId, i32 itemId);
    bool UsesLegacyAttachment(i32 senderId, i32 itemId);
    bool RetireLegacyAttachment(i32 senderId, i32 mailId);
    void Close();

private:
    struct PendingMail {
        i32 senderId;
        i32 recipientId;
        MailSendAttachment attachment;
        int itemIndex;
        int itemInfo;
    };

    struct LegacyAttachment {
        i32 mailId;
        i32 itemId;
    };

    std::mutex mutex_;
    std::unordered_map<i32, PendingMail> pending_;
    std::unordered_map<i32, MailSendWrites> writes_;
    std::unordered_map<i32, LegacyAttachment> legacyAttachments_;
    bool closed_ = false;
};

} } // namespace dbsvrt::services
