#include "mainsvrt/protocol/MailboxProceeds.h"
#include "mainsvrt/protocol/CharacterInventory.h"

#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/ItemDefinitions.h"

#include <algorithm>
#include <limits>

namespace mainsvrt {
namespace protocol {
namespace {

constexpr auto maxWalletQuantity = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());
constexpr std::size_t generatedOfferSize = 2 * sizeof(std::uint32_t);
} // namespace

bool IsMailboxProceeds(const MailboxReference& mail)
{
    const auto index = mail.attachmentId ? 0 : currencyMailItemIndex;
    return mail.category == mailbox_category::proceeds && !mail.price && !mail.attachmentVersion &&
        !mail.attachmentPrefix && mail.attachmentIndex == index && mail.attachmentQuantity &&
        mail.attachmentQuantity <= maxWalletQuantity && mail.senderId && mail.senderId <= maxWalletQuantity;
}

bool DecodeMailboxProceedsOffer(const MailboxReference& mail, const std::uint8_t* data, std::size_t size,
                                const CItemDefinitions& definitions, int country, InventoryItem& source)
{
    if (!data || size < generatedOfferSize || ReadU32(data) != mail.mailId || !IsMailboxProceeds(mail)) {
        return false;
    }
    if (mail.attachmentId) {
        PersistedItemRow row;
        return DecodeMailboxClaimItem(data, size, mail.attachmentId, row) &&
            DecodeClaimedCurrencyItem(row, definitions, country, source) && source.quantity == mail.attachmentQuantity;
    }
    if (size != generatedOfferSize || ReadU32(data + sizeof(std::uint32_t))) {
        return false;
    }
    const auto definition = definitions.Find(mail.attachmentIndex, country);
    if (definition.kind != InventoryItemKind::Currency || (!definition.stackable && mail.attachmentQuantity > 1)) {
        return false;
    }
    source = {0, mail.attachmentIndex, 0, 0, mail.attachmentQuantity, 0, definition.stackable, true};
    return true;
}

MailboxProceedsCommitFrames EncodeMailboxProceedsCommit(std::uint32_t sellerId, const MailboxReference& mail,
                                                        const InventoryItem& source, const InventoryItem* wallet)
{
    if (!sellerId || sellerId == mail.senderId || !IsMailboxProceeds(mail) || !source.currency ||
        source.quantity != mail.attachmentQuantity ||
        (mail.attachmentId && source.id != mail.attachmentId)) {
        return {};
    }
    MailboxProceedsCommitFrames frames;
    auto* output = frames.bytes.data();
    if (wallet) {
        if (!wallet->currency || !wallet->id || wallet->id == source.id || wallet->index != source.index ||
            wallet->quantity > maxWalletQuantity - source.quantity || source.id != mail.attachmentId) {
            return {};
        }
        const auto credit = EncodeItemQuantityUpdate(sellerId, *wallet, static_cast<std::int32_t>(source.quantity),
                                                     item_reason::claimMail);
        output = std::copy(credit.begin(), credit.end(), output);
        if (source.id) {
            const auto erase = EncodeItemDeletion(sellerId, source, item_reason::claimMail,
                                                 std::uint32_t{source.version} << 8);
            output = std::copy(erase.begin(), erase.end(), output);
        }
    } else if (!source.id || source.id > maxWalletQuantity) {
        return {};
    } else if (mail.attachmentId) {
        const auto adopt = EncodeItemOwnerChange(sellerId, sellerId, source, item_reason::claimMail);
        output = std::copy(adopt.begin(), adopt.end(), output);
    } else {
        const auto create = EncodeItemInsertion(sellerId, source, item_reason::claimMail);
        output = std::copy(create.begin(), create.end(), output);
    }
    const auto finalize = EncodeMailboxClaimFinalization(sellerId, mail, false);
    output = std::copy(finalize.begin(), finalize.end(), output);
    frames.size = static_cast<std::uint16_t>(output - frames.bytes.data());
    return frames;
}

} // namespace protocol
} // namespace mainsvrt
