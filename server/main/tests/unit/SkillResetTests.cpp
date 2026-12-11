#include "mainsvrt/world/SkillReset.h"
#include "mainsvrt/world/ItemGroups.h"
#include "mainsvrt/protocol/SkillReset.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/MageFire.h"
#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include <array>
#include <climits>
#include <cstdio>
#include <vector>
namespace {
using namespace mainsvrt;
using K=SkillResetEventKind;
bool Check(bool condition,const char* message)
{if(!condition)std::fprintf(stderr,"Skill reset: %s\n",message);return condition;}
SkillResetState State(std::uint8_t characterClass=0)
{SkillResetState s;s.characterClass=characterClass;s.specialty=1;s.level=2;s.points=5;return s;}
std::vector<SkillResetEvent> Events(const SkillResetPlan& p,K kind)
{std::vector<SkillResetEvent> result;for(const auto& e:p.events)if(e.kind==kind)result.push_back(e);return result;}
bool NeutralAndBaselines()
{
    auto s=State();s.slots[0]={true,3,1};s.slots[1]={true,2,0};
    const auto p=PlanSkillReset(s,SkillResetKind::Bulk);
    const std::array<K,5> expected{{K::PassiveUpdate,K::Points,K::AssignRank,K::ResetNotice,K::PersistReset}};
    if(!Check(p.status==SkillResetStatus::Ready&&p.events.size()==expected.size(),"bulk eligibility and ordered event count"))return false;
    for(std::size_t i=0;i<expected.size();++i)if(!Check(p.events[i].kind==expected[i],"passive before refund before assign/notice/write"))return false;
    if(!Check(p.explicitState.points==8&&!p.explicitState.slots[0].present&&p.explicitState.slots[1].rank==2&&s.slots[0].rank==3,"pure plan preserves input; only flagged slot resets"))return false;
    if(!Check(PlanSkillReset(s,SkillResetKind::Individual,1).status==SkillResetStatus::Quiet,"redistribute0 quiet")||
       !Check(PlanSkillReset(s,SkillResetKind::Individual,84).status==SkillResetStatus::Quiet,"decoded index84 outside registry"))return false;
    s.slots[4]={true,3,0};
    const auto b=PlanSkillReset(s,SkillResetKind::Individual,4);
    if(!Check(b.status==SkillResetStatus::Ready&&b.explicitState.slots[4].present&&b.explicitState.slots[4].rank==1&&b.explicitState.points==7,"index4 bypass flag and retain baseline1"))return false;
    const auto writes=Events(b,K::PersistReset);
    return Check(writes.size()==1&&!writes[0].forced&&writes[0].rank==1,"notice mode0 distinct from retained rank1");
}
bool CascadesAndCatalog()
{
    auto s=State();s.slots[3]={true,2,1};s.slots[7]={true,3,0};s.slots[13]={true,4,0};
    const auto p=PlanSkillReset(s,SkillResetKind::Individual,3);const auto writes=Events(p,K::PersistReset);
    if(!Check(writes.size()==3&&writes[0].index==13&&writes[0].points==9&&writes[1].index==7&&writes[1].points==12&&writes[2].index==3&&writes[2].points==14,"depthfirst actual dependencies bypass their own flags"))return false;
    s=State();s.slots[12]={true,3,1};s.slots[36]={true,2,0};
    auto result=PlanSkillReset(s,SkillResetKind::Individual,12);
    if(!Check(result.explicitState.slots[36].present,"conditional36 skipped outside class0specialty4"))return false;
    s.specialty=4;result=PlanSkillReset(s,SkillResetKind::Individual,12);
    if(!Check(!result.explicitState.slots[36].present&&PlanSkillReset(s,SkillResetKind::Bulk).status==SkillResetStatus::UnsupportedSpecialtyFour,"individual safe callback distinct from unsupported bulk savedpointerreuse"))return false;
    unsigned count=0;std::array<bool,14> passive{};
    for(std::uint8_t c=0;c<3;++c)for(std::uint8_t i=0;i<84;++i)if(const auto* rule=FindSkillResetPrototype(c,i)){++count;passive[static_cast<std::size_t>(rule->passive)]=true;}
    if(!Check(count==152,"exact152 primary prototype catalog"))return false;
    for(const auto seen:passive)if(!Check(seen,"all14 passive identities retained"))return false;
    return true;
}
bool MageReplacement()
{
    auto s=State(1);s.slots[4]={true,3,0};s.slots[9]={true,2,0};s.slots[23]={true,2,0};
    const auto p=PlanSkillReset(s,SkillResetKind::Individual,4);const auto notices=Events(p,K::ResetNotice);const auto grants=Events(p,K::GrantNotice);
    if(!Check(p.status==SkillResetStatus::Ready&&p.explicitState.slots[4].rank==1&&p.explicitState.slots[4].present&&p.explicitState.points==11,"Mage replacement and child refunds"))return false;
    if(!Check(notices.size()==3&&notices[0].index==4&&notices[0].forced&&notices[1].index==9&&notices[2].index==23&&grants.size()==1,"Mage force then regrant then9/23"))return false;
    auto noPrototype=s;noPrototype.mageCorePrototype=false;const auto limited=PlanSkillReset(noPrototype,SkillResetKind::Individual,4);
    if(!Check(limited.status==SkillResetStatus::Ready&&limited.explicitState.points==7&&limited.explicitState.slots[9].present&&Events(limited,K::GrantNotice).empty(),"missing replacement stops before dependents, after force/refund"))return false;
    s.slots[4].redistribute=1;const auto bulk=PlanSkillReset(s,SkillResetKind::Bulk);
    return Check(Events(bulk,K::GrantNotice).size()==2,"bulk per-slot Mage callback plus separate postpass preserved")&&
        Check(PlanSkillReset(State(1),SkillResetKind::Bulk).status==SkillResetStatus::MissingMageCore,"missing Mage4 remains explicit original dereference boundary");
}
bool AutomaticAndArithmetic()
{
    auto s=State(1);s.slots[4]={true,1,0};s.specialty=3;s.level=30;const auto p=PlanSkillReset(s,SkillResetKind::Bulk);
    std::vector<std::uint8_t> indices;for(const auto& e:p.events)if(e.kind==K::AutomaticLearn||e.kind==K::AutomaticUpgrade)indices.push_back(e.index);
    if(!Check(indices==std::vector<std::uint8_t>{11,17,18,19,20,21},"specialty3 loops31..50 independent of currentlevel30"))return false;
    s=State();s.specialty=8;s.level=70;const auto high=PlanSkillReset(s,SkillResetKind::Bulk);indices.clear();for(const auto& e:high.events)indices.push_back(e.index);
    if(!Check(indices==std::vector<std::uint8_t>{30,18,14,30,18,35,30,18,14,30,35,30,18},"high occupation exact level producer order"))return false;
    s=State();s.points=1;s.slots[0]={true,INT_MAX,-1};const auto wrapped=PlanSkillReset(s,SkillResetKind::Individual,0);
    if(!Check(wrapped.explicitState.points==INT_MIN,"signedDWORD refund wrap, negative flag nonzero"))return false;
    s=State();s.points=0;s.slots[4]={true,0,0};const auto below=PlanSkillReset(s,SkillResetKind::Individual,4);
    return Check(below.explicitState.points==-1&&below.explicitState.slots[4].rank==1,"no invented belowbaseline clamp");
}
bool PassiveChannelsAndResiduals()
{
    SkillResetPassiveProjection value;
    if(!Check(ProjectSkillResetPassive(SkillResetPassive::ArcherHit,3,2,1,value)&&value.external.combat.hit==6,"Archer5 full hit callback")||
       !Check(ProjectSkillResetPassive(SkillResetPassive::AbsoluteAndPercent31,12,0,1,value)&&value.external.absoluteInternal31==12&&value.external.percentInternal31==10,"Internal31 independent signed cap")||
       !Check(ProjectSkillResetPassive(SkillResetPassive::AbsoluteAndPercent31,-1,0,1,value)&&value.external.percentInternal31==-1,"no invented lower clamp")||
       !Check(ProjectSkillResetPassive(SkillResetPassive::Fixed80Internal31,0,2,1,value)&&value.external.absoluteInternal31==80,"fixed80 survives rank0")||
       !Check(ProjectSkillResetPassive(SkillResetPassive::Fixed20Internal31,99,0,1,value)&&value.external.absoluteInternal31==20,"fixed20 ignores rank")||
       !Check(ProjectSkillResetPassive(SkillResetPassive::Vitality,0,0,40,value)&&value.external.flatMaximumHp==44,"rank0 vitality term14 percent remains")||
       !Check(ProjectSkillResetPassive(SkillResetPassive::ArcherBlocking,0,2,1,value)&&value.blocking==7,"rank0 flatblocking constant7")||
       !Check(ProjectSkillResetPassive(SkillResetPassive::Resting,4,0,1,value)&&value.restingRank==4,"retained resting raw channel"))return false;
    for(std::size_t i=0;i<3;++i) {
        const auto kind=i==0?SkillResetPassive::Mage12:i==1?SkillResetPassive::Mage13:SkillResetPassive::Mage14;
        if(!Check(ProjectSkillResetPassive(kind,static_cast<std::int32_t>(i+2),1,1,value)&&value.mageChannels[i]==static_cast<std::int32_t>(i+2),"three distinct Mage channels"))return false;
    }
    CharacterProfile profile;profile.characterClass=0;auto& props=profile.properties;
    props.level=2;props.strength=60;props.health=props.intelligence=props.wisdom=1;props.dexterity=5;props.currentHp=149;props.currentMp=157;
    profile.skills={{2,3}};
    if(!profile.EnsureModifierState())return false;
    const auto before=profile.PhysicalAttack();SkillResetPassiveProjection old,newValue;
    ProjectSkillResetPassive(SkillResetPassive::KnightPhysical,3,0,1,old);
    ProjectSkillResetPassive(SkillResetPassive::KnightPhysical,0,0,1,newValue);
    AddSkillResetProjection(profile.skillResetAdjustment,old,false);AddSkillResetProjection(profile.skillResetAdjustment,newValue,true);
    profile.RefreshModifierSources();const auto callback=profile.PhysicalAttack();
    // The callback writes rank0 raw fields; deletion subsequently removes the
    // object projection, so compensate that projection without erasing raw1.
    AddSkillResetProjection(profile.skillResetAdjustment,old,true);profile.skills.clear();profile.RefreshModifierSources();
    const auto removed=profile.PhysicalAttack();
    if(!Check(before.minimumAttack==23&&callback.minimumAttack==22&&removed.minimumAttack==22&&removed.maximumAttack==34,"deletedKnight rank0 residual persists"))return false;
    profile.skills={{2,1}};profile.RefreshModifierSources();
    if(!Check(profile.PhysicalAttack().minimumAttack==23,"new learn adds independently over old residual"))return false;
    profile=CharacterProfile{};profile.characterClass=1;profile.skills={{12,2},{13,3},{14,4}};
    return Check(profile.MagePassiveChannel(0)==2&&profile.MagePassiveChannel(1)==3&&profile.MagePassiveChannel(2)==4,"authoritative Mage projection");
}
bool WideConsumers()
{
    const std::vector<protocol::PersistedSkill> skills{{1,256},{2,-1}};std::array<std::uint8_t,8> packet{};
    if(!Check(protocol::EncodeSkillSnapshot(skills,packet.data(),packet.size())==8&&packet==std::array<std::uint8_t,8>{{8,0,16,2,1,0,2,255}}&&skills[0].level==256,"snapshot truncates only at wire"))return false;
    if(!Check(MageFireMpCost(10,-5)==9&&MageFireMpCost(10,256)==74,"MageMP signedDWORD DIV4"))return false;
    unsigned draws=0;const auto value=PhysicalSkillAttackBonus(PhysicalSkill::UpperSlash,-1,[&](){++draws;return 9u;});
    return Check(value==40u&&draws==0,"inclusive RNG reversed endpoints return0 without draw");
}
bool CodecLiterals()
{
    using namespace protocol;
    using M=main_to_client::skill_reset::NoticeMode;
    if(!Check(EncodeSkillResetNotice(4,M::Refunded)==std::array<std::uint8_t,5>{{5,0,11,4,0}}&&EncodeSkillResetNotice(4,M::Forced)==std::array<std::uint8_t,5>{{5,0,11,4,1}},"literal11 mode fields"))return false;
    if(!Check(EncodeSkillResetWrite(0x12345678,83,256,-1)==std::array<std::uint8_t,11>{{11,0,22,0x78,0x56,0x34,0x12,83,0,255,255}},"literal22 lowBYTErank lowWORDpoints onlywire"))return false;
    if(!Check(EncodeBulkSkillResetResult(main_to_client::skill_reset::Result::Success)==std::array<std::uint8_t,5>{{5,0,68,110,0}}&&
        EncodeBulkSkillResetResult(main_to_client::skill_reset::Result::MissingScroll)==std::array<std::uint8_t,5>{{5,0,68,110,1}}&&
        EncodeBulkSkillResetAction(0x12345678)==std::array<std::uint8_t,8>{{8,0,73,0x78,0x56,0x34,0x12,29}},"literal result and sightaction"))return false;
    std::uint8_t decoded=19;const std::uint8_t wire[]{CClientHandshake::EncodeByte(7,255),33};
    return Check(!DecodeIndividualSkillReset(7,nullptr,0,decoded)&&decoded==19&&DecodeIndividualSkillReset(7,wire,sizeof wire,decoded)&&decoded==255,"atomic shortbody rejection, BYTE decode and tolerated trailing input");
}
bool QuestActions()
{
    auto occupation=State();occupation.specialty=3;occupation.level=30;
    occupation.slots[0]={true,3,1};
    const auto plan=PlanQuestOccupation(occupation);
    if(!Check(plan.status==SkillResetStatus::Ready && plan.explicitState.slots[0].rank==3 &&
              Events(plan,K::ResetNotice).empty() && !Events(plan,K::AutomaticLearn).empty(),
              "quest occupation invokes auto learning without removing existing skills"))return false;
    occupation.level=29;
    if(!Check(Events(PlanQuestOccupation(occupation),K::OccupationLevelDiagnostic).size()==1,
              "quest occupation preserves level diagnostic"))return false;
    auto redistribute=State();redistribute.level=50;redistribute.specialty=3;
    redistribute.slots[0]={true,3,1};redistribute.slots[1]={true,2,0};
    const auto removed=PlanQuestRedistribution(redistribute);
    if(!Check(removed.status==SkillResetStatus::Ready && !removed.explicitState.slots[0].present &&
              removed.explicitState.slots[1].present && Events(removed,K::AutomaticLearn).empty() &&
              Events(removed,K::AutomaticUpgrade).empty(),"quest redistribution has no occupation postpass"))return false;
    CItemGroups groups;
    if(!groups.RegisterGroup(1,{{500,48,0,100},{1000,31,0,1000}}) ||
       !groups.RegisterGroup(2,{{1000,700,0,1}}) ||
       !groups.RegisterItemGroup(7,{{1000,1},{999,2}}))return false;
    unsigned draws=0;
    const auto* first=groups.SelectFirstChild(7,[&]{++draws;return 499u;});
    if(!Check(first && first->itemIndex==48 && draws==1,"quest item group draws once within first child"))return false;
    draws=0;const auto* second=groups.SelectFirstChild(7,[&]{++draws;return 500u;});
    if(!Check(second && second->itemIndex==31 && draws==1,"quest group threshold is inclusive"))return false;
    draws=0;return Check(!groups.SelectFirstChild(99,[&]{++draws;return 0u;}) && !draws,
                          "missing quest group does not draw");
}
}
bool RunSkillResetTests()
{return NeutralAndBaselines()&&CascadesAndCatalog()&&MageReplacement()&&AutomaticAndArithmetic()&&PassiveChannelsAndResiduals()&&WideConsumers()&&CodecLiterals()&&QuestActions();}
