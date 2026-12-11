#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/Cooking.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/Cooking.h"
#include "mainsvrt/world/GeneratedItems.h"

#include <algorithm>

namespace mainsvrt {
bool CClientListener::HandleCookingRequest(Connection& client, std::uint8_t row,
    const std::uint8_t* data, std::size_t size)
{
    const auto character=client.loadedCharacter;
    if (!character) return true;
    protocol::CookingRequest request;
    const auto decoded=protocol::DecodeCookingRequest(row,data,size,request);
    if (decoded==protocol::CookingDecode::Malformed) return true;
    CookingAmounts amounts{};
    std::copy(request.amounts.begin(),request.amounts.end(),amounts.begin());
    if (decoded==protocol::CookingDecode::InvalidMode) {
        log_.Add(CLog::Error,"Wrong Packet at C2S_COOKING PID :%d , UID :%d",
            static_cast<int>(client.characterId),static_cast<int>(client.accountId));
        const bool closed=CloseSession(client,
            static_cast<CClientHandshake::CloseReason>(protocol::main_to_client::cooking::invalidModeClose),
            protocol::main_to_auth::cooking::invalidModeLogout);
        //45384F falls through after495B20. The captured profile owner survives
        // ReleaseCharacter; counts are still overwritten and51 is still queued.
        BeginCooking(character->cooking,character->sharedActivityDeadline,tickSource_(),request.mode,amounts,
            (character->GeneralState() & character_state::cooking)!=0,
            character->inventory,character->currencyItemId);
        const auto failure=protocol::EncodeCookingFailure(request.mode);
        return QueueOutput(client,failure.data(),static_cast<DWORD>(failure.size()),true) && closed;
    }
    const auto started=BeginCooking(character->cooking,character->sharedActivityDeadline,tickSource_(),
        request.mode,amounts,(character->GeneralState() & character_state::cooking)!=0,
        character->inventory,character->currencyItemId);
    if (started!=CookingStart::Started) {
        const auto failure=protocol::EncodeCookingFailure(request.mode);
        return QueueOutput(client,failure.data(),static_cast<DWORD>(failure.size()),true);
    }
    bool queued=SetGeneralState(client,character_state::cooking,true);
    const auto notice=protocol::EncodeCookingStarted();
    return QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true) && queued;
}

bool CClientListener::CancelCooking(Connection& client)
{
    //69 is a General clear, including FishTrap32. It does not cancel a timer,
    // discard the quantities/mode/deadline, or refund anything.
    return SetGeneralState(client,character_state::fishTrap | character_state::cooking,false);
}

bool CClientListener::DebitCookingItem(Connection& client, std::uint32_t itemId, std::uint32_t amount)
{
    return ConsumeOwnedItem(client,itemId,amount,protocol::main_to_db::cooking::consumeReason);
}

bool CClientListener::RecoverCooking(Connection& client, std::uint32_t now)
{
    const auto character=client.loadedCharacter;
    if (!character || character->deleting) return true;
    CookingPlan plan;
    const auto visit=TakeDueCooking(character->cooking,
        (character->GeneralState() & character_state::cooking)!=0,character->sharedActivityDeadline,now,plan);
    if (visit==CookingVisit::NotDue) return true;
    CookingFunding funding;
    const bool funded=visit==CookingVisit::Ready &&
        FundCookingPlan(plan,character->inventory,character->currencyItemId,funding);
    bool queued=true;
    if (!funded) {
        const auto failure=protocol::EncodeCookingFailure(static_cast<std::uint8_t>(character->cooking.mode));
        queued=QueueOutput(client,failure.data(),static_cast<DWORD>(failure.size()),true);
    } else {
        for (std::size_t i=0;i<plan.ingredientCount;++i) {
            if (plan.ingredients[i].quantity)
                queued=DebitCookingItem(client,funding.ingredientIds[i],plan.ingredients[i].quantity) && queued;
            if (client.loadedCharacter!=character || character->deleting) return false;
        }
        //Read the actual current wallet after the ingredient callbacks, as Main
        //does. A nonstandard currency ingredient can clear it; Original would
        //dereference null there. That fatal alias case is explicitly unresolved.
        if (!character->currencyItemId) {
            log_.Add(CLog::Error,"Cooking wallet ownership after ingredient callbacks is not reconstructed. (pid:%d)",
                static_cast<int>(client.characterId));
            return false;
        }
        queued=DebitCookingItem(client,character->currencyItemId,plan.fee) && queued;
        if (client.loadedCharacter!=character || character->deleting) return false;
        for (std::size_t i=0;i<plan.outputCount;++i) {
            protocol::InventoryItem reward{};
            const auto& output=plan.outputs[i];
            const GeneratedItemRequest request{output.index,0,static_cast<std::int32_t>(output.quantity),-1};
            const auto created=CreateGeneratedItem(itemDefinitions_,config_.country,config_.itemVersion,request,reward);
            if (created==GeneratedItemStatus::InvalidParameters || created==GeneratedItemStatus::MissingDefinition)
                continue;
            if (created!=GeneratedItemStatus::Created) {
                log_.Add(CLog::Error,"Cooking item creation is not reconstructed. (pid:%d, index:%d, result:%d)",
                    static_cast<int>(client.characterId),output.index,static_cast<int>(created));
                continue;
            }
            if (InsertOwnedItem(client,reward,protocol::main_to_db::cooking::rewardReason,queued)!=1) {
                const auto format=CookingInsertErrorFormat(character->cooking.mode,i);
                const auto& q=character->cooking.amounts;
                if (plan.outputCount==7) {
                    log_.Add(CLog::Error,format,static_cast<int>(client.characterId),
                        static_cast<int>(q[0]),static_cast<int>(q[1]),static_cast<int>(q[2]),
                        static_cast<int>(q[3]),static_cast<int>(q[4]),static_cast<int>(q[5]),static_cast<int>(q[6]));
                } else {
                    log_.Add(CLog::Error,format,static_cast<int>(client.characterId),
                        static_cast<int>(q[0]),static_cast<int>(q[1]+q[2]));
                }
            }
            if (client.loadedCharacter!=character || character->deleting) return false;
        }
    }
    //Both completion success and rejection clear64 after all inventory/Data
    // effects;32 and the shared deadline/quantities are deliberately retained.
    return SetGeneralState(client,character_state::cooking,false) && queued;
}
} // namespace mainsvrt
