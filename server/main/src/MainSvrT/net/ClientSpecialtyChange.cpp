#include "ClientConnection.h"
#include "mainsvrt/world/SpecialtyChange.h"
#include "mainsvrt/protocol/SpecialtyChange.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/system/Log.h"
#include <new>
namespace mainsvrt {
bool CClientListener::HandleSpecialtyChange(Connection& client,std::uint8_t row,const std::uint8_t* data,std::size_t size)
{
    const auto character=client.loadedCharacter;if(!character)return true;
    auto& profile=*character;std::uint8_t selector=0;
    if(!protocol::DecodeSpecialtyChange(row,data,size,selector))return true;
    const auto reject=[&]{
        const auto packet=protocol::EncodeSpecialtyChangeResult(protocol::main_to_client::specialty_change::Result::Rejected);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    SpecialtyChangeSelection selected;
    if(!SelectSpecialtyChange(profile.properties.level,profile.properties.specialty,profile.characterClass,
        selector,profile.inventory,selected))return reject();
    SkillResetPlan plan;
    try {
        plan=PlanSpecialtyChangeSkills(CaptureSkillResetState(profile,skillDefinitions_),selected.specialty);
        if(plan.status!=SkillResetStatus::Ready){
            log_.Add(CLog::Error,"C2S59 specialty reset plan unavailable PID(%u) Class(%u) Status(%u)",
                client.characterId,static_cast<unsigned>(profile.characterClass),static_cast<unsigned>(plan.status));
            return false;
        }
        profile.skills.reserve(profile.skills.size()+skill_reset::slotCount);
    }catch(const std::bad_alloc&){return false;}
    //The normal entered dispatcher keeps the listener state lock throughout.
    //Re-find the actual first owned657 for the locked consumption, preserving
    //the original check-then-recheck rather than dereferencing an old item.
    std::uint32_t current=0;
    if(!SelectSpecialtyChangeScroll(profile.inventory,current))return reject();
    bool queued=ConsumeOwnedItem(client,current,1,protocol::main_to_db::specialty_change::itemReason);
    //Network queue failure does not roll back a successful original family
    //callback. Keep all remaining state and writer attempts in original order.
    profile.properties.specialty=selected.specialty;
    queued=ApplySkillResetPlan(client,plan)&&queued;
    const auto changed=protocol::EncodeSpecialtyChanged(selected.specialty);
    queued=QueueOutput(client,changed.data(),static_cast<DWORD>(changed.size()),true)&&queued;
    //Exact Main producer: mask8/16, independently of live7/11. MatchingOriginal
    //Data15 SQL/audit semantics remain a separate unverified consumer contract.
    queued=database_.ChangeSpecialty(client.characterId,selected.databaseMask)&&queued;
    const auto result=protocol::EncodeSpecialtyChangeResult(protocol::main_to_client::specialty_change::Result::Success);
    queued=QueueOutput(client,result.data(),static_cast<DWORD>(result.size()),true)&&queued;
    const auto action=protocol::EncodeSpecialtyChangeAction(client.worldCharacterId);const auto& p=profile.properties;
    return BroadcastPlayerSightPacket(client,action.data(),static_cast<DWORD>(action.size()),p.x,p.y)&&queued;
}
}
