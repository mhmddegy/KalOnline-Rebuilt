#pragma once

#include <ctime>
#include <fstream>

// Include after GuildEntryLiveTests.h: packet and neutral actor helpers are
// shared, while all membership-changing expectations are independent literals.
namespace guild_secession_live {
constexpr std::uint32_t uid=9290,pid=8371,memberUid=9291,memberPid=8372,foreignUid=9292,foreignPid=8373;
constexpr std::uint32_t x=106496,y=7168;
constexpr std::uint32_t ownReadback=0x7fff1900u,memberReadback=0x7fff1901u,otherReadback=0x7fff1902u,fence=0x7fff1903u;
using item_operation57_session::Id;
Bytes Info(bool removed){
    Bytes body{6};AppendNumber(body,pid);AppendText(body,"FixtureGuild");
    for(const auto title:{"Leader","Deputy","Cent","Ten","Member","Temp"})AppendText(body,title);
    body.push_back(removed?1:2);AppendText(body,"GuildEntryA");body.insert(body.end(),{1,2});
    if(!removed){AppendText(body,"GuildLeaveB");body.insert(body.end(),{6,0});}
    return Frame(94,body);
}
Bytes Scene(const MonsterViewer& viewer,bool self,std::uint32_t state,bool associated){
    auto bytes=PlayerScene(viewer.worldId,viewer.name,SceneAppearance{0,4,7},viewer.x,0,state,self,1,0,y);
    if(associated){
        const auto offset=bytes.size()-9;
        for(unsigned n=0;n<4;++n)bytes[offset+n]=static_cast<std::uint8_t>(pid>>(8*n));
        bytes[bytes.size()-4]=123;
    }
    return bytes;
}
bool MatchesProfile(const mainsvrt::CharacterProfile& profile,unsigned participant,bool beforeLeave){
    if(participant>2)return false;
    auto base=profile;base.guildTrailer={};
    if(participant==2)return guild_entry_live::MatchesReadback(base,true);
    const bool leader=participant==0;
    if(profile.name!=(leader?"GuildEntryA":"GuildLeaveB") ||
       profile.guildId!=((leader||beforeLeave)?pid:0u) || profile.properties.x!=(leader?x:x+32))return false;
    base.name="GuildEntryA";base.guildId=pid;base.properties.x=x;
    return guild_entry_live::MatchesReadback(base,false);
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,unsigned participant){
    return !profile.guildTrailer.hasSnapshot&&!profile.guildTrailer.id&&MatchesProfile(profile,participant,false);
}
bool MatchesSelection(const mainsvrt::CharacterProfile& profile,unsigned ordinal){
    if(ordinal>3 || !MatchesProfile(profile,(ordinal==1||ordinal==3)?1:0,ordinal<2))return false;
    const auto& trailer=profile.guildTrailer;
    if(ordinal)return !trailer.id&&!trailer.hasSnapshot;
    const auto& g=trailer.snapshot;
    if(trailer.id!=pid||!trailer.hasSnapshot||g.id!=pid||g.name!="FixtureGuild"||g.date!=123||g.experience||
       !g.todayMessage.empty()||g.allianceId||g.members.size()!=2||
       g.titles!=std::array<std::string,6>{{"Leader","Deputy","Cent","Ten","Member","Temp"}}||
       g.permissions!=std::array<std::int32_t,5>{{1,2,4,8,16}})return false;
    const auto& a=g.members[0];const auto& b=g.members[1];
    return a.playerId==pid&&a.name=="GuildEntryA"&&!a.contribution&&a.rank==1&&a.connectTell==1&&!a.date&&
        b.playerId==memberPid&&b.name=="GuildLeaveB"&&!b.contribution&&b.rank==6&&!b.connectTell&&!b.date;
}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool leader,bool removed,bool reloaded=false){
    const bool scripted=auth!=INVALID_SOCKET;
    const bool associated=leader||!reloaded;
    const auto gid=associated?pid:0u;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(leader?"guildentrya":"guildleaveb",scripted?"fixturepass":"secret")),
        "log in exact guild secession account"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),
            "approve exact guild secession UID"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-14);
    roster.insert(roster.end(),{0,2});AppendNumber(roster,gid);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto selection=Id(viewer.pid);AppendNumber(selection,gid);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !viewer.Send(10,selection))return false;
    if(associated&&!CheckStep(viewer.Read()==Info(removed)&&viewer.Read()==guild_entry_live::Status(),
        "guild secession exact two-member/removed cached94 before inventory"))return false;
    if(!CheckStep(viewer.Read()==Frame(4,Bytes{0})&&viewer.Read()==player_trade_live::Snapshot(),
        "guild secession empty inventory and literal57-byte neutral snapshot"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==viewer.x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),
        "guild secession persisted map and bounded calendar");
}
bool Enter(MonsterViewer& viewer,MonsterViewer* peer,bool peerAssociated){
    if(!viewer.Send(11,Bytes{1,0,0,0,0}))return false;
    const auto scene=viewer.Read();viewer.worldId=scene.size()>=7?ReadNumber(scene,3):0;
    if(!CheckStep(viewer.worldId&&scene==Scene(viewer,true,0,true),"guild secession exact self scene GID/date"))return false;
    if(peer&&!CheckStep(viewer.Read()==Scene(*peer,false,0x2000,peerAssociated),"guild secession exact existing peer scene"))return false;
    return CheckStep(viewer.Read()==Frame(28,Bytes{0}),"guild secession entered")&&
        (!peer||CheckStep(peer->Read()==Scene(viewer,false,0,true),"guild secession exact entrant sight"));
}
bool Operate(MonsterViewer& leader,MonsterViewer& member){
    if(!CheckStep(leader.Send(46,Bytes{10})&&leader.Read()==Frame(94,Bytes{0,31}),"Class1 leader refusal31")||
       !GroundViewerQuiet(leader)||!GroundViewerQuiet(member))return false;
    const auto before=static_cast<std::uint32_t>(std::time(nullptr));
    if(!member.Send(46,Bytes{10}))return false;
    Bytes clear{9};AppendNumber(clear,member.worldId);clear.insert(clear.end(),7,0);
    Bytes left{0,32};AppendText(left,"GuildLeaveB");
    if(!CheckStep(member.Read()==Frame(94,clear)&&member.Read()==Frame(94,Bytes{0,33})&&
        leader.Read()==Frame(94,clear)&&leader.Read()==Frame(94,left),
        "secession exact15-byte94/9 before private33 and remaining32 despite ConnectTell0"))return false;
    const auto after=static_cast<std::uint32_t>(std::time(nullptr));
    std::ofstream bounds("guild-secession-time-bounds.txt",std::ios::binary);
    bounds<<before<<'|'<<after<<'\n';bounds.close();
    if(!CheckStep(static_cast<bool>(bounds),"retain exact secession request/result epoch bounds"))return false;
    for(const auto mode:{7,8})
        if(!CheckStep(member.Send(46,Bytes{static_cast<std::uint8_t>(mode)})&&member.Read()==Frame(94,Bytes{0,1}),
            "post-secession read queries return NoGuild1"))return false;
    return GroundViewerQuiet(leader)&&GroundViewerQuiet(member);
}
} // namespace guild_secession_live

