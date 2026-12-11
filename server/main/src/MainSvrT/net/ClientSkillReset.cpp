#include "ClientConnection.h"
#include "mainsvrt/world/SkillReset.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/SkillReset.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/system/Log.h"
#include <algorithm>
#include <cstring>
#include <new>
namespace mainsvrt { namespace {
using I=std::int32_t;using U=std::uint32_t;
I Bits(U x) noexcept{I result;std::memcpy(&result,&x,sizeof result);return result;}
I Add(I a,I b) noexcept{return Bits(static_cast<U>(a)+static_cast<U>(b));}
I Sub(I a,I b) noexcept{return Bits(static_cast<U>(a)-static_cast<U>(b));}
const protocol::InventoryItem* Scroll(const CharacterProfile& profile,bool bulk,std::uint8_t index)
{
    const std::array<std::uint16_t,2> templates{{bulk?skill_reset::bulkScroll:skill_reset::primaryScroll,skill_reset::alternateScroll}};
    const std::size_t count=bulk||index==4?1:2;
    for(std::size_t n=0;n<count;++n) {
        const protocol::InventoryItem* first=nullptr;
        for(const auto& item:profile.inventory)
            if(item.SupportsGenericItemOperations()&&item.index==templates[n]&&Bits(item.quantity)>=1&&
                (!first||Bits(item.id)<Bits(first->id)))first=&item;
        if(first)return first;
    }
    return nullptr;
}
bool AutomaticRulesSupported(const SkillResetPlan& plan,const CSkillDefinitions& definitions)
{
    using K=SkillResetEventKind;
    for(const auto& e:plan.events) {
        if(e.kind!=K::AutomaticLearn&&e.kind!=K::AutomaticUpgrade)continue;
        const auto* definition=definitions.Find(plan.explicitState.characterClass,e.index);
        if(!definition)continue; //Unconfigured prototype has no compatible specialty mask.
        const bool upgrade=e.kind==K::AutomaticUpgrade;
        if(CSkillDefinitions::ProgressionFor(plan.explicitState.characterClass,e.index,upgrade)==CSkillDefinitions::Progression::Unsupported)
            return false; //Custom gates remain an explicit domain, not a fake generic rule.
    }
    return true;
}
void Assign(CharacterProfile& profile,const SkillResetEvent& e)
{
    const auto position=protocol::FindPersistedSkillSlot(profile.skills,e.index);
    const auto* prototype=FindSkillResetPrototype(profile.characterClass,e.index);
    if(prototype) {
        SkillResetPassiveProjection old,newValue;
        if(position!=profile.skills.size())ProjectSkillResetPassive(prototype->passive,profile.skills[position].level,profile.characterClass,profile.properties.health,old);
        if(e.present)ProjectSkillResetPassive(prototype->passive,e.rank,profile.characterClass,profile.properties.health,newValue);
        // Preserve the callback's raw result when its owning slot disappears.
        AddSkillResetProjection(profile.skillResetAdjustment,old,true);
        AddSkillResetProjection(profile.skillResetAdjustment,newValue,false);
    }
    auto& skills=profile.skills;
    skills.erase(std::remove_if(skills.begin(),skills.end(),[&](const protocol::PersistedSkill& s){return s.index==e.index;}),skills.end());
    if(e.present)skills.push_back({e.index,e.rank});else profile.skillDeadlines[e.index]=0;
    profile.RefreshModifierSources();
}
} // namespace

bool CClientListener::ApplySkillResetPassive(Connection& client,const SkillResetEvent& event)
{
    const auto character=client.loadedCharacter;if(!character)return false;auto& p=*character;
    SkillResetPassiveProjection old,next;
    if(!event.initialApply&&!ProjectSkillResetPassive(event.passive,event.oldRank,p.characterClass,p.properties.health,old))return false;
    if(!ProjectSkillResetPassive(event.passive,event.rank,p.characterClass,p.properties.health,next))return false;
    if(event.passive==SkillResetPassive::None)return true; //Actual4488D0 stub changes nothing.
    if(!p.EnsureModifierState())return false;
    // Callback first removes all old raw fields, then invokes each new absolute
    // producer in recovered order. The rank field is still old until Assign.
    AddSkillResetProjection(p.skillResetAdjustment,old,false);p.RefreshModifierSources();
    p.blocking=Add(p.blocking,Sub(next.blocking,old.blocking));
    bool queued=true;
    const auto notice=[&](std::uint8_t property,I value){
        const auto frame=protocol::EncodePropertyWord(property,static_cast<std::uint16_t>(value));
        queued=QueueOutput(client,frame.data(),static_cast<DWORD>(frame.size()),true)&&queued;
    };
    auto& c=p.skillResetAdjustment.external.combat;
    switch(event.passive) {
    case SkillResetPassive::KnightPhysical:
        c.hit=Add(c.hit,next.external.combat.hit);p.RefreshModifierSources();notice(protocol::character_property::hit,p.PhysicalAttack().hit);
        c.maximumPhysical=Add(c.maximumPhysical,next.external.combat.maximumPhysical);p.RefreshModifierSources();notice(protocol::character_property::maximumPhysicalAttack,p.PhysicalAttack().maximumAttack);
        c.minimumPhysical=Add(c.minimumPhysical,next.external.combat.minimumPhysical);p.RefreshModifierSources();notice(protocol::character_property::minimumPhysicalAttack,p.PhysicalAttack().minimumAttack);break;
    case SkillResetPassive::ArcherPhysical:
        c.maximumPhysical=Add(c.maximumPhysical,next.external.combat.maximumPhysical);p.RefreshModifierSources();notice(protocol::character_property::maximumPhysicalAttack,p.PhysicalAttack().maximumAttack);
        c.minimumPhysical=Add(c.minimumPhysical,next.external.combat.minimumPhysical);p.RefreshModifierSources();notice(protocol::character_property::minimumPhysicalAttack,p.PhysicalAttack().minimumAttack);break;
    case SkillResetPassive::ArcherHit:
        c.hit=Add(c.hit,next.external.combat.hit);p.RefreshModifierSources();notice(protocol::character_property::hit,p.PhysicalAttack().hit);break;
    case SkillResetPassive::Vitality: {
        p.skillResetAdjustment.external.flatMaximumHp=Add(p.skillResetAdjustment.external.flatMaximumHp,next.external.flatMaximumHp);
        p.RefreshModifierSources();const auto maximum=p.MaximumHp();
        if(Bits(p.properties.currentHp)>Bits(maximum))p.properties.currentHp=maximum;
        p.modifiers.SetCurrentVitals(Bits(p.properties.currentHp),Bits(p.properties.currentMp));
        const auto packet=protocol::EncodeMaximumHpNotice(p.properties.currentHp,maximum);
        queued=QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true)&&queued;
        queued=QueuePartyMemberHealth(client,maximum)&&queued;break;
    }
    default:
        //All remaining captured callbacks are silent raw scalar updates, not
        //zero stubs: Internal31 absolute/percent/fixed, blocking, resting,
        //Mage12/13/14. No invented client notice or downstream spell policy.
        AddSkillResetProjection(p.skillResetAdjustment,next,true);p.RefreshModifierSources();break;
    }
    return queued;
}

