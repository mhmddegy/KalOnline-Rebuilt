#pragma once

#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/CharacterNames.h"
#include "mainsvrt/protocol/MailboxSend.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt {
namespace protocol {

namespace client_to_main {
namespace mailbox_mode {
constexpr std::uint8_t send = 0;
constexpr std::uint8_t list = 2;
constexpr std::uint8_t readBody = 6;
constexpr std::uint8_t returnToSender = 8;
constexpr std::uint8_t deleteMail = 9;
constexpr std::uint8_t claim = 10;
}
}

namespace main_to_db {
namespace mailbox_mode {
constexpr std::uint8_t send = 0;
constexpr std::uint8_t finalizeSend = 1;
constexpr std::uint8_t list = 2;
constexpr std::uint8_t returnToSender = 3;
constexpr std::uint8_t readBody = 4;
constexpr std::uint8_t deleteMail = 6;
constexpr std::uint8_t reserveClaim = 7;
constexpr std::uint8_t finalizeClaim = 8;
}
}

namespace db_to_main {
namespace mailbox_mode {
constexpr std::uint8_t sendResult = 1;
constexpr std::uint8_t list = 3;
constexpr std::uint8_t readFailure = 5;
constexpr std::uint8_t body = 7;
constexpr std::uint8_t reservedClaim = 11;
}
namespace mailbox_read_status {
constexpr std::uint8_t denied = 1;
}
}

namespace main_to_client {
namespace mailbox_mode {
constexpr std::uint8_t sendResult = 0;
constexpr std::uint8_t list = 1;
constexpr std::uint8_t body = 2;
constexpr std::uint8_t claimed = 3;
}
namespace mailbox_notice {
constexpr std::uint8_t arrived = 0;
constexpr std::uint8_t returned = 1;
constexpr std::uint8_t deleted = 2;
constexpr std::uint8_t attachmentPending = 3;
constexpr std::uint8_t readDenied = 4;
constexpr std::uint8_t readNotFound = 5;
constexpr std::uint8_t insufficientFunds = 6;
constexpr std::uint8_t inventoryFull = 8;
}
}

constexpr std::uint8_t maxMailboxListCount = 50;

namespace mailbox_category {
constexpr std::uint8_t plain = 0;
constexpr std::uint8_t attachment = 1;
constexpr std::uint8_t returned = 2;
constexpr std::uint8_t proceeds = 3;
}

using MailboxListRequestFrame = std::array<std::uint8_t, 12>;
using MailboxBodyRequestFrame = std::array<std::uint8_t, 21>;
using MailboxMutationRequestFrame = std::array<std::uint8_t, 16>;
using MailboxNoticeFrame = std::array<std::uint8_t, 9>;

struct MailboxReference {
    std::uint32_t mailId;
    std::uint32_t attachmentId;
    std::uint8_t category;
    std::uint8_t status;
    std::uint32_t senderId;
    std::uint16_t attachmentIndex;
    std::uint8_t attachmentPrefix;
    std::uint32_t attachmentQuantity;
    std::uint32_t price;
    bool awaitingClaimReadback = false;
    std::array<char, maxCharacterLookupNameLength + 1> senderName{};
    std::uint8_t attachmentVersion = 0;

    void MarkClaimed();
};

enum class MailboxMutation : std::uint8_t {
    ReturnToSender = main_to_db::mailbox_mode::returnToSender,
    Delete = main_to_db::mailbox_mode::deleteMail
};

MailboxListRequestFrame EncodeMailboxListRequest(std::uint32_t characterId);
MailboxBodyRequestFrame EncodeMailboxBodyRequest(std::uint32_t characterId, const MailboxReference& mail);
MailboxMutationRequestFrame EncodeMailboxMutationRequest(std::uint32_t characterId, std::uint32_t mailId,
                                                        MailboxMutation action);
MailboxNoticeFrame EncodeMailboxNotice(std::uint8_t status, std::uint32_t mailId);

using MailboxClaimRequestFrame = std::array<std::uint8_t, 20>;
using MailboxClaimShortAbortFrame = std::array<std::uint8_t, 17>;
using MailboxClaimFinalizeFrame = std::array<std::uint8_t, 33>;
struct MailboxClaimCommitFrames {
    std::array<std::uint8_t, ItemQuantityUpdateFrame{}.size() + ItemDeletionFrame{}.size() +
                             ItemOwnerChangeFrame{}.size() + MailSendFrame{}.bytes.size() +
                             MailboxClaimFinalizeFrame{}.size()> bytes;
    std::uint16_t size;
};

MailboxClaimRequestFrame EncodeMailboxClaimRequest(std::uint32_t characterId, const MailboxReference& mail);
MailboxClaimShortAbortFrame EncodeMailboxClaimAbort(std::uint32_t characterId, std::uint32_t mailId);
MailboxClaimFinalizeFrame EncodeMailboxClaimFinalization(std::uint32_t characterId, const MailboxReference& mail,
                                                        bool aborted);
MailboxClaimCommitFrames EncodeMailboxClaimCommit(std::uint32_t characterId, const std::string& characterName,
                                                const MailboxReference& mail, const InventoryItem& item,
                                                const InventoryItem* wallet, const InventoryItem* mergeTarget = nullptr);
std::array<std::uint8_t, 10> EncodeMailboxClaimed(const MailboxReference& mail);
bool DecodeMailboxClaimItem(const std::uint8_t* data, std::size_t size, std::uint32_t attachmentId,
                           PersistedItemRow& item);
bool IsGeneratedMailboxAttachment(const MailboxReference& mail);
bool DecodeMailboxGeneralClaim(const MailboxReference& mail, const std::uint8_t* data, std::size_t size,
                               const CItemDefinitions& definitions, int country, InventoryItem& item);

enum class MailboxListError { None, Malformed, AttachmentId };

struct MailboxListResult {
    std::uint16_t size;
    MailboxListError error;
    std::uint32_t mailId;
    std::vector<MailboxReference> entries;
};

MailboxListResult EncodeMailboxList(const std::uint8_t* records, std::size_t size, std::uint8_t count,
                                    std::uint32_t lastItemId, std::uint8_t* packet, std::size_t capacity);

struct MailboxBody {
    MailboxReference mail;
    // Both views borrow from the DB frame. A plain message has no attachment metadata.
    const std::uint8_t* bytes;
    std::uint16_t size;
    const std::uint8_t* attachmentMetadata;
};

bool DecodeMailboxBody(const std::uint8_t* data, std::size_t size, MailboxBody& body);
std::uint16_t EncodeMailboxBody(const MailboxBody& body, std::uint8_t* packet, std::size_t capacity);

} // namespace protocol
} // namespace mainsvrt
