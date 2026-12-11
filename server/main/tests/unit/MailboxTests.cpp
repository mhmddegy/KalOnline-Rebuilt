#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/Mailbox.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <algorithm>
#include <array>
#include <cstdint>

namespace {

bool CheckGeneratedStackClaim()
{
    using namespace mainsvrt::protocol;
    mainsvrt::CItemDefinitions definitions;
    if (!definitions.Register(40008, mainsvrt::InventoryItemKind::General, 1u << 1, true)) {
        return false;
    }
    MailboxReference mail{};
    mail.mailId = 80;
    mail.category = 1;
    mail.senderId = 4;
    mail.attachmentIndex = 40008;
    mail.attachmentQuantity = 2;
    mail.attachmentVersion = 205;  // Sender's version is retained in mail, generated neutral item uses zero.
    const std::array<std::uint8_t, 8> offer{{80, 0, 0, 0, 0, 0, 0, 0}};
    InventoryItem source{};
    if (!DecodeMailboxGeneralClaim(mail, offer.data(), offer.size(), definitions, 1, source) ||
        source.id || source.index != 40008 || source.info || source.prefix || source.quantity != 2 || source.version) {
        return false;
    }

    InventoryItem target{77, 40008, 0, 0, 3, 205, true};
    if (!CanMergeGeneralStacks(target, source, 1) || CanMergeGeneralStacks(target, source, 2)) {
        return false;
    }
    target.info = 0x88;
    if (CanMergeGeneralStacks(target, source, 1)) {
        return false;
    }
    target.info = 0;
    const std::array<std::uint8_t, 18> credit{{
        18, 0, 8, 77, 0, 0, 0, 5, 0, 0, 0, 0x48, 0x9c, 2, 0, 0, 0, 51
    }};
    const std::array<std::uint8_t, 25> allocation{{
        25, 0, 6, 78, 0, 0, 0, 0x48, 0x9c, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 5, 0, 0, 0, 51
    }};
    const std::array<std::uint8_t, 33> finish{{
        33, 0, 30, 80, 0, 0, 0, 8, 5, 0, 0, 0, 80, 0, 0, 0, 0, 1, 4, 0, 0, 0,
        0, 0, 0, 0, 0x48, 0x9c, 0, 2, 0, 0, 0
    }};
    const auto match = [&](const MailboxClaimCommitFrames& frames, const auto& write) {
        return frames.size == write.size() + finish.size() &&
            std::equal(write.begin(), write.end(), frames.bytes.begin()) &&
            std::equal(finish.begin(), finish.end(), frames.bytes.begin() + write.size());
    };
    const auto merge = EncodeMailboxClaimCommit(5, "Buyer", mail, source, nullptr, &target);
    source.id = 78;
    const auto create = EncodeMailboxClaimCommit(5, "Buyer", mail, source, nullptr);
    return match(merge, credit) && match(create, allocation);
}

bool CheckPricedMailSendFrames()
{
    using namespace mainsvrt::protocol;
    const MailSendDraft draft{"X", 1};
    const MailSendAttachment attachment{112, 142, 0, 9, 1, 37};
    const std::array<std::uint8_t, 36> draftBytes{{
        36, 0, 30, 5, 0, 0, 0, 0, 5, 0, 0, 0, 0, 1, 'B', 0, 'S', 0,
        112, 0, 0, 0, 142, 0, 0, 9, 1, 0, 0, 0, 37, 0, 0, 0, 'X', 0
    }};
    const auto encoded = EncodeMailSend(5, "B", "S", draft, attachment);
    if (encoded.size != draftBytes.size() ||
        !std::equal(draftBytes.begin(), draftBytes.end(), encoded.bytes.begin())) {
        return false;
    }
    const std::array<std::uint8_t, 28> offerBytes{{
        53, 0, 0, 0, 1, 0, 4, 0, 0, 0, 'S', 0,
        112, 0, 0, 0, 142, 0, 0, 9, 1, 0, 0, 0, 37, 0, 0, 0
    }};
    MailSendResult result{};
    const std::array<std::uint8_t, 36> finalizeBytes{{
        36, 0, 30, 53, 0, 0, 0, 1, 5, 0, 0, 0, 53, 0, 0, 0, 0, 1,
        4, 0, 0, 0, 112, 0, 0, 0, 0, 0, 1, 0, 0, 0, 37, 0, 0, 0
    }};
    return DecodeMailSendResult(offerBytes.data(), offerBytes.size(), result) &&
        result.attachment == attachment && EncodeMailSendFinalization(5, result, 0) == finalizeBytes;
}

bool CheckPayableClaimFrames(mainsvrt::protocol::MailboxReference mail)
{
    using namespace mainsvrt::protocol;
    mail.category = 1;
    mail.price = 37;
    mail.attachmentQuantity = 1;
    const InventoryItem item{112, 40004, 9, 0, 1, 142, false};
    InventoryItem wallet{99, 31, 0, 0, 100, 52, true, true};
    const std::array<std::uint8_t, 22> transfer{{
        22, 0, 7, 112, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 0x44, 0x9c, 51, 1, 0, 0, 0
    }};
    const std::array<std::uint8_t, 18> debit{{
        18, 0, 8, 99, 0, 0, 0, 5, 0, 0, 0, 31, 0, 219, 255, 255, 255, 51
    }};
    const std::array<std::uint8_t, 22> detach{{
        22, 0, 7, 99, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 31, 0, 51, 0, 0, 0, 0
    }};
    const std::array<std::uint8_t, 35> partialProceeds{{
        35, 0, 30, 5, 0, 0, 0, 0, 5, 0, 0, 0, 0, 3, 'B', 0, 'S', 0,
        0, 0, 0, 0, 0, 31, 0, 0, 37, 0, 0, 0, 0, 0, 0, 0, 0
    }};
    auto detachedProceeds = partialProceeds;
    detachedProceeds[18] = 99;
    detachedProceeds[23] = 0;
    const std::array<std::uint8_t, 33> finalize{{
        33, 0, 30, 53, 0, 0, 0, 8, 5, 0, 0, 0, 53, 0, 0, 0, 0, 1,
        4, 0, 0, 0, 112, 0, 0, 0, 8, 0, 9, 1, 0, 0, 0
    }};
    const auto matches = [&](const auto& frames, const auto& payment, const auto& proceeds) {
        const auto* cursor = frames.bytes.data();
        return frames.size == transfer.size() + payment.size() + proceeds.size() + finalize.size() &&
            std::equal(transfer.begin(), transfer.end(), cursor) &&
            std::equal(payment.begin(), payment.end(), cursor + transfer.size()) &&
            std::equal(proceeds.begin(), proceeds.end(), cursor + transfer.size() + payment.size()) &&
            std::equal(finalize.begin(), finalize.end(), cursor + transfer.size() + payment.size() + proceeds.size());
    };
    const auto partial = EncodeMailboxClaimCommit(5, "B", mail, item, &wallet);
    wallet.quantity = 37;
    const auto depleted = EncodeMailboxClaimCommit(5, "B", mail, item, &wallet);
    return matches(partial, debit, partialProceeds) && matches(depleted, detach, detachedProceeds) &&
        !EncodeMailboxClaimCommit(5, "B", mail, item, nullptr).size;
}

} // namespace

