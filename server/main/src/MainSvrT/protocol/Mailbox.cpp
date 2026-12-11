#include "mainsvrt/protocol/Mailbox.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <new>

namespace mainsvrt {
namespace protocol {
namespace {

constexpr std::size_t mailboxListHeaderSize = 5;
constexpr std::size_t senderPrefixSize = 11;
constexpr std::size_t recipientPrefixSize = 4;
constexpr std::size_t categoryOffset = 5;
constexpr std::size_t statusOffset = 6;
constexpr std::size_t senderIdOffset = 7;
constexpr std::size_t attachmentIdOffset = 8;
constexpr std::size_t attachmentVersionOffset = 12;
constexpr std::size_t attachmentIndexOffset = 13;
constexpr std::size_t attachmentPrefixOffset = 15;
constexpr std::size_t attachmentQuantityOffset = 16;
constexpr std::size_t payableAmountOffset = 20;
constexpr std::size_t recordTailSize = 24;
constexpr std::size_t minimumRecordSize = senderPrefixSize + recipientPrefixSize + 2 + recordTailSize;
constexpr std::size_t maxRecordCount = (std::numeric_limits<std::uint8_t>::max)();
constexpr std::size_t maxFrameSize = (std::numeric_limits<std::uint16_t>::max)();
constexpr std::uint32_t attachmentIdMargin = 100;
constexpr std::uint32_t signBit = 0x80000000u;
constexpr auto maxClaimQuantity = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());
constexpr std::size_t claimOfferHeaderSize = 8;

constexpr std::size_t mailboxBodyPrefixSize = 11;
constexpr std::size_t mailboxBodyAttachmentOffset = 5;
constexpr std::size_t mailboxBodyLengthOffset = 9;
constexpr std::size_t mailboxBodyClientHeaderSize = 4;
constexpr std::uint16_t maxMailboxBodySize = 512;
constexpr std::size_t attachmentMetadataSize = 22;

std::uint8_t* WriteMailboxClaimHeader(std::uint8_t* output, std::uint16_t size, std::uint8_t mode,
                                     std::uint32_t characterId, std::uint32_t mailId)
{
    output = WriteU16(output, size);
    *output++ = main_to_db::mailbox;
    output = WriteU32(output, mailId);
    *output++ = mode;
    output = WriteU32(output, characterId);
    return WriteU32(output, mailId);
}

void WriteMailboxClaimFinalization(std::uint8_t* output, std::uint32_t characterId, const MailboxReference& mail,
                                   bool aborted)
{
    output = WriteMailboxClaimHeader(output, static_cast<std::uint16_t>(MailboxClaimFinalizeFrame{}.size()),
                                     main_to_db::mailbox_mode::finalizeClaim, characterId, mail.mailId);
    *output++ = aborted ? 1 : 0;
    *output++ = mail.category;
    output = WriteU32(output, mail.senderId);
    output = WriteU32(output, mail.attachmentId);
    output = WriteU16(output, mail.attachmentIndex);
    *output++ = mail.attachmentPrefix;
    WriteU32(output, mail.attachmentQuantity);
}

bool SkipName(const std::uint8_t*& cursor, std::size_t& remaining, std::size_t prefixSize)
{
    if (remaining <= prefixSize) {
        return false;
    }
    const auto* name = cursor + prefixSize;
    const auto* terminator = static_cast<const std::uint8_t*>(std::memchr(name, 0, remaining - prefixSize));
    if (!terminator) {
        return false;
    }
    const auto* next = terminator + 1;
    remaining -= static_cast<std::size_t>(next - cursor);
    cursor = next;
    return true;
}

} // namespace

void MailboxReference::MarkClaimed()
{
    category = mailbox_category::plain;
    attachmentId = 0;
    attachmentIndex = 0;
    attachmentPrefix = 0;
    attachmentQuantity = 0;
    price = 0;
    awaitingClaimReadback = true;
}

MailboxListRequestFrame EncodeMailboxListRequest(std::uint32_t characterId)
{
    MailboxListRequestFrame frame{12, 0, main_to_db::mailbox};
    auto* output = WriteU32(frame.data() + 3, characterId);
    *output++ = main_to_db::mailbox_mode::list;
    WriteU32(output, characterId);
    return frame;
}

MailboxBodyRequestFrame EncodeMailboxBodyRequest(std::uint32_t characterId, const MailboxReference& mail)
{
    MailboxBodyRequestFrame frame{21, 0, main_to_db::mailbox};
    auto* output = WriteU32(frame.data() + 3, mail.mailId);
    *output++ = main_to_db::mailbox_mode::readBody;
    output = WriteU32(output, characterId);
    output = WriteU32(output, mail.mailId);
    *output++ = mail.category;
    WriteU32(output, mail.attachmentId);
    return frame;
}

MailboxMutationRequestFrame EncodeMailboxMutationRequest(std::uint32_t characterId, std::uint32_t mailId,
                                                        MailboxMutation action)
{
    MailboxMutationRequestFrame frame{16, 0, main_to_db::mailbox};
    auto* output = WriteU32(frame.data() + 3, mailId);
    *output++ = static_cast<std::uint8_t>(action);
    output = WriteU32(output, characterId);
    WriteU32(output, mailId);
    return frame;
}

MailboxNoticeFrame EncodeMailboxNotice(std::uint8_t status, std::uint32_t mailId)
{
    MailboxNoticeFrame frame{9, 0, main_to_client::messageWithValue, client_message::mailbox, status};
    WriteU32(frame.data() + 5, mailId);
    return frame;
}

MailboxClaimRequestFrame EncodeMailboxClaimRequest(std::uint32_t characterId, const MailboxReference& mail)
{
    MailboxClaimRequestFrame frame;
    auto* output = WriteMailboxClaimHeader(frame.data(), static_cast<std::uint16_t>(frame.size()),
                                          main_to_db::mailbox_mode::reserveClaim, characterId, mail.mailId);
    WriteU32(output, mail.attachmentId);
    return frame;
}

MailboxClaimShortAbortFrame EncodeMailboxClaimAbort(std::uint32_t characterId, std::uint32_t mailId)
{
    MailboxClaimShortAbortFrame frame;
    auto* output = WriteMailboxClaimHeader(frame.data(), static_cast<std::uint16_t>(frame.size()),
                                          main_to_db::mailbox_mode::finalizeClaim, characterId, mailId);
    *output = 1;
    return frame;
}

MailboxClaimFinalizeFrame EncodeMailboxClaimFinalization(std::uint32_t characterId, const MailboxReference& mail,
                                                        bool aborted)
{
    MailboxClaimFinalizeFrame frame;
    WriteMailboxClaimFinalization(frame.data(), characterId, mail, aborted);
    return frame;
}

MailboxClaimCommitFrames EncodeMailboxClaimCommit(std::uint32_t characterId, const std::string& characterName,
                                                 const MailboxReference& mail, const InventoryItem& item,
                                                 const InventoryItem* wallet, const InventoryItem* mergeTarget)
{
    if ((mail.price != 0) != (wallet != nullptr) || !item.quantity || item.quantity > maxClaimQuantity ||
        item.quantity != mail.attachmentQuantity || (mail.attachmentId && item.id != mail.attachmentId)) {
        return {};
    }
    MailboxClaimCommitFrames frames;
    auto* output = frames.bytes.data();
    if (mergeTarget) {
        if (!mergeTarget->id || mergeTarget->id == item.id || item.id != mail.attachmentId ||
            mergeTarget->quantity > maxClaimQuantity - item.quantity) {
            return {};
        }
        const auto credit = EncodeItemQuantityUpdate(characterId, *mergeTarget, static_cast<std::int32_t>(item.quantity),
                                                     item_reason::claimMail);
        output = std::copy(credit.begin(), credit.end(), output);
        if (item.id) {
            const auto erase = EncodeItemDeletion(characterId, item, item_reason::claimMail,
                                                 std::uint32_t{item.version} << 8);
            output = std::copy(erase.begin(), erase.end(), output);
        }
    } else if (!item.id || item.id > maxClaimQuantity) {
        return {};
    } else if (mail.attachmentId) {
        const auto ownership = EncodeItemOwnerChange(characterId, characterId, item, item_reason::claimMail);
        output = std::copy(ownership.begin(), ownership.end(), output);
    } else {
        const auto created = EncodeItemInsertion(characterId, item, item_reason::claimMail);
        output = std::copy(created.begin(), created.end(), output);
    }
    if (wallet) {
        const auto payment = EncodeMailboxClaimPayment(characterId, *wallet, mail.price);
        const auto detachedWalletId = wallet->quantity == mail.price ? wallet->id : 0;
        const auto proceeds = EncodeMailClaimProceeds(characterId, characterName, mail.senderName.data(),
                                                      mail.price, detachedWalletId);
        if (!payment.size || !proceeds.size) {
            return {};
        }
        output = std::copy_n(payment.bytes.begin(), payment.size, output);
        output = std::copy_n(proceeds.bytes.begin(), proceeds.size, output);
    }
    WriteMailboxClaimFinalization(output, characterId, mail, false);
    frames.size = static_cast<std::uint16_t>(output - frames.bytes.data() + MailboxClaimFinalizeFrame{}.size());
    return frames;
}

std::array<std::uint8_t, 10> EncodeMailboxClaimed(const MailboxReference& mail)
{
    std::array<std::uint8_t, 10> frame{10, 0, main_to_client::mailbox, main_to_client::mailbox_mode::claimed};
    auto* output = WriteU32(frame.data() + 4, mail.mailId);
    *output++ = 0;
    *output = mail.status;
    return frame;
}

bool DecodeMailboxClaimItem(const std::uint8_t* data, std::size_t size, std::uint32_t attachmentId,
                            PersistedItemRow& item)
{
    if (!data || size != claimOfferHeaderSize + item.size() || ReadU32(data + 4) != attachmentId ||
        ReadU32(data + claimOfferHeaderSize + sizeof(std::uint16_t)) != attachmentId) {
        return false;
    }
    std::copy_n(data + claimOfferHeaderSize, item.size(), item.begin());
    return true;
}

bool IsGeneratedMailboxAttachment(const MailboxReference& mail)
{
    return !mail.attachmentId && mail.attachmentIndex &&
        (mail.category == mailbox_category::attachment || mail.category == mailbox_category::returned);
}

bool DecodeMailboxGeneralClaim(const MailboxReference& mail, const std::uint8_t* data, std::size_t size,
                               const CItemDefinitions& definitions, int country, InventoryItem& item)
{
    if (IsGeneratedMailboxAttachment(mail)) {
        return data && size == claimOfferHeaderSize && ReadU32(data) == mail.mailId && !ReadU32(data + 4) &&
            MakeGeneratedGeneralStack(mail.attachmentIndex, mail.attachmentQuantity, definitions, country, item);
    }
    PersistedItemRow row;
    return DecodeMailboxClaimItem(data, size, mail.attachmentId, row) &&
        DecodeClaimedGeneralItem(row, definitions, country, item) && item.quantity == mail.attachmentQuantity;
}

MailboxListResult EncodeMailboxList(const std::uint8_t* records, std::size_t size, std::uint8_t count,
                                    std::uint32_t lastItemId, std::uint8_t* packet, std::size_t capacity)
{
    const MailboxListResult malformed{0, MailboxListError::Malformed, 0, {}};
    if (!count) {
        return size ? malformed : MailboxListResult{0, MailboxListError::None, 0, {}};
    }
    if (!records || !packet || size < minimumRecordSize * count || size - count > maxFrameSize - mailboxListHeaderSize) {
        return malformed;
    }

    // Bias by the sign bit to compare the original signed 32-bit values, including a wrapped limit.
    const auto attachmentLimit = (lastItemId + attachmentIdMargin) ^ signBit;
    MailboxListResult result{0, MailboxListError::None, 0, {}};
    std::array<const std::uint8_t*, maxRecordCount> versions{};
    std::array<MailboxReference, maxRecordCount> references{};
    const auto* cursor = records;
    auto remaining = size;
    for (std::size_t i = 0; i < count; ++i) {
        const auto* row = cursor;
        if (!SkipName(cursor, remaining, senderPrefixSize)) {
            return malformed;
        }
        const auto* senderName = row + senderPrefixSize;
        const auto senderLength = static_cast<std::size_t>(cursor - senderName - 1);
        if (!SkipName(cursor, remaining, recipientPrefixSize) || remaining < recordTailSize) {
            return malformed;
        }
        auto& reference = references[i];
        reference = {ReadU32(row), ReadU32(cursor + attachmentIdOffset), row[categoryOffset], row[statusOffset],
                     ReadU32(row + senderIdOffset), ReadU16(cursor + attachmentIndexOffset), cursor[attachmentPrefixOffset],
                     ReadU32(cursor + attachmentQuantityOffset), ReadU32(cursor + payableAmountOffset)};
        if (senderLength < reference.senderName.size()) {
            std::memcpy(reference.senderName.data(), senderName, senderLength);
        }
        reference.attachmentVersion = cursor[attachmentVersionOffset];
        if (result.error == MailboxListError::None && reference.attachmentId &&
            (reference.attachmentId ^ signBit) > attachmentLimit) {
            result.error = MailboxListError::AttachmentId;
            result.mailId = reference.mailId;
        }
        versions[i] = cursor + attachmentVersionOffset;
        cursor += recordTailSize;
        remaining -= recordTailSize;
    }
    if (remaining != 0) {
        return malformed;
    }
    if (result.error != MailboxListError::None) {
        return result;
    }

    const auto frameSize = mailboxListHeaderSize + size - count;
    if (frameSize > capacity) {
        return malformed;
    }
    try {
        result.entries.assign(references.begin(), references.begin() + count);
    } catch (const std::bad_alloc&) {
        return malformed;
    }

    // Copy the original DB bytes and omit the attachment version from each complete row.
    const auto* first = records;
    auto* output = packet + mailboxListHeaderSize;
    for (std::size_t i = 0; i < count; ++i) {
        const auto length = static_cast<std::size_t>(versions[i] - first);
        std::memcpy(output, first, length);
        output += length;
        first = versions[i] + 1;
    }
    std::memcpy(output, first, static_cast<std::size_t>(cursor - first));
    result.size = static_cast<std::uint16_t>(frameSize);
    WriteU16(packet, result.size);
    packet[2] = main_to_client::mailbox;
    packet[3] = main_to_client::mailbox_mode::list;
    packet[4] = count;
    return result;
}

bool DecodeMailboxBody(const std::uint8_t* data, std::size_t size, MailboxBody& body)
{
    if (!data || size < mailboxBodyPrefixSize) {
        return false;
    }
    const auto attachmentId = ReadU32(data + mailboxBodyAttachmentOffset);
    const auto previewSize = attachmentId ? attachmentMetadataSize : 0;
    const auto length = ReadU16(data + mailboxBodyLengthOffset);
    if (length > maxMailboxBodySize || length + previewSize != size - mailboxBodyPrefixSize) {
        return false;
    }
    const auto* bytes = data + mailboxBodyPrefixSize;
    body = {{ReadU32(data), attachmentId, data[4]}, bytes, length, attachmentId ? bytes + length : nullptr};
    return true;
}

std::uint16_t EncodeMailboxBody(const MailboxBody& body, std::uint8_t* packet, std::size_t capacity)
{
    const auto previewSize = body.mail.attachmentId ? attachmentMetadataSize : 0;
    const auto size = mailboxBodyClientHeaderSize + mailboxBodyPrefixSize + body.size + previewSize;
    if (!packet || size > capacity || body.size > maxMailboxBodySize || (body.size && !body.bytes) ||
        (previewSize && !body.attachmentMetadata)) {
        return 0;
    }

    auto* output = WriteU16(packet, static_cast<std::uint16_t>(size));
    *output++ = main_to_client::mailbox;
    *output++ = main_to_client::mailbox_mode::body;
    output = WriteU32(output, body.mail.mailId);
    *output++ = body.mail.category;
    output = WriteU32(output, body.mail.attachmentId);
    output = WriteU16(output, body.size);
    if (body.size) {
        std::memcpy(output, body.bytes, body.size);
    }
    if (previewSize) {
        std::memcpy(output + body.size, body.attachmentMetadata, previewSize);
    }
    return static_cast<std::uint16_t>(size);
}

} // namespace protocol
} // namespace mainsvrt
