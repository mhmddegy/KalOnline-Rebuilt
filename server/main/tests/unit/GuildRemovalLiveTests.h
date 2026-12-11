#pragma once
#include <ctime>
namespace guild_removal_live {
using namespace guild_secession_live;
constexpr std::uint32_t offlinePid=8374,offlineUid=9293,ownerDetail=0x7fff3300u,memberDetail=0x7fff3301u,offlineDetail=0x7fff3302u,foreignDetail=0x7fff3303u,fence=0x7fff3304u;
Bytes Info(unsigned count){Bytes body{6};AppendNumber(body,pid);AppendText(body,"FixtureGuild");for(const auto title:{"Leader","Deputy","Cent","Ten","Member","Temp"})AppendText(body,title);
    body.push_back(static_cast<std::uint8_t>(count));AppendText(body,"GuildEntryA");body.insert(body.end(),{1,2});
    if(count>=2){AppendText(body,"GuildLeaveB");body.insert(body.end(),{6,0});}
    if(count>=3){AppendText(body,"GuildOffline");body.insert(body.end(),{6,0});}return Frame(94,body);}
bool MatchesDetail(const mainsvrt::CharacterProfile& profile,unsigned participant,bool snapshot){
    auto base=profile;base.guildTrailer={};
    if(participant==0){if(!guild_entry_live::MatchesReadback(base,false))return false;}
    else if(participant==1){if(!guild_secession_live::MatchesReadback(base,1))return false;}
    else if(participant==3){if(!guild_entry_live::MatchesReadback(base,true))return false;}
    else {if(profile.name!="GuildOffline"||profile.guildId||profile.properties.x!=x+64)return false;
        base.name="GuildEntryA";base.guildId=pid;base.properties.x=x;if(!guild_entry_live::MatchesReadback(base,false))return false;}
    if(!snapshot)return !profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot;
    const auto& t=profile.guildTrailer;const auto& g=t.snapshot;
    return participant==0&&t.id==pid&&t.hasSnapshot&&g.id==pid&&g.name=="FixtureGuild"&&g.date==123&&!g.experience&&
        g.todayMessage.empty()&&!g.allianceId&&g.permissions==guild_entry_live::initialPermissions&&g.members.size()==1&&
        g.members[0].playerId==pid&&g.members[0].name=="GuildEntryA"&&g.members[0].rank==1;
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool leader,unsigned memberCount,bool detached){
    const bool scripted=auth!=INVALID_SOCKET;const auto gid=detached?0u:pid;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials(leader?"guildentrya":"guildleaveb",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve guild removal account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-14);roster.insert(roster.end(),{0,2});AppendNumber(roster,gid);
    roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(viewer.pid);AppendNumber(select,gid);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    if(!detached&&!CheckStep(viewer.Read()==Info(memberCount)&&viewer.Read()==guild_entry_live::Status(),"guild removal member snapshot"))return false;
    if(!CheckStep(viewer.Read()==Frame(4,Bytes{0})&&viewer.Read()==player_trade_live::Snapshot(),"guild removal empty inventory/properties"))return false;
    const auto pos=viewer.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==viewer.x&&ReadNumber(pos,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"guild removal position");
}
Bytes Notice(const char* name){Bytes body{0,35};AppendText(body,name);return Frame(94,body);}
bool MatchesInitial(const mainsvrt::CharacterProfile& profile){
    if(!guild_secession_live::MatchesProfile(profile,0,true))return false;
    const auto& t=profile.guildTrailer;const auto& g=t.snapshot;
    return t.id==pid&&t.hasSnapshot&&g.id==pid&&g.name=="FixtureGuild"&&g.date==123&&g.members.size()==3&&
        g.members[0].playerId==pid&&g.members[0].rank==1&&g.members[1].playerId==memberPid&&g.members[1].rank==6&&
        g.members[2].playerId==offlinePid&&g.members[2].name=="GuildOffline"&&g.members[2].rank==6;
}
} // namespace guild_removal_live

bool DriveLiveGuildRemoval(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool(bool)>& readback){
    namespace removal=guild_removal_live;fixtureWaitClock.Pause();MonsterViewer owner{"GuildEntryA","guildentrya",removal::pid,removal::uid,false,2};owner.x=removal::x;owner.y=removal::y;owner.z=0;
    MonsterViewer member{"GuildLeaveB","guildleaveb",removal::memberPid,removal::memberUid,false,2};member.x=removal::x+32;member.y=removal::y;member.z=0;
    if(!removal::Load(port,auth,owner,true,3,false)||!removal::Enter(owner,nullptr,false)||!removal::Load(port,auth,member,false,3,false)||!removal::Enter(member,&owner,true))return false;
    const auto before=static_cast<std::uint32_t>(std::time(nullptr));Bytes first;AppendText(first,"/removefx GuildLeaveB");
    if(!owner.Send(17,first))return false;Bytes clear{9};AppendNumber(clear,member.worldId);clear.insert(clear.end(),7,0);
    if(!CheckStep(owner.Read()==removal::Notice("GuildLeaveB")&&owner.Read()==Frame(94,clear)&&owner.Read()==Frame(94,Bytes{0,36})&&
        member.Read()==removal::Notice("GuildLeaveB")&&member.Read()==Frame(94,clear),"online removal notices, sight and private success"))return false;
    fixtureChatTick.fetch_add(1100);Bytes second;AppendText(second,"/removefx GuildOffline");
    if(!CheckStep(owner.Send(17,second)&&owner.Read()==removal::Notice("GuildOffline")&&owner.Read()==Frame(94,Bytes{0,36}),"offline removal notice and success"))return false;
    const auto after=static_cast<std::uint32_t>(std::time(nullptr));std::ofstream bounds("guild-removal-time-bounds.txt",std::ios::trunc);bounds<<before<<'|'<<after<<'\n';bounds.close();
    if(!CheckStep(static_cast<bool>(bounds),"record removal deadline bounds")||!readback(false)||!player_trade_live::Logout(member,auth,&owner)||!player_trade_live::Logout(owner,auth)||!readback(true))return false;
    MonsterViewer reloaded{"GuildEntryA","guildentrya",removal::pid,removal::uid,false,2};reloaded.x=removal::x;reloaded.y=removal::y;reloaded.z=0;
    if(!removal::Load(port,auth,reloaded,true,1,false)||!player_trade_live::Logout(reloaded,auth))return false;
    MonsterViewer detached{"GuildLeaveB","guildleaveb",removal::memberPid,removal::memberUid,false,2};detached.x=removal::x+32;detached.y=removal::y;detached.z=0;
    return removal::Load(port,auth,detached,false,0,true)&&player_trade_live::Logout(detached,auth)&&
        CheckStep(listener.WorldPopulation()==0,"guild removal cold guild and detached player selections");
}