bool CClientListener::ApplySkillResetPlan(Connection& client,const SkillResetPlan& plan)
{
    const auto character=client.loadedCharacter;if(!character)return false;auto& profile=*character;
    bool queued=true;
    using K=SkillResetEventKind;
    for(const auto& e:plan.events) {
        switch(e.kind) {
        case K::PassiveUpdate:queued=ApplySkillResetPassive(client,e)&&queued;break;
        case K::Points: {
            profile.properties.skillPoints=e.points;
            const auto packet=protocol::EncodePropertyWord(protocol::character_property::unspentSkillPoints,static_cast<std::uint16_t>(e.points));
            queued=QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true)&&queued;break;
        }
        case K::AssignRank:Assign(profile,e);break;
        case K::ResetNotice: {
            using M=protocol::main_to_client::skill_reset::NoticeMode;
            const auto packet=protocol::EncodeSkillResetNotice(e.index,e.forced?M::Forced:M::Refunded);
            queued=QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true)&&queued;break;
        }
        case K::PersistReset:database_.ResetSkill(client.characterId,e.index,e.rank,e.points);break;
        case K::GrantNotice: {
            profile.skillDeadlines[e.index]=0;
            const auto packet=protocol::EncodeSkillUpdate(e.index,e.rank);
            queued=QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true)&&queued;break;
        }
        case K::PersistLearn:database_.LearnSkill(client.characterId,e.index,static_cast<std::uint16_t>(e.points));break;
        case K::AutomaticLearn:case K::AutomaticUpgrade:
            queued=HandleSkillProgression(client,e.index,e.kind==K::AutomaticUpgrade,true)&&queued;break;
        case K::OccupationLevelDiagnostic:
            log_.Add(CLog::Error,"CPlayerSkill::ChangeOccupationAutoLearnSkill()  not enough Level(%d)",plan.explicitState.level);break;
        }
    }
    return queued;
}

bool CClientListener::HandleSkillReset(Connection& client,bool bulk,std::uint8_t row,const std::uint8_t* data,std::size_t size)
{
    const auto character=client.loadedCharacter;if(!character)return true;auto& profile=*character;
    std::uint8_t index=0;
    if(!bulk&&!protocol::DecodeIndividualSkillReset(row,data,size,index))return true;
    const auto state=CaptureSkillResetState(profile,skillDefinitions_);
    if(!bulk&&!CanRequestIndividualSkillReset(state,index))return true;
    const auto* source=Scroll(profile,bulk,index);
    if(!source) {
        if(!bulk)return true;
        const auto packet=protocol::EncodeBulkSkillResetResult(protocol::main_to_client::skill_reset::Result::MissingScroll);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    const auto sourceId=source->id;SkillResetPlan plan;
    try {
        plan=PlanSkillReset(state,bulk?SkillResetKind::Bulk:SkillResetKind::Individual,index);
        //Original unsafe specialty4 saved-pointer reuse and missing Mage4 are
        //explicit unsupported branches. Do not simulate an intended repair.
        if(plan.status!=SkillResetStatus::Ready||!AutomaticRulesSupported(plan,skillDefinitions_))return true;
        profile.skills.reserve(profile.skills.size()+skill_reset::slotCount);
    }catch(const std::bad_alloc&){return false;}
    //Listener lock supplies this runtime's state serialization. Original60 also
    //takes player+396 around consume/reset/results. Shared profile survives all
    //output callbacks; source is re-found by the normal owned item producer.
    bool queued=ConsumeOwnedItem(client,sourceId,1,protocol::main_to_db::skill_reset::itemReason);
    queued=ApplySkillResetPlan(client,plan)&&queued;
    if(bulk) {
        const auto result=protocol::EncodeBulkSkillResetResult(protocol::main_to_client::skill_reset::Result::Success);
        queued=QueueOutput(client,result.data(),static_cast<DWORD>(result.size()),true)&&queued;
        const auto action=protocol::EncodeBulkSkillResetAction(client.worldCharacterId);const auto& p=profile.properties;
        queued=BroadcastPlayerSightPacket(client,action.data(),static_cast<DWORD>(action.size()),p.x,p.y)&&queued;
    }
    return queued;
}
} // namespace mainsvrt
