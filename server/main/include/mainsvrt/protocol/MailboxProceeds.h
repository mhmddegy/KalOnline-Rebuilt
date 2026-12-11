#pragma once

#include "mainsvrt/protocol/Mailbox.h"

namespace mainsvrt {
namespace protocol {

bool IsMailboxProceeds(const MailboxReference& mail);
bool DecodeMailboxProceedsOffer(const MailboxReference& mail, const std::uint8_t* data, std::size_t size,
                                const CItemDefinitions& definitions, int country, InventoryItem& source);

struct MailboxProceedsCommitFrames {
    std::array<std::uint8_t, ItemQuantityUpdateFrame{}.size() + ItemDeletionFrame{}.size() +
                             MailboxClaimFinalizeFrame{}.size()> bytes;
    std::uint16_t size;
};

MailboxProceedsCommitFrames EncodeMailboxProceedsCommit(std::uint32_t sellerId, const MailboxReference& mail,
                                                        const InventoryItem& source, const InventoryItem* wallet);

} // namespace protocol
} // namespace mainsvrt
