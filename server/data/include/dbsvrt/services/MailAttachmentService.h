#pragma once

#include "dbsvrt/compat/Types.h"

#include <array>
#include <unordered_map>

namespace dbsvrt { namespace services {

struct MailAttachmentSummary {
    i32 itemId;
    u8 category;
    i32 senderId;
    u16 index;
    u8 prefix;
    i32 number;
};

struct MailAttachmentItem {
    u16 index;
    u8 prefix;
    i32 info;
    i32 number;
    std::array<u8, 11> extensions;
};

constexpr i32 claimProceedsIndex = 31;
constexpr u8 claimProceedsCategory = 3;

struct MailClaimWallet {
    i32 itemId;
    u16 index;
    i32 amount;
    bool detached;
};

struct MailClaimProceeds {
    i32 itemId;
    u16 index;
    i32 amount;
    std::array<char, 17> buyer;
    std::array<char, 17> seller;
};

struct MailClaimPayment {
    MailClaimWallet wallet;
    MailClaimProceeds proceeds;
};

enum class MailClaimWriteKind { None, CreditStack, EraseSource, CreateItem, TransferItem };

struct MailClaimWrite {
    MailClaimWriteKind kind;
    i32 itemId;
    u16 index;
    i32 amount;
    i32 versionedInfo;
};

struct MailClaimItemWrites {
    MailClaimWrite target;
    MailClaimWrite source;
};

struct MailClaimSettlement {
    MailAttachmentItem item;
    MailClaimPayment payment;
    MailClaimItemWrites itemWrites;
    i32 price;
};

enum class MailAttachmentResult : u8 { Ready = 0, Missing = 2, Busy = 3 };

class MailAttachmentService {
public:
    MailAttachmentService() = default;
    ~MailAttachmentService();
    MailAttachmentService(const MailAttachmentService&) = delete;
    MailAttachmentService& operator=(const MailAttachmentService&) = delete;

    MailAttachmentResult Reserve(i32 playerId, i32 mailId, i32 itemId, MailAttachmentItem& item);
    void StageWallet(i32 playerId, const MailClaimWallet& wallet);
    void StageProceeds(i32 playerId, const char* buyer, const char* seller, i32 itemId, u16 index, i32 amount);
    void StageItemWrite(i32 playerId, const MailClaimWrite& write);
    void DiscardWrites(i32 playerId);
    bool Finish(i32 playerId, i32 mailId, bool abort, const MailAttachmentSummary* summary,
                i32 lastItemId, MailClaimSettlement& settlement);
    void Close();

private:
    std::unordered_map<i32, MailClaimPayment> payments_;
    std::unordered_map<i32, MailClaimItemWrites> itemWrites_;
    bool closed_ = false;
};

} } // namespace dbsvrt::services
