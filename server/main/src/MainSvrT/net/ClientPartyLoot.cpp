#include "ClientConnection.h"

#include "mainsvrt/protocol/PartyLoot.h"
#include "mainsvrt/protocol/GroundItemPackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/PartyLoot.h"

#include <array>

namespace mainsvrt {
bool CClientListener::DistributePartyGroundItem(Connection& picker, Party& party, const GroundItem& placed)
{
    // 4938A0 unlinks before 44E940 clears surface/owner/expiry and 44E9A0 distributes.
    const auto ground = placed;
    if (!world_.RemoveGroundItem(ground.sceneId)) return true;
    const auto& origin = picker.loadedCharacter->properties;
    std::array<std::shared_ptr<Connection>, protocol::maxPartyMembers> eligible{};
    std::size_t count = 0;
    for (std::size_t i = 0; i < party.count; ++i) {
        auto member = FindWorldCharacter(party.members[i]);
        if (member && member->loadedCharacter->CanAttack()) {
            const auto& position = member->loadedCharacter->properties;
            if (PartyLootWithinRange(position.x, position.y, origin.x, origin.y)) {
                eligible[count++] = std::move(member);
            }
        }
    }
    bool pickerReady = true;
    if (count && ground.item.currency) {
        const auto share = PartyMoneyShare(ground.item.quantity, count);
        if (share <= 0) {
            // Explicit unresolved difference: Original factory-null faults terminate the whole process.
            log_.Add(CLog::Error, "Unsupported nonpositive party Money factory quantity (%d).", share);
            return false;
        }
        {
            for (std::size_t i = 0; i < count; ++i) {
                protocol::InventoryItem clone{0, 31, 0, 0, static_cast<std::uint32_t>(share), 0, true, true};
                clone.sceneId = AllocateWorldId();
                bool ready = true;
                InsertOwnedItem(*eligible[i], clone, protocol::main_to_db::partyLoot::itemReason, ready, true);
                if (eligible[i].get() == &picker) pickerReady = ready && pickerReady;
            }
        }
    } else if (count) {
        auto& winner = *eligible[random_.Next() % count];
        bool ready = true;
        if (InsertOwnedItem(winner, ground.item, protocol::main_to_db::partyLoot::itemReason, ready) == 1) {
            const auto notice = protocol::EncodePartyLootAwarded(winner.loadedCharacter->name, ground.item.index);
            for (std::size_t i = 0; i < party.count; ++i) {
                const auto member = FindWorldCharacter(party.members[i]);
                if (member && member.get() != &winner) {
                    const auto queued = QueueOutput(*member, notice.data(), static_cast<DWORD>(notice.size()), true);
                    if (member.get() == &picker) pickerReady = queued && pickerReady;
                }
            }
        }
        if (&winner == &picker) pickerReady = ready && pickerReady;
    }
    const auto removed = protocol::EncodeGroundItemRemoved(ground.sceneId);
    BroadcastWorldSightPacket(ground.x, ground.y, removed.data(), static_cast<DWORD>(removed.size()));
    return pickerReady;
}
} // namespace mainsvrt
