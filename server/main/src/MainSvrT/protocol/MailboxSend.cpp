#include "mainsvrt/protocol/MailboxSend.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/CharacterNames.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/Mailbox.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/CharacterProfile.h"

#include <algorithm>
#include <cstring>

namespace mainsvrt {
namespace protocol {
namespace {

constexpr std::size_t sendRequestFixedSize = 33;
constexpr std::size_t attachmentFieldsSize = 16;
constexpr std::size_t clientAttachmentFieldsSize = 15;
constexpr std::size_t sendResultNameOffset = 10;

bool TakeClientString(std::uint8_t row, const std::uint8_t*& data, std::size_t& size, std::size_t limit,
                      std::string& value)
{
    const auto available = (std::min)(size, limit + 1);
    value.clear();
    for (std::size_t offset = 0; offset < available; ++offset) {
        const auto byte = CClientHandshake::DecodeByte(row, data[offset]);
        if (!byte) {
            data += offset + 1;
            size -= offset + 1;
            return true;
        }
        if (offset < limit) {
            value.push_back(static_cast<char>(byte));
        }
    }
    return false;
}

std::uint8_t* WriteMailHeader(std::uint8_t* output, std::uint16_t size, std::uint32_t key,
                              std::uint8_t mode, std::uint32_t senderId)
{
    output = WriteU16(output, size);
    *output++ = main_to_db::mailbox;
    output = WriteU32(output, key);
    *output++ = mode;
    return WriteU32(output, senderId);
}

MailSendFrame EncodeSendDraft(std::uint32_t senderId, const std::string& sender, const char* recipient,
                              std::size_t recipientSize, const MailSendDraft& draft, const MailSendAttachment& item)
{
    MailSendFrame frame{};
    const auto& body = draft.body;
    if (sender.size() > CharacterProfile::maxNameLength || recipientSize > maxCharacterLookupNameLength ||
        body.size() > maxMailSendBody) {
        return frame;
    }
    frame.size = static_cast<std::uint16_t>(sendRequestFixedSize + sender.size() + recipientSize + body.size());
    auto* output = WriteMailHeader(frame.bytes.data(), frame.size, senderId, main_to_db::mailbox_mode::send, senderId);
    *output++ = 0;
    *output++ = draft.category;
    output = std::copy_n(sender.c_str(), sender.size() + 1, output);
    output = std::copy_n(recipient, recipientSize + 1, output);
    output = WriteU32(output, item.id);
    *output++ = item.version;
    output = WriteU16(output, item.index);
    *output++ = item.prefix;
    output = WriteU32(output, item.quantity);
    output = WriteU32(output, item.payment);
    std::copy_n(body.c_str(), body.size() + 1, output);
    return frame;
}

MailSendNoticeFrame EncodeMailNameNotice(std::uint8_t opcode, std::uint8_t mode, std::uint8_t outcome,
                                          const char* name, std::size_t size)
{
    MailSendNoticeFrame frame{};
    if (size > CharacterProfile::maxNameLength) {
        return frame;
    }
    frame.size = static_cast<std::uint16_t>(6 + size);
    auto* output = WriteU16(frame.bytes.data(), frame.size);
    *output++ = opcode;
    *output++ = mode;
    *output++ = outcome;
    *std::copy_n(name, size, output) = 0;
    return frame;
}

} // namespace

bool MailSendAttachment::operator==(const MailSendAttachment& other) const
{
    return id == other.id && version == other.version && index == other.index && prefix == other.prefix &&
        quantity == other.quantity && payment == other.payment;
}

bool DecodeMailSendDraft(std::uint8_t row, const std::uint8_t*& data, std::size_t& size, MailSendDraft& draft)
{
    if (!size) {
        return false;
    }
    draft.category = CClientHandshake::DecodeByte(row, *data++);
    --size;
    return (draft.category == mailbox_category::plain || draft.category == mailbox_category::attachment) &&
        TakeClientString(row, data, size, maxMailSendBody, draft.body);
}

bool DecodeMailSendRecipient(std::uint8_t row, const std::uint8_t*& data, std::size_t& size, std::string& recipient)
{
    return TakeClientString(row, data, size, maxCharacterLookupNameLength, recipient);
}

bool DecodeMailSendAttachment(std::uint8_t row, const std::uint8_t* data, std::size_t size, MailSendAttachment& item)
{
    if (size != clientAttachmentFieldsSize) {
        return false;
    }
    item.id = CClientHandshake::DecodeDword(row, data);
    item.index = static_cast<std::uint16_t>(CClientHandshake::DecodeByte(row, data[4]) |
                                           (CClientHandshake::DecodeByte(row, data[5]) << 8));
    item.prefix = CClientHandshake::DecodeByte(row, data[6]);
    item.quantity = CClientHandshake::DecodeDword(row, data + 7);
    item.payment = CClientHandshake::DecodeDword(row, data + 11);
    return true;
}

bool DecodeMailSendResult(const std::uint8_t* data, std::size_t size, MailSendResult& result)
{
    if (!data || size < sendResultNameOffset + 1 + attachmentFieldsSize ||
        (data[4] != mailbox_category::plain && data[4] != mailbox_category::attachment)) {
        return false;
    }
    const auto* name = data + sendResultNameOffset;
    const auto bound = (std::min)(size - sendResultNameOffset - attachmentFieldsSize, maxCharacterLookupNameLength + 1);
    const auto* terminator = static_cast<const std::uint8_t*>(std::memchr(name, 0, bound));
    if (!terminator || terminator == name || static_cast<std::size_t>(data + size - terminator) != 1 + attachmentFieldsSize) {
        return false;
    }
    const auto* item = terminator + 1;
    const MailSendAttachment attachment{ReadU32(item), item[4], ReadU16(item + 5), item[7],
                                        ReadU32(item + 8), ReadU32(item + 12)};
    if (data[4] == mailbox_category::plain && !(attachment == MailSendAttachment{})) {
        return false;
    }
    const auto mailId = ReadU32(data);
    const auto recipientId = ReadU32(data + 6);
    if (data[5] == db_to_main::mailbox_send_result::ready && (!mailId || !recipientId)) {
        return false;
    }
    result = {mailId, recipientId, data[5], data[4], reinterpret_cast<const char*>(name),
              static_cast<std::size_t>(terminator - name), attachment};
    return true;
}

std::uint32_t MailPostage(std::uint8_t category)
{
    return category == mailbox_category::attachment ? attachmentMailPostage : ordinaryMailPostage;
}

MailSendFrame EncodeMailSend(std::uint32_t senderId, const std::string& sender, const std::string& recipient,
                             const MailSendDraft& draft, const MailSendAttachment& item)
{
    return EncodeSendDraft(senderId, sender, recipient.c_str(), recipient.size(), draft, item);
}

MailSendFrame EncodeMailClaimProceeds(std::uint32_t buyerId, const std::string& buyerName, const char* sellerName,
                                     std::uint32_t price, std::uint32_t detachedWalletId)
{
    if (buyerName.empty() || !sellerName || !*sellerName || !price) {
        return {};
    }
    MailSendAttachment proceeds{};
    proceeds.id = detachedWalletId;
    proceeds.index = detachedWalletId ? 0 : currencyMailItemIndex;
    proceeds.quantity = price;
    const MailSendDraft draft{{}, mailbox_category::proceeds};
    return EncodeSendDraft(buyerId, buyerName, sellerName, std::strlen(sellerName), draft, proceeds);
}

MailSendFinalizationFrame EncodeMailSendFinalization(std::uint32_t senderId, const MailSendResult& result,
                                                     std::uint8_t outcome)
{
    MailSendFinalizationFrame frame{};
    auto* output = WriteMailHeader(frame.data(), static_cast<std::uint16_t>(frame.size()), result.mailId,
                                  main_to_db::mailbox_mode::finalizeSend, senderId);
    output = WriteU32(output, result.mailId);
    *output++ = outcome;
    *output++ = result.category;
    output = WriteU32(output, result.recipientId);
    output = WriteU32(output, result.attachment.id);
    output = WriteU16(output, result.attachment.index);
    output = WriteU32(output, result.attachment.quantity);
    WriteU32(output, result.attachment.payment);
    return frame;
}

std::array<std::uint8_t, 17> EncodeMailSendCancellation(std::uint32_t senderId, std::uint32_t mailId)
{
    std::array<std::uint8_t, 17> frame;
    auto* output = WriteMailHeader(frame.data(), static_cast<std::uint16_t>(frame.size()), mailId,
                                  main_to_db::mailbox_mode::finalizeSend, senderId);
    *WriteU32(output, mailId) = main_to_db::mailbox_send_flag::senderRetired;
    return frame;
}

MailSendNoticeFrame EncodeMailSendResult(const MailSendResult& result, std::uint8_t outcome)
{
    return EncodeMailNameNotice(main_to_client::mailbox, main_to_client::mailbox_mode::sendResult,
                                outcome, result.recipientName, result.recipientNameSize);
}

MailSendNoticeFrame EncodeMailArrival(const std::string& sender)
{
    return EncodeMailNameNotice(main_to_client::messageWithValue, client_message::mailbox,
                                main_to_client::mailbox_notice::arrived, sender.data(), sender.size());
}

} // namespace protocol
} // namespace mainsvrt
