#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/protocol/ItemEnforceMix.h"
#include "mainsvrt/protocol/ItemTargetOperation.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/GeneratedItems.h"
#include "mainsvrt/world/ItemEnforceMix.h"

#include <cstring>

namespace mainsvrt {
namespace {
std::int32_t SignedRecipeQuantity(std::uint32_t bits)
{
    std::int32_t value;
    std::memcpy(&value,&bits,sizeof value);
    return value;
}
} // namespace

bool CClientListener::HandleItemEnforceMix(Connection& client, std::uint8_t row,
    const std::uint8_t* data, std::size_t size)
{
    const auto character=client.loadedCharacter;
    if (!character) return true;
    protocol::ItemEnforceMixRequest request;
    if (protocol::DecodeItemEnforceMixRequest(row,data,size,request) != protocol::ItemEnforceMixDecode::Complete)
        return true; // Unwritten stack destinations on Original short frames remain unverified.
    using Mode=protocol::client_to_main::itemEnforceMix::Mode;
    using Outcome=ItemEnforceMixOutcome;
    using Refusal=ItemEnforceMixRefusal;
    using Result=protocol::main_to_client::itemEnforceMix::Result;
    const bool mix=request.mode == Mode::Mix;
    const auto owner=client.characterId;
    const auto current=[&] { return client.loadedCharacter == character && !character->deleting; };
    const auto find=[&](std::uint32_t id) -> protocol::InventoryItem* {
        auto it=protocol::FindInventoryPosition(character->inventory,id);
        return it != character->inventory.end() && it->id == id ? &*it : nullptr;
    };
    ItemEnforceMixInput input;
    input.mode=request.mode;
    if (const auto wallet=find(character->currencyItemId)) {
        input.walletPresent=true;
        input.walletQuantity=SignedRecipeQuantity(wallet->quantity);
    }
    for (std::size_t i=0;i<input.items.size();++i) {
        auto& object=input.items[i];
        object.id=request.items[i];
        if (const auto item=find(object.id)) {
            object.found=true;
            object.index=item->index;
            object.quantity=SignedRecipeQuantity(item->quantity);
            object.info=item->info;
            object.definition=itemDefinitions_.Find(item->index,config_.country).enforceMix;
            object.unsupportedOperand=!item->SupportsGenericItemOperations();
        }
    }
    const auto plan=BeginItemEnforceMix(input,[this] { return random_.Next(); });
    bool queued=true;
    const auto result=[&](Result value) {
        const auto frame=protocol::EncodeItemEnforceMixResult(value);
        queued=QueueOutput(client,frame.data(),static_cast<DWORD>(frame.size()),true) && queued;
    };
    const auto logRefusal=[&] {
        const auto name=mix ? "MixItem()" : "EnforceItem()";
        if (plan.refusal == Refusal::Money) {
            log_.Add(CLog::Error,"%s PID(%d) Not Enough Money ",name,static_cast<int>(owner));
        } else if (plan.refusal == Refusal::MissingTarget) {
            log_.Add(CLog::Error,"%s PID(%d) ItemIndex(%d) ",name,static_cast<int>(owner),
                static_cast<int>(request.items[0]));
        } else {
            std::size_t position=1;
            if (plan.refusal == Refusal::MissingArmor) position=2;
            else if (plan.refusal == Refusal::MissingOptionA) position=3;
            else if (plan.refusal == Refusal::MissingOptionB) position=mix ? 4u : 3u; // Original's alternate diagnostic uses optionA.
            else if (plan.refusal != Refusal::MissingReagent && plan.refusal != Refusal::ReagentQuantity) return;
            log_.Add(CLog::Error,"%s PID(%d) ItemIID(%d) ",name,static_cast<int>(owner),
                static_cast<int>(request.items[position]));
        }
    };
    if (plan.outcome == Outcome::Ignored) return true;
    if (plan.outcome == Outcome::Refused) {
        logRefusal();result(Result::Refused);return queued;
    }
    // Profile ownership survives private output and family callbacks. The
    // Original borrows item pointers under its inventory lock; reacquire vector
    // positions after every mutation instead of retaining invalid iterators.
    const auto debit=[&](std::uint32_t id,std::uint32_t amount) {
        if (!current()) return false;
        if (!find(id)) {
            log_.Add(CLog::Error,"Item recipe aliased ownership is unresolved. (pid:%d, iid:%d)",
                static_cast<int>(owner),static_cast<int>(id));
            return false;
        }
        queued=ConsumeOwnedItem(client,id,amount,protocol::main_to_db::itemEnforceMix::consumeReason) && queued;
        return current();
    };
    const auto fee=[&] {
        // Use the actual wallet after preceding callbacks. An aliased currency
        // ingredient can clear it; Original's null dereference is not emulated.
        return debit(character->currencyItemId,plan.fee);
    };
    const auto target=[&]() -> protocol::InventoryItem* { return find(request.items[0]); };
    if (plan.outcome == Outcome::Failed) {
        if (!fee() || !debit(request.items[3],1) ||
            ((mix || request.mode == Mode::AlternateEnforce) && !debit(request.items[4],1))) return false;
        if (!mix) result(Result::Failed);
        auto item=target();
        if (!item || (!item->weapon.present && !item->armor.present)) {
            log_.Add(CLog::Error,"Item recipe target endurance layout is unresolved. (pid:%d)",static_cast<int>(owner));
            return false;
        }
        const auto endurance=item->weapon.present ? item->weapon.currentEndurance : item->armor.currentEndurance;
        const auto damage=FinishItemEnforceMixFailure(endurance,[this] { return random_.Next(); });
        const auto notice=protocol::EncodeItemEnduranceNotice(item->id,
            static_cast<std::uint8_t>(damage.destroyed ? 0 : damage.endurance));
        queued=QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true) && queued;
        if (!current()) return false;
        if (damage.destroyed) {
            if (!item->weapon.present) {
                //46E1B0/46F350 read Special/Scale beyond the armor allocation
                //for these hardcoded weapon metadata words. Do not invent zeros.
                log_.Add(CLog::Error,"Item recipe armor destruction metadata is unresolved. (pid:%d)",static_cast<int>(owner));
                return false;
            }
            database_.PersistItemDeletion(owner,*item,protocol::main_to_db::itemEnforceMix::consumeReason,
                protocol::MakeItemDestructionMetadata(*item));
            item->weapon.currentEndurance=0;
            item->invalidated=true;
            // Direct411780 does not45D140: retain the map-owned row and Num.
        } else {
            if (item->weapon.present) item->weapon.currentEndurance=static_cast<std::uint8_t>(damage.endurance);
            else item->armor.currentEndurance=static_cast<std::uint8_t>(damage.endurance);
            database_.PersistItemEndurance(item->id,owner,static_cast<std::uint8_t>(damage.endurance));
        }
        if (mix) result(Result::Failed);
        return queued;
    }
    if (!mix) {
        auto item=target();
        if (!item) return false;
        database_.ClearEnforceItemInfo(item->id,owner,protocol::item_enforce_info::options);
        item->info=plan.firstClearInfo;
        if (plan.outcome == Outcome::PartialRefusal) {
            // This diagnostic follows the already-issued clear, before debits.
            const auto selected=input.items[3].index == 904 || input.items[3].index == 905 ?
                input.items[3].index : input.items[4].index;
            log_.Add(CLog::Error,selected == 904 ?
                "Enforce item \xBD\xC5\xBA\xF1\xBC\xAE without ITEM_MIX_LEVEL2 PID(%d) " :
                "Enforce item \xC7\xF7\xB8\xB6\xBC\xAE without ITEM_MIX_LEVEL2 PID(%d) ",static_cast<int>(owner));
            result(Result::Refused);return queued;
        }
        if (plan.clearLevel1) database_.ClearEnforceItemInfo(item->id,owner,protocol::item_enforce_info::level1);
        item->info=plan.finalInfo;
        if (!debit(request.items[1],plan.reagentQuantity) || !debit(request.items[2],1) || !fee() ||
            !debit(request.items[3],1) || (request.mode == Mode::AlternateEnforce && !debit(request.items[4],1))) return false;
        item=target();
        if (!item || (!item->weapon.present && !item->armor.present)) {
            log_.Add(CLog::Error,"Enforce target packed layout is unresolved. (pid:%d)",static_cast<int>(owner));
            return false;
        }
        database_.SetEnforceItemInfo(*item,owner);
        const auto notice=protocol::EncodeEnforceItemNotice(*item);
        queued=QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true) && queued;
        return queued;
    }
    if (!debit(request.items[1],plan.reagentQuantity) || !debit(request.items[2],1) ||
        !debit(request.items[3],1) || !debit(request.items[4],1) || !fee()) return false;
    protocol::InventoryItem reward{};
    const GeneratedItemRequest create{plan.rewardIndex,0,1,-1};
    const auto created=CreateGeneratedItem(itemDefinitions_,config_.country,config_.itemVersion,create,reward);
    if (created != GeneratedItemStatus::Created) {
        log_.Add(CLog::Error,"MixItem() insert item Null error [PID (%d)] ",static_cast<int>(owner));
        return queued; // Known factory refusal occurs after all five debits, without refund.
    }
    const auto old=target();
    if (!old) return false;
    const auto oldInfo=old->info;
    const auto prefix=itemDefinitions_.FindPrefix(*old);
    const auto address=static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(prefix));
    const auto copy=CopyMixRewardFields(*old,reward,address);
    if (copy.sourceLayoutGap || copy.rewardLayoutGap) {
        log_.Add(CLog::Error,"MixItem() legacy weapon-layout projection is unresolved [PID (%d)]",static_cast<int>(owner));
        return false;
    }
    for (std::size_t i=0;i<copy.count;++i) database_.WriteMixItemMetadata(copy.writes[i],owner);
    std::uint32_t insertedId=0;
    if (InsertOwnedItem(client,reward,protocol::main_to_db::itemEnforceMix::rewardReason,queued,false,&insertedId) != 1) {
        log_.Add(CLog::Error,"MixItem() item insert error [PID (%d)] [Index (%d)]",
            static_cast<int>(owner),plan.rewardIndex);
        return queued;
    }
    if (!current()) return false;
    if (const auto inserted=find(insertedId)) {
        if (inserted->info != oldInfo) database_.SetEnforceItemInfo(*inserted,owner);
    }
    if (!debit(request.items[0],1)) return false;
    return queued;
}
} // namespace mainsvrt
