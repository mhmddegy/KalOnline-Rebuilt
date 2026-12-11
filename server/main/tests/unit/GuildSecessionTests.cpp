#include "mainsvrt/world/GuildRegistry.h"
#include "mainsvrt/protocol/GuildPackets.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace {
using namespace mainsvrt;
using Bytes=std::vector<std::uint8_t>;
bool Check(bool value,const char* description)
{
    if(!value)std::fprintf(stderr,"Guild secession: %s\n",description);
    return value;
}
GuildMemberSnapshot Member(std::uint32_t id,const char* name,std::uint8_t rank,std::uint16_t contribution=0)
{
    GuildMemberSnapshot result;
    result.playerId=id;result.name=name;result.rank=rank;result.contribution=contribution;
    return result;
}
GuildSnapshot Fixture()
{
    GuildSnapshot result;result.id=10;result.name="G";result.date=123;
    result.titles={{"L","S","C","T","R","N"}};
    // PID==GID deliberately belongs to Class6; Class1 is a different PID.
    result.members={Member(20,"Master",1),Member(10,"Member",6,65535)};
    return result;
}
bool RankRecipientsAndPersistence()
{
    GuildRegistry registry;
    if(registry.Install(Fixture()).status!=GuildInstallStatus::Installed ||
       registry.Associate(10,20,201,2).status!=GuildAssociationStatus::Associated ||
       registry.Associate(10,10,101,2).status!=GuildAssociationStatus::Associated)return false;
    GuildInfo before;
    if(!registry.GetInfo(10,before))return false;
    if(!Check(registry.Secede(10,20,201,100).status==GuildSecessionStatus::MasterRefused &&
        registry.Secede(10,10,999,100).status==GuildSecessionStatus::SessionMismatch &&
        registry.Secede(10,99,999,100).status==GuildSecessionStatus::MissingMember &&
        registry.Secede(99,10,101,100).status==GuildSecessionStatus::MissingGuild,
        "member Class1 gate, stale owner and missing keys are distinct"))return false;
    GuildInfo unchanged;
    if(!registry.GetInfo(10,unchanged) || unchanged.members.size()!=2)return false;
    const auto departed=registry.Secede(10,10,101,100);
    GuildInfo remaining;
    if(!Check(departed.status==GuildSecessionStatus::Seceded &&
        departed.recipients==std::vector<std::uint32_t>{201} && departed.levelUpdates.empty() &&
        registry.GetInfo(10,remaining) && remaining.members.size()==1 &&
        remaining.members.front().playerId==20 && !remaining.contribution && remaining.level==1 &&
        !registry.IdleDeadline(10),
        "remove PID==GID Class6; notify remaining ConnectTell0 member; Class6 contributes nothing"))return false;
    if(!Check(registry.Associate(10,10,102,2).status==GuildAssociationStatus::MissingMember &&
        registry.Leave(10,10,101,200).memberMissing,
        "cached membership is removed rather than only logged out"))return false;
    const auto logout=registry.Leave(10,20,201,200);
    return Check(logout.left && registry.GetInfo(10,remaining) && remaining.members.size()==1 &&
        registry.IdleDeadline(10)==600200,
        "ordinary logout keeps the remaining master and schedules cache idle expiry");
}
bool LastOnlineAndTickWrap()
{
    auto fixture=Fixture();fixture.members={Member(10,"Member",6)};
    GuildRegistry registry;
    if(registry.Install(fixture).status!=GuildInstallStatus::Installed ||
       registry.Associate(10,10,101,2).status!=GuildAssociationStatus::Associated)return false;
    const auto result=registry.Secede(10,10,101,100);
    GuildInfo info;
    if(!Check(result.status==GuildSecessionStatus::Seceded && result.recipients.empty() &&
        registry.GetInfo(10,info) && info.members.empty() && registry.IdleDeadline(10)==600100 &&
        registry.Expire(600100).empty() && registry.Contains(10) &&
        registry.Expire(600101)==std::vector<std::uint32_t>{10},
        "final member removal retains an empty idle guild until strict deadline"))return false;
    GuildRegistry wrap;
    if(wrap.Install(fixture).status!=GuildInstallStatus::Installed ||
       wrap.Associate(10,10,101,2).status!=GuildAssociationStatus::Associated)return false;
    return Check(wrap.Secede(10,10,101,0xfffffff0u).status==GuildSecessionStatus::Seceded &&
        wrap.IdleDeadline(10)==599984u,
        "cache deadline adds600000 with DWORD wrap, separately from epoch cooldown");
}
bool ContributionAndLevelUpdates()
{
    auto fixture=Fixture();fixture.experience=7800000;
    fixture.members={Member(20,"Master",1,140),Member(10,"Member",2,120),Member(30,"Temp",6)};
    GuildRegistry registry;
    if(registry.Install(fixture).status!=GuildInstallStatus::Installed ||
       registry.Associate(10,20,201,2).status!=GuildAssociationStatus::Associated ||
       registry.Associate(10,10,101,2).status!=GuildAssociationStatus::Associated ||
       registry.Associate(10,30,301,2).status!=GuildAssociationStatus::Associated)return false;
    GuildInfo info;
    if(!registry.GetInfo(10,info) || info.level!=3 || info.contribution!=2600000)return false;
    const auto result=registry.Secede(10,10,101,100);
    if(!Check(result.status==GuildSecessionStatus::Seceded && registry.GetInfo(10,info) &&
        info.level==2 && info.contribution==1400000 && result.levelUpdates.size()==2 &&
        result.levelUpdates[0].sessionId==201 && result.levelUpdates[0].level==2 &&
        result.levelUpdates[0].showNames && result.levelUpdates[0].sightChanged &&
        result.levelUpdates[1].sessionId==301 && result.levelUpdates[1].level==2 &&
        !result.levelUpdates[1].showNames && !result.levelUpdates[1].sightChanged,
        "rank<6 subtraction updates all live levels and projects changed flags only for full members"))return false;

    // Four signed DWORD additions wrap to-1673567296. The captured subtraction
    // then wraps back to1966050000 before its signed floor test; do not use UB.
    GuildRegistry overflow;
    fixture.experience=16000000;
    fixture.members={Member(1,"A",2,65535),Member(2,"B",2,65535),
        Member(3,"C",2,65535),Member(4,"D",2,65535)};
    if(overflow.Install(fixture).status!=GuildInstallStatus::Installed ||
       overflow.Associate(10,1,101,2).status!=GuildAssociationStatus::Associated)return false;
    if(!overflow.GetInfo(10,info) || info.contribution!=-1673567296)return false;
    const auto wrapped=overflow.Secede(10,1,101,100);
    if(!Check(wrapped.status==GuildSecessionStatus::Seceded && overflow.GetInfo(10,info) &&
        info.contribution==1966050000 && info.level==4,"DWORD subtraction precedes signed zero floor"))return false;

    GuildRegistry novice;
    fixture.experience=3;fixture.members={Member(20,"Master",1,1),Member(10,"Member",2,2)};
    if(novice.Install(fixture,true).status!=GuildInstallStatus::Installed ||
       novice.Associate(10,10,101,2).status!=GuildAssociationStatus::Associated)return false;
    return Check(novice.Secede(10,10,101,100,true).status==GuildSecessionStatus::Seceded &&
        novice.GetInfo(10,info) && info.contribution==10000 && info.level==2,
        "System0x100 retains its1/2/3 experience and10000/20000/30000 contribution thresholds");
}
bool LiteralPackets()
{
    using namespace mainsvrt::protocol;
    using namespace mainsvrt::protocol::main_to_client::guild_message;
    const std::array<std::uint8_t,11> data{{11,0,45,0x40,0x30,0x20,0x10,0x88,0x77,0x66,0x55}};
    const Bytes cleared{15,0,94,9,0x44,0x33,0x22,0x11,0,0,0,0,0,0,0};
    GuildPresentation presentation;presentation.guildId=999;presentation.guildName="G";
    presentation.title="R";presentation.metadata=123;presentation.level=4;presentation.showNames=true;
    const Bytes level{17,0,94,9,0x44,0x33,0x22,0x11,'R',0,'G',0,1,123,0,0,0};
    return Check(EncodeGuildSecessionWrite(0x10203040u,0x55667788u)==data &&
        EncodeGuildPresentation(0x11223344u,{},PresentationChange::Cleared)==cleared &&
        EncodeGuildPresentation(0x11223344u,presentation,PresentationChange::LevelChanged)==level &&
        EncodeGuildMemberSeceded("Member")==Bytes({12,0,94,0,32,'M','e','m','b','e','r',0}) &&
        EncodeGuildSecessionResult()==Bytes({5,0,94,0,33}) &&
        EncodeGuildError(Error::MasterCannotSecede)==Bytes({5,0,94,0,31}),
        "literal Data45, exact15-byte cleared94/9, title/name ordering, flag1 independent of guild level,32/33/31");
}
} // namespace

bool RunGuildSecessionTests()
{
    return RankRecipientsAndPersistence() && LastOnlineAndTickWrap() &&
        ContributionAndLevelUpdates() && LiteralPackets();
}
