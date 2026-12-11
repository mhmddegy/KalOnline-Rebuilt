#include "mainsvrt/world/SkillReset.h"
#include <cstring>
namespace mainsvrt { namespace {
using I=std::int32_t;using U=std::uint32_t;
I Bits(U value) noexcept {I result;std::memcpy(&result,&value,sizeof result);return result;}
I Add(I a,I b) noexcept {return Bits(static_cast<U>(a)+static_cast<U>(b));}
I Sub(I a,I b) noexcept {return Bits(static_cast<U>(a)-static_cast<U>(b));}
struct Planner {
    SkillResetPlan plan;
    explicit Planner(const SkillResetState& state){plan.explicitState=state;plan.status=SkillResetStatus::Ready;}
    void Event(SkillResetEventKind kind,std::uint8_t index=0,I rank=0,I old=0,bool forced=false,bool present=false,bool initial=false)
    {
        SkillResetEvent e;e.kind=kind;e.index=index;e.rank=rank;e.oldRank=old;e.forced=forced;e.present=present;e.initialApply=initial;
        e.points=plan.explicitState.points;
        const auto* prototype=FindSkillResetPrototype(plan.explicitState.characterClass,index);
        if(prototype)e.passive=prototype->passive;
        plan.events.push_back(e);
    }
    bool Force(std::uint8_t index,bool refund)
    {
        auto& state=plan.explicitState;auto& slot=state.slots[index];
        if(!slot.present)return false;
        const I old=slot.rank,baseline=SkillResetBaseline(state.characterClass,index);
        Event(SkillResetEventKind::PassiveUpdate,index,baseline,old);
        if(refund){state.points=Add(state.points,Sub(old,baseline));Event(SkillResetEventKind::Points,index);}
        slot.rank=baseline;slot.present=baseline!=0;
        Event(SkillResetEventKind::AssignRank,index,baseline,old,false,slot.present);
        Event(SkillResetEventKind::ResetNotice,index,baseline,old,!refund);
        Event(SkillResetEventKind::PersistReset,index,baseline,old,!refund);
        return !slot.present;
    }
    void MageCore()
    {
        auto& state=plan.explicitState;const I old=state.slots[4].rank;
        state.points=Add(state.points,Sub(old,1));Event(SkillResetEventKind::Points,4);
        Force(4,false);
        if(!state.mageCorePrototype)return;
        Event(SkillResetEventKind::PassiveUpdate,4,1,1,false,true,true);
        state.slots[4].present=true;state.slots[4].rank=1;
        Event(SkillResetEventKind::AssignRank,4,1,1,false,true);
        Event(SkillResetEventKind::GrantNotice,4,1);
        Event(SkillResetEventKind::PersistLearn,4,1);
    }
    void Remove(std::uint8_t index)
    {
        auto& state=plan.explicitState;if(!state.slots[index].present)return;
        const auto* prototype=FindSkillResetPrototype(state.characterClass,index);
        if(!prototype){plan.status=SkillResetStatus::UnsupportedPrototype;return;}
        if(prototype->mageCore) {
            MageCore();
            if(!state.mageCorePrototype)return;
            for(std::uint8_t n=0;n<prototype->dependentCount;++n)Remove(prototype->dependents[n]);
            return;
        }
        if(!prototype->specialtyFourDependency||(state.characterClass==0&&(state.specialty&4)))
            for(std::uint8_t n=0;n<prototype->dependentCount;++n)Remove(prototype->dependents[n]);
        Force(index,true);
    }
    void Automatic(std::uint8_t index,bool upgrade)
    {Event(upgrade?SkillResetEventKind::AutomaticUpgrade:SkillResetEventKind::AutomaticLearn,index);}
    void Level(I level)
    {
        const auto& s=plan.explicitState;
        if(s.specialty>3) {
            if(level==55||level==60||level==65||level==70)Automatic(30,true);
            if(s.characterClass==1&&(s.specialty&8)&&level==59)Automatic(61,false);
            if(s.characterClass==0&&(s.specialty&8)) {
                if(level==56||level==62||level==70)Automatic(18,true);
                if(level==53||level==62)Automatic(14,true);
                if(level==59)Automatic(35,false);
                if(level==69)Automatic(35,true);
            }
        } else if(s.characterClass==0) {
            if(level==15)Automatic(14,false);
            if(level==18)Automatic(4,false);
            if(level==25)Automatic(15,false);
        } else if(s.characterClass==1) {
            if(level==25)Automatic(5,false);
            if(level==35)Automatic(18,false);
            if(level==40)Automatic(19,false);
            if(level==45)Automatic(20,false);
            if(level==50)Automatic(21,false);
        } else {
            if(level==25)Automatic(15,false);
            if(level==35||level==40||level==45||level==50)Automatic(7,true);
        }
    }
    void Occupation()
    {
        const auto& s=plan.explicitState;
        if(s.specialty==3) {
            if(s.level<30){Event(SkillResetEventKind::OccupationLevelDiagnostic);return;}
            Automatic(11,true);Automatic(s.characterClass==0?6:s.characterClass==1?17:7,false);
            for(I level=31;level<=50;++level)Level(level);
        } else if(s.specialty>3) {
            if(s.level<50){Event(SkillResetEventKind::OccupationLevelDiagnostic);return;}
            Automatic(30,false);if(s.characterClass==0&&(s.specialty&8))Automatic(18,false);
            for(std::int64_t level=51;level<=s.level;++level)Level(static_cast<I>(level));
        }
    }
};
} // namespace
I SkillResetBaseline(std::uint8_t characterClass,std::uint8_t index) noexcept
{
    if(characterClass==0&&(index==4||index==6||index==14))return 1;
    return characterClass==1&&index==4?1:0;
}
bool CanRequestIndividualSkillReset(const SkillResetState& state,std::uint8_t index) noexcept
{
    return index<skill_reset::slotCount&&state.slots[index].present&&(index==4||state.slots[index].redistribute!=0);
}
SkillResetPlan PlanQuestOccupation(const SkillResetState& state)
{
    Planner p(state);
    if(state.characterClass>=3)p.plan.status=SkillResetStatus::UnsupportedClass;
    else p.Occupation();
    return p.plan;
}
SkillResetPlan PlanQuestRedistribution(const SkillResetState& state)
{
    Planner p(state);
    if(state.characterClass>=3)p.plan.status=SkillResetStatus::UnsupportedClass;
    else for(std::uint8_t n=0;n<skill_reset::slotCount;++n)
        if(p.plan.explicitState.slots[n].present&&p.plan.explicitState.slots[n].redistribute!=0)p.Remove(n);
    if(p.plan.status!=SkillResetStatus::Ready){p.plan.events.clear();p.plan.explicitState=state;}
    return p.plan;
}
SkillResetPlan PlanSkillReset(const SkillResetState& state,SkillResetKind kind,std::uint8_t index)
{
    Planner p(state);
    if(state.characterClass>=3)p.plan.status=SkillResetStatus::UnsupportedClass;
    else if(kind==SkillResetKind::Bulk&&state.characterClass==0&&(state.specialty&4))p.plan.status=SkillResetStatus::UnsupportedSpecialtyFour;
    else if(kind==SkillResetKind::Bulk&&state.characterClass==1&&!state.slots[4].present)p.plan.status=SkillResetStatus::MissingMageCore;
    else if(kind==SkillResetKind::Individual) {
        if(CanRequestIndividualSkillReset(state,index))p.Remove(index);else p.plan.status=SkillResetStatus::Quiet;
    } else {
        for(std::uint8_t n=0;n<skill_reset::slotCount;++n)
            if(p.plan.explicitState.slots[n].present&&p.plan.explicitState.slots[n].redistribute!=0)p.Remove(n);
        if(kind==SkillResetKind::SpecialtyChange) {
            //4803E0 uses the already-updated specialty and has no Mage4 postpass.
            if(state.characterClass==0&&(state.specialty&4)) {
                p.Force(18,false);p.Force(35,false);
            } else if(state.characterClass==1&&(state.specialty&4))p.Force(61,false);
        } else if(state.characterClass==1) {
            p.MageCore();
            if((state.specialty&4)&&p.plan.explicitState.slots[61].present)p.Force(61,false);
        }
        p.Occupation();
    }
    if(p.plan.status!=SkillResetStatus::Ready){p.plan.events.clear();p.plan.explicitState=state;}
    return p.plan;
}
} // namespace mainsvrt
