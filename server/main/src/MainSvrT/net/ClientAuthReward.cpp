#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/AuthPeer.h"
#include "mainsvrt/protocol/AuthRewardPackets.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/GeneratedItems.h"

#include <new>

namespace mainsvrt {
void CClientListener::OnAuthReward(const protocol::AuthRewardDelivery& reward)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto client = FindLoadedCharacter(reward.characterId);
    if (!client || !client->loadedCharacter || !(config_.eventFlags & protocol::event_flag::authReward)) return;
    if (!(reward.flags & 1u) || reward.score <= 0) {
        const std::uint8_t frame[]{4, 0, protocol::main_to_client::messageWithValue,
            protocol::main_to_client::auth_reward::invalidRequestMessage};
        QueueOutput(*client, frame, sizeof frame, true);
        return;
    }
    const std::uint16_t index = reward.score >= 650 ? 469 : reward.score >= 600 ? 362 :
        reward.score >= 150 ? 473 : 759;
    protocol::InventoryItem item;
    try {
        if (CreateGeneratedItem(itemDefinitions_, config_.country, config_.itemVersion,
                GeneratedItemRequest{index, 0, 1, -1}, item, true) != GeneratedItemStatus::Created) return;
    } catch (const std::bad_alloc&) { return; }
    // 426210 sets the item protection flag when System bit1 is disabled.
    if (!(config_.systemFlags & protocol::system_flag::unrestrictedGeneratedItem)) item.info |= 128u;
    bool queued = true;
    if (InsertOwnedItem(*client, item, protocol::main_to_db::auth_reward::itemReason, queued, false, nullptr, true) != 1) return;
    auth_.AcknowledgeReward(client->accountId, reward.flags & ~1u, reward.score, index);
}
} // namespace mainsvrt
