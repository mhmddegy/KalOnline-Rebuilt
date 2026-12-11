#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/ItemEnforceMix.h"

namespace mainsvrt {
void CDatabasePeer::ClearEnforceItemInfo(std::uint32_t itemId, std::uint32_t ownerId, std::uint32_t mask)
{
    const auto frame=protocol::EncodeEnforceInfoClear(itemId,ownerId,mask);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

void CDatabasePeer::SetEnforceItemInfo(const protocol::InventoryItem& item, std::uint32_t ownerId)
{
    const auto frame=protocol::EncodeEnforceInfoSet(item,ownerId);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

void CDatabasePeer::WriteMixItemMetadata(const protocol::MixMetadataWrite& write, std::uint32_t ownerId)
{
    const auto frame=protocol::EncodeMixMetadataWrite(write,ownerId);
    socket_.Write(frame.bytes.data(),static_cast<int>(frame.size));
}
} // namespace mainsvrt
