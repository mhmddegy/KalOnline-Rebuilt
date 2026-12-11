#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/Mora.h"
#include "mainsvrt/system/Log.h"

#include <new>

namespace mainsvrt {
bool CClientListener::HandleMoraRequest(Connection& client,std::uint8_t row,
    const std::uint8_t* data,std::size_t size)
{
    const auto character=client.loadedCharacter;
    if(client.phase!=Connection::Phase::WorldEntered || !character || character->deleting ||
        !(config_.eventFlags&moraEventFlag))return true;
    protocol::MoraRequest request;
    if(!protocol::DecodeMoraRequest(row,data,size,request))return true;
    const MoraClock clock=[this]{return static_cast<std::uint32_t>(tickSource_());};
    if(request.mode==static_cast<std::uint8_t>(protocol::client_to_main::mora::Mode::Query)) {
        const auto result=QueryMora(character->playerEvents,true,character->properties.level,clock);
        using Result=protocol::main_to_client::mora::QueryResult;
        if(result==MoraQuery::Quiet)return true;
        const auto packet=protocol::EncodeMoraQuery(result==MoraQuery::Eligible?Result::Eligible:
            (result==MoraQuery::Cooldown?Result::Cooldown:Result::BelowLevel));
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    if(request.mode!=static_cast<std::uint8_t>(protocol::client_to_main::mora::Mode::Play))return true;
    const auto round=PlayMora(character->playerEvents,true,request.hand,clock,[this]{return random_.Next();});
    if(round.status!=MoraPlayStatus::Played)return true;
    bool queued=true;
    MoraRewardHooks hooks;
    hooks.create=[&](const GeneratedItemRequest& generated,protocol::InventoryItem& item) {
        GeneratedItemStatus status;
        try {
            status=CreateGeneratedItem(itemDefinitions_,config_.country,config_.itemVersion,generated,item);
        } catch(const std::bad_alloc&) {return MoraCreation::Null;}
        if(status==GeneratedItemStatus::Created)return MoraCreation::Created;
        if(status==GeneratedItemStatus::MissingDefinition || status==GeneratedItemStatus::InvalidParameters)
            return MoraCreation::Null;
        log_.Add(CLog::Error,"Mora item creation is not reconstructed. (pid:%d, index:%d, result:%d)",
            static_cast<int>(client.characterId),generated.index,static_cast<int>(status));
        return MoraCreation::Unsupported;
    };
    hooks.insert=[&](protocol::InventoryItem& item,MoraRewardKind kind) {
        const auto reason=kind==MoraRewardKind::Money?protocol::main_to_db::mora::moneyReason:
            protocol::main_to_db::mora::itemReason;
        return InsertOwnedItem(client,item,reason,queued,false);
    };
    hooks.invalidate=[](protocol::InventoryItem& item){item.invalidated=true;};
    hooks.moneyInsertionFailure=[&](std::int32_t amount) {
        log_.Add(CLog::Error,"CPlayer::EventSetMora() Fail to insert money(%d).",amount);
    };
    AwardMora(round.reward,hooks); // State already completed; failures never refund/retry.
    const auto packet=protocol::EncodeMoraRound(round);
    return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true) && queued;
}
void CClientListener::SavePlayerEvents(const Connection& client)
{
    const auto& events=client.loadedCharacter->playerEvents;
    if(!events.Empty())database_.SavePlayerEvents(client.characterId,events);
}
} // namespace mainsvrt
