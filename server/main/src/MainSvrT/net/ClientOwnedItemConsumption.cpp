#include "ClientConnection.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/world/OwnedItemConsumption.h"
namespace mainsvrt {
bool CClientListener::ConsumeOwnedItem(Connection& client, std::uint32_t itemId, std::uint32_t amount, std::uint8_t reason)
{
    const auto character=client.loadedCharacter;
    if (!character) return false;
    auto& inventory=character->inventory;
    const auto item=protocol::FindInventoryPosition(inventory,itemId);
    if (item==inventory.end() || item->id!=itemId || !item->SupportsGenericItemOperations()) return false;
    const auto action=PlanOwnedItemConsumption(*item,amount);
    if (action==OwnedItemConsumption::Quiet) return true;
    if (action==OwnedItemConsumption::Quantity)
        return ChangeOwnedItem(client,itemId,static_cast<std::int32_t>(0u-amount),
            reason);

    const auto original=*item;
    const auto playerId=client.characterId;
    if (item->currency) {
        RecordCurrencyChange(static_cast<std::int32_t>(0u-amount));
        //42DB00 clears the wallet reference, even if another currency owns it.
        character->currencyItemId=0;
    }
    item->quantity=0;
    const auto notice=protocol::EncodeItemQuantityNotice(itemId,0,reason);
    const bool queued=QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true);
    database_.PersistItemDeletion(playerId,original,reason,
        protocol::MakeItemDestructionMetadata(original));
    //The +78h gear callbacks invalidate via the base+24h. They do not call
    // PutOff or strip live equipment effects. Preserve that ownership boundary.
    inventory.erase(item);
    return queued;
}

}
