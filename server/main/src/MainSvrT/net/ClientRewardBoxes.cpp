#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/protocol/RewardBoxes.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/GeneratedItems.h"

#include <new>

namespace mainsvrt {
bool CClientListener::HandleRewardBoxRequest(Connection& client,std::uint8_t row,
    const std::uint8_t* data,std::size_t size,RewardBoxKind kind)
{
    const auto character=client.loadedCharacter;
    //Original raw object+14 gate is represented by lifecycle/ownership here;
    // CharacterProfile::GeneralState models other gameplay flags.
    if(client.phase!=Connection::Phase::WorldEntered || !character || character->deleting)return true;
    protocol::RewardBoxRequest request;
    if(!protocol::DecodeRewardBoxRequest(row,data,size,request))return true;
    // 456720 subtracts the live quest counter, including successful merges.
    const auto used=RewardBoxUsedSlots(static_cast<std::uint32_t>(character->inventory.size()),
        static_cast<std::uint32_t>(character->questItemCount));
    //The existing transientState IS Original+238 (PvP/death/revival also
    //consume it). A local typed view must write back the same shared field.
    RewardBoxState state{character->transientState};
    const auto admission=BeginRewardBox(state,kind,request.command,
        request.variant,used,character->inventory);
    character->transientState=state.authorization;
    if(admission.action==RewardBoxAction::Quiet || admission.action==RewardBoxAction::Armed)return true;
    if(admission.action==RewardBoxAction::CapacityRejected) {
        using Message=protocol::main_to_client::rewardBox::CapacityMessage;
        const auto first=protocol::EncodeRewardBoxCapacityMessage(Message::Capacity);
        const auto second=protocol::EncodeRewardBoxCapacityMessage(Message::Followup);
        const bool queued=QueueOutput(client,first.data(),static_cast<DWORD>(first.size()),true);
        return QueueOutput(client,second.data(),static_cast<DWORD>(second.size()),true) && queued;
    }
    RewardBoxReward reward;
    if(!DrawRewardBoxReward(kind,request.variant,[this]{return random_.Next();},reward))return false;
    bool queued=true;
    RewardBoxExchangeHooks hooks;
    hooks.consume=[&](std::uint32_t amount) {
        //The listener state lock serializes these mutations. Preserve the
        //selected IID while family callbacks erase/reallocate vector entries.
        //Queue failure never refunds the source or prevents later attempts.
        queued=ConsumeOwnedItem(client,admission.sourceId,amount,
            protocol::main_to_db::rewardBox::sourceReason) && queued;
    };
    hooks.create=[&](const GeneratedItemRequest& generated,protocol::InventoryItem& item) {
        GeneratedItemStatus status;
        try {
            status=CreateGeneratedItem(itemDefinitions_,config_.country,config_.itemVersion,generated,item);
        }catch(const std::bad_alloc&) {
            return RewardBoxCreation::Null;
        }
        if(status==GeneratedItemStatus::Created)return RewardBoxCreation::Created;
        if(status==GeneratedItemStatus::MissingDefinition || status==GeneratedItemStatus::InvalidParameters)
            return RewardBoxCreation::Null;
        //An unrecovered factory family/width is not an Original null result.
        //Keep this gap explicit instead of rerolling or substituting a reward.
        log_.Add(CLog::Error,"Reward box item creation is not reconstructed. (pid:%d, index:%d, result:%d)",
            static_cast<int>(client.characterId),generated.index,static_cast<int>(status));
        return RewardBoxCreation::Unsupported;
    };
    hooks.insert=[&](protocol::InventoryItem& item) {
        //Fresh generated Money has original+50=0, so no mentor/generated-category
        //credit. Existing family insertion owns wallet/census and row encoding.
        return InsertOwnedItem(client,item,protocol::main_to_db::rewardBox::rewardReason,queued,false);
    };
    hooks.invalidate=[](protocol::InventoryItem& item) {
        //Failed new item never entered the map; its local value is discarded.
        item.invalidated=true;
    };
    hooks.diagnostic=[&](RewardBoxFailure failure) {
        const char* format=failure==RewardBoxFailure::Creation
            ?"Create Item Fail at CPlayer::ExchahgeItem() PID(%d) NewItemIndex(%d) NewItemNum(%d) "
            :"INSERT_FAIL at CPlayer::ExchahgeItem() While Creating Item PID(%d) NewItemIndex(%d) NewItemNum(%d) ";
        log_.Add(CLog::Error,format,static_cast<int>(client.characterId),reward.index,reward.quantity);
    };
    ExchangeRewardBox(reward,hooks);
    return queued;
}
} // namespace mainsvrt