bool DriveLiveGuildSecession(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishBeforeReload){
    namespace guild=guild_secession_live;fixtureWaitClock.Pause();
    MonsterViewer leader{"GuildEntryA","guildentrya",guild::pid,guild::uid,false,2};leader.x=guild::x;leader.y=guild::y;leader.z=0;
    MonsterViewer member{"GuildLeaveB","guildleaveb",guild::memberPid,guild::memberUid,false,2};member.x=guild::x+32;member.y=guild::y;member.z=0;
    if(!guild::LoadViewer(port,auth,leader,true,false)||!guild::Enter(leader,nullptr,false)||
       !guild::LoadViewer(port,auth,member,false,false)||!guild::Enter(member,&leader,true)||
       !guild::Operate(leader,member)||!player_trade_live::Logout(leader,auth,&member))return false;
    MonsterViewer cached{"GuildEntryA","guildentrya",guild::pid,guild::uid,false,2};cached.x=guild::x;cached.y=guild::y;cached.z=0;
    if(!guild::LoadViewer(port,auth,cached,true,true)||!guild::Enter(cached,&member,false)||
       !CheckStep(cached.Send(46,Bytes{8})&&cached.Read()==guild_entry_live::Status(),"cached remaining guild totals")||
       !GroundViewerQuiet(cached)||!player_trade_live::Logout(member,auth,&cached)||
       !player_trade_live::Logout(cached,auth)||!finishBeforeReload())return false;
    MonsterViewer reloaded{"GuildLeaveB","guildleaveb",guild::memberPid,guild::memberUid,false,2};reloaded.x=guild::x+32;reloaded.y=guild::y;reloaded.z=0;
    return guild::LoadViewer(port,auth,reloaded,false,true,true)&&player_trade_live::Logout(reloaded,auth)&&
        CheckStep(listener.WorldPopulation()==0,"guild secession three entered saves plus loaded-only GID0 reload");
}
