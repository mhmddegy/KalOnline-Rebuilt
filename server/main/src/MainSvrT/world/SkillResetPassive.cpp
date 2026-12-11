#include "mainsvrt/world/SkillReset.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include <cstring>
namespace mainsvrt { namespace {
using I=std::int32_t;using U=std::uint32_t;
I Bits(U x) noexcept{I result;std::memcpy(&result,&x,sizeof result);return result;}
I Add(I a,I b) noexcept{return Bits(static_cast<U>(a)+static_cast<U>(b));}
I Sub(I a,I b) noexcept{return Bits(static_cast<U>(a)-static_cast<U>(b));}
I Mul(I a,I b) noexcept{return Bits(static_cast<U>(a)*static_cast<U>(b));}
}
bool ProjectSkillResetPassive(SkillResetPassive passive,I rank,std::uint8_t characterClass,I health,SkillResetPassiveProjection& output) noexcept
{
    SkillResetPassiveProjection result;auto& c=result.external.combat;
    switch(passive) {
    case SkillResetPassive::None:break;
    case SkillResetPassive::Resting:result.restingRank=rank;break;
    case SkillResetPassive::ArcherHit:c.hit=Mul(2,rank);break;
    case SkillResetPassive::AbsoluteAndPercent31:result.external.absoluteInternal31=rank;result.external.percentInternal31=rank<10?rank:10;break;
    case SkillResetPassive::Fixed80Internal31:result.external.absoluteInternal31=80;break;
    case SkillResetPassive::Fixed20Internal31:result.external.absoluteInternal31=20;break;
    case SkillResetPassive::Mage12:result.mageChannels[0]=rank;break;
    case SkillResetPassive::Mage13:result.mageChannels[1]=rank;break;
    case SkillResetPassive::Mage14:result.mageChannels[2]=rank;break;
    case SkillResetPassive::KnightPhysical:c.hit=rank/2;c.minimumPhysical=c.maximumPhysical=Add(rank/2,1);break;
    case SkillResetPassive::ArcherPhysical:c.minimumPhysical=rank/2;c.maximumPhysical=rank;break;
    case SkillResetPassive::ArcherBlocking:result.blocking=Add(rank,7);break;
    case SkillResetPassive::KnightBlocking:result.blocking=rank;break;
    case SkillResetPassive::Vitality: {
        constexpr I divisors[]{10,14,13};if(characterClass>=3)return false;
        const I source=Mul(Mul(2,health),health)/divisors[characterClass];
        result.external.flatMaximumHp=Mul(source,Add(Mul(10,rank),14))/100;break;
    }
    default:return false;
    }
    output=result;return true;
}
void AddSkillResetProjection(PlayerModifierExternalChannels& target,const PlayerModifierExternalChannels& delta,bool add) noexcept
{
    const auto combine=add?Add:Sub;
    target.combat.hit=combine(target.combat.hit,delta.combat.hit);
    target.combat.minimumPhysical=combine(target.combat.minimumPhysical,delta.combat.minimumPhysical);
    target.combat.maximumPhysical=combine(target.combat.maximumPhysical,delta.combat.maximumPhysical);
    target.flatMaximumHp=combine(target.flatMaximumHp,delta.flatMaximumHp);
    target.absoluteInternal31=combine(target.absoluteInternal31,delta.absoluteInternal31);
    target.percentInternal31=combine(target.percentInternal31,delta.percentInternal31);
}
void AddSkillResetProjection(SkillResetPassiveProjection& target,const SkillResetPassiveProjection& delta,bool add) noexcept
{
    AddSkillResetProjection(target.external,delta.external,add);const auto combine=add?Add:Sub;
    target.blocking=combine(target.blocking,delta.blocking);target.restingRank=combine(target.restingRank,delta.restingRank);
    for(std::size_t i=0;i<target.mageChannels.size();++i)target.mageChannels[i]=combine(target.mageChannels[i],delta.mageChannels[i]);
}
SkillResetState CaptureSkillResetState(const CharacterProfile& profile,const CSkillDefinitions& definitions)
{
    SkillResetState state;state.characterClass=profile.characterClass;state.specialty=profile.properties.specialty;
    state.level=profile.properties.level;state.points=profile.properties.skillPoints;
    state.mageCorePrototype=definitions.Find(profile.characterClass,4)!=nullptr;
    for(const auto& skill:profile.skills) {
        if(skill.index>=skill_reset::slotCount||!FindSkillResetPrototype(profile.characterClass,skill.index))continue;
        const auto* definition=definitions.Find(profile.characterClass,skill.index);
        state.slots[skill.index]={true,skill.level,definition?definition->redistribute:0};
    }
    return state;
}

SkillResetPassiveProjection ProjectRegisteredSkillPassives(const CharacterProfile& profile) noexcept
{
    SkillResetPassiveProjection result;std::array<bool,skill_reset::slotCount> seen{};
    // Last registration wins; duplicate raw load rows are not additional objects.
    for(auto current=profile.skills.rbegin();current!=profile.skills.rend();++current) {
        if(current->index>=skill_reset::slotCount||seen[current->index])continue;
        seen[current->index]=true;const auto* prototype=FindSkillResetPrototype(profile.characterClass,current->index);
        if(!prototype)continue;
        const auto p=prototype->passive;const auto sources=profile.statRespec.passiveSources;
        if((p==SkillResetPassive::KnightPhysical&&!(sources&stat_respec::knightSource))||
           (p==SkillResetPassive::ArcherPhysical&&!(sources&stat_respec::archerSource))||
           (p==SkillResetPassive::Vitality&&!(sources&stat_respec::vitalitySource))||
           (p==SkillResetPassive::ArcherHit&&!(sources&stat_respec::archerHitSource)))continue;
        SkillResetPassiveProjection value;
        if(ProjectSkillResetPassive(p,current->level,profile.characterClass,profile.properties.health,value))AddSkillResetProjection(result,value,true);
    }
    AddSkillResetProjection(result,profile.skillResetAdjustment,true);return result;
}
} // namespace mainsvrt