bool RunMailboxCodecTests()
{
    using mainsvrt::protocol::EncodeMailboxList;
    using mainsvrt::protocol::MailboxListError;
    using mainsvrt::protocol::WriteU32;

    std::array<std::uint8_t, 43> record = {{
        53, 0, 0, 0, 3, 0, 1,
        4, 0, 0, 0, 'S', 0, 5, 0, 0, 0, 'R', 0,
        6, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
        17, 8, 0, 9, 10, 0, 0, 0, 11, 0, 0, 0
    }};
    constexpr std::size_t attachmentOffset = 27;
    std::array<std::uint8_t, 47> frame{};

    const auto malformed = EncodeMailboxList(record.data(), record.size() - 1, 1, 12, frame.data(), frame.size());
    const auto shortOutput = EncodeMailboxList(record.data(), record.size(), 1, 12, frame.data(), frame.size() - 1);
    if (malformed.error != MailboxListError::Malformed || shortOutput.error != MailboxListError::Malformed ||
        malformed.size || shortOutput.size || frame != decltype(frame){}) {
        return false;
    }
    WriteU32(record.data() + attachmentOffset, 113);
    const auto rejected = EncodeMailboxList(record.data(), record.size(), 1, 12, frame.data(), frame.size());
    if (rejected.error != MailboxListError::AttachmentId || rejected.size || rejected.mailId != 53 ||
        frame != decltype(frame){}) {
        return false;
    }
    WriteU32(record.data() + attachmentOffset, 112);
    const auto atLimit = EncodeMailboxList(record.data(), record.size(), 1, 12, frame.data(), frame.size());
    if (atLimit.error != MailboxListError::None || atLimit.size != frame.size() ||
        frame[2] != 19 || frame[3] != 1 || frame[4] != 1 || frame[36] != 8 ||
        atLimit.entries.size() != 1 || !CheckPayableClaimFrames(atLimit.entries.front())) {
        return false;
    }
    WriteU32(record.data() + attachmentOffset, 0x80000000u);
    const auto negative = EncodeMailboxList(record.data(), record.size(), 1, 12, frame.data(), frame.size());
    return negative.error == MailboxListError::None && negative.size == frame.size() &&
        CheckPricedMailSendFrames() && CheckGeneratedStackClaim();
}
