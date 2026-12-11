#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace mainsvrt {
namespace protocol {

constexpr std::uint32_t ordinaryMailPostage = 5;
constexpr std::uint32_t attachmentMailPostage = 100;
constexpr std::uint16_t currencyMailItemIndex = 31;
constexpr std::size_t maxMailSendBody = 512;

namespace db_to_main {
namespace mailbox_send_result {
constexpr std::uint8_t ready = 0;
}
}

namespace main_to_db {
namespace mailbox_send_flag {
constexpr std::uint8_t publish = 0;
constexpr std::uint8_t senderRetired = 6;
}
}

namespace main_to_client {
namespace mailbox_send_result {
constexpr std::uint8_t sent = 0;
constexpr std::uint8_t insufficientFunds = 3;
constexpr std::uint8_t unavailableItem = 4;
constexpr std::uint8_t storageError = 5;
}
}

struct MailSendDraft {
    std::string body;
    std::uint8_t category;
};

struct MailSendAttachment {
    std::uint32_t id = 0;
    std::uint8_t version = 0;
    std::uint16_t index = 0;
    std::uint8_t prefix = 0;
    std::uint32_t quantity = 0;
    std::uint32_t payment = 0;

    bool operator==(const MailSendAttachment& other) const;
};

bool DecodeMailSendDraft(std::uint8_t row, const std::uint8_t*& data, std::size_t& size, MailSendDraft& draft);
bool DecodeMailSendRecipient(std::uint8_t row, const std::uint8_t*& data, std::size_t& size, std::string& recipient);
bool DecodeMailSendAttachment(std::uint8_t row, const std::uint8_t* data, std::size_t size, MailSendAttachment& item);

struct MailSendResult {
    std::uint32_t mailId;
    std::uint32_t recipientId;
    std::uint8_t outcome;
    std::uint8_t category;
    const char* recipientName;
    std::size_t recipientNameSize;
    MailSendAttachment attachment;
};

bool DecodeMailSendResult(const std::uint8_t* data, std::size_t size, MailSendResult& result);
std::uint32_t MailPostage(std::uint8_t category);

struct MailSendFrame {
    std::array<std::uint8_t, 33 + 24 + 16 + maxMailSendBody> bytes;
    std::uint16_t size;
};

MailSendFrame EncodeMailSend(std::uint32_t senderId, const std::string& sender, const std::string& recipient,
                             const MailSendDraft& draft, const MailSendAttachment& item);
MailSendFrame EncodeMailClaimProceeds(std::uint32_t buyerId, const std::string& buyerName, const char* sellerName,
                                     std::uint32_t price, std::uint32_t detachedWalletId);
using MailSendFinalizationFrame = std::array<std::uint8_t, 36>;
MailSendFinalizationFrame EncodeMailSendFinalization(std::uint32_t senderId, const MailSendResult& result,
                                                    std::uint8_t outcome);
std::array<std::uint8_t, 17> EncodeMailSendCancellation(std::uint32_t senderId, std::uint32_t mailId);

struct MailSendNoticeFrame {
    std::array<std::uint8_t, 6 + 24> bytes;
    std::uint16_t size;
};

MailSendNoticeFrame EncodeMailSendResult(const MailSendResult& result, std::uint8_t outcome);
MailSendNoticeFrame EncodeMailArrival(const std::string& sender);

} // namespace protocol
} // namespace mainsvrt
