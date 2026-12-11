#pragma once

// Include after GuildEntryLiveTests.h and GuildSecessionLiveTests.h.
// Membership streams follow the accepted key903 Original invitation trace.
// The SQL fixture adds a loaded-only reload and omits diagnostic ordinary chat;
// it is interoperability acceptance, not a same-input Original differential.
namespace guild_invitation_live {
constexpr std::uint32_t uid=9290,pid=8371,memberUid=9291,memberPid=8372,foreignUid=9292,foreignPid=8373;
constexpr std::uint32_t x=106496,y=7168;
constexpr std::uint32_t ownReadback=0x7fff1c00u,memberReadback=0x7fff1c01u,otherReadback=0x7fff1c02u,fence=0x7fff1c03u;
using item_operation57_session::Id;

Bytes Info(bool includeMember,bool leaderOnline=true)
{
    Bytes body{6};AppendNumber(body,pid);AppendText(body,"FixtureGuild");
    for(const auto title:{"Leader","Deputy","Cent","Ten","Member","Temp"})AppendText(body,title);
    body.push_back(includeMember?2:1);AppendText(body,"GuildEntryA");body.push_back(1);body.push_back(leaderOnline?2:0);
    if(includeMember){AppendText(body,"GuildJoinB");body.insert(body.end(),{6,2});}
    return Frame(94,body);
}

Bytes Event(std::uint8_t mode,const char* name,bool level=false)
{
    Bytes body{0,mode};AppendText(body,name);if(level)body.push_back(2);return Frame(94,body);
}

bool MatchesProfile(const mainsvrt::CharacterProfile& profile,unsigned participant,bool joined)
{
    if(participant>2)return false;
    if(participant==2)return guild_secession_live::MatchesReadback(profile,2);
    const bool leader=participant==0;
    if(profile.name!=(leader?"GuildEntryA":"GuildJoinB") ||
       profile.guildId!=((leader||joined)?pid:0u) || profile.properties.x!=(leader?x:x+32))return false;
    auto base=profile;base.guildTrailer={};base.name="GuildEntryA";base.guildId=pid;base.properties.x=x;
    return guild_entry_live::MatchesReadback(base,false);
}

bool MatchesReadback(const mainsvrt::CharacterProfile& profile,unsigned participant)
{
    return !profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot&&MatchesProfile(profile,participant,true);
}

bool MatchesSelection(const mainsvrt::CharacterProfile& profile,unsigned ordinal)
{
    if(ordinal>3)return false;
    if(!ordinal)return guild_entry_live::MatchesSelection(profile,false);
    return !profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot&&MatchesProfile(profile,1,ordinal>=2);
}

bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool associated,bool includeMember,bool leaderOnline=true)
{
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials(viewer.pid==pid?"guildentrya":"guildjoinb",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve guild invitation account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-14);
    roster.insert(roster.end(),{0,2});AppendNumber(roster,associated?pid:0u);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto selection=Id(viewer.pid);AppendNumber(selection,associated?pid:0u);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !viewer.Send(10,selection))return false;
    if(associated&&!CheckStep(viewer.Read()==Info(includeMember,leaderOnline)&&viewer.Read()==guild_entry_live::Status(),"guild invitation exact94 info/status before inventory"))return false;
    if(!CheckStep(viewer.Read()==Frame(4,Bytes{0})&&viewer.Read()==player_trade_live::Snapshot(),"guild invitation full inventory/property load"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==viewer.x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"guild invitation persisted position and calendar");
}

bool Enter(MonsterViewer& viewer,bool associated,MonsterViewer* peer=nullptr,bool peerAssociated=false)
{
    if(!viewer.Send(11,Bytes{1,0,0,0,0}))return false;
    const auto scene=viewer.Read();viewer.worldId=scene.size()>=7?ReadNumber(scene,3):0;
    if(!CheckStep(viewer.worldId&&scene==guild_secession_live::Scene(viewer,true,0,associated),"guild invitation complete bound self scene"))return false;
    if(peer&&!CheckStep(viewer.Read()==guild_secession_live::Scene(*peer,false,0x2000,peerAssociated),"guild invitation existing peer scene"))return false;
    return CheckStep(viewer.Read()==Frame(28,Bytes{0}),"guild invitation normal world entry")&&
        (!peer||CheckStep(peer->Read()==guild_secession_live::Scene(viewer,false,0,associated),"guild invitation entrant sight"));
}

bool Invite(MonsterViewer& leader,MonsterViewer& member)
{
    Bytes command;AppendText(command,"/ginvite GuildJoinB");
    Bytes offer{14};AppendNumber(offer,pid);AppendNumber(offer,pid);AppendText(offer,"FixtureGuild");
    return leader.Send(17,command)&&CheckStep(leader.Read()==Event(27,"GuildJoinB")&&member.Read()==Frame(94,offer),"key903 exact acknowledgment and invitation");
}

bool Answer(MonsterViewer& member,bool accepted)
{
    Bytes body{15};AppendNumber(body,pid);AppendNumber(body,pid);body.push_back(accepted?1:0);
    return member.Send(46,body);
}
} // namespace guild_invitation_live

bool DriveLiveGuildInvitation(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishBeforeReload)
{
    namespace guild=guild_invitation_live;fixtureWaitClock.Pause();
    MonsterViewer leader{"GuildEntryA","guildentrya",guild::pid,guild::uid,false,2};leader.x=guild::x;leader.y=guild::y;leader.z=0;
    MonsterViewer member{"GuildJoinB","guildjoinb",guild::memberPid,guild::memberUid,false,2};member.x=guild::x+32;member.y=guild::y;member.z=0;
    if(!guild::Load(port,auth,leader,true,false)||!guild::Enter(leader,true)||
       !guild::Load(port,auth,member,false,false)||!guild::Enter(member,false,&leader,true))return false;
    for(const auto mode:{7,8})if(!CheckStep(member.Send(46,Bytes{static_cast<std::uint8_t>(mode)})&&member.Read()==Frame(94,Bytes{0,1}),"initial guildless queries"))return false;
    if(!guild::Invite(leader,member)||!guild::Answer(member,false)||
       !CheckStep(leader.Read()==guild::Event(28,"GuildJoinB"),"decline names exact target")||
       !GroundViewerQuiet(leader)||!GroundViewerQuiet(member))return false;
    // The injected chat clock advances by the recovered1000ms throttle only.
    fixtureChatTick.fetch_add(1001);
    if(!guild::Invite(leader,member)||!guild::Answer(member,true))return false;
    if(!CheckStep(member.Read()==guild::Info(true)&&member.Read()==guild_entry_live::Status()&&
        member.Read()==guild::Event(30,"GuildJoinB",true)&&leader.Read()==guild::Event(30,"GuildJoinB",true),
        "actual Data40/10/43 grants rank6 membership and broadcasts30 without94/9"))return false;
    if(!CheckStep(member.Send(46,Bytes{8})&&member.Read()==guild_entry_live::Status()&&
        leader.Send(46,Bytes{7})&&leader.Read()==guild_entry_live::Permissions(),"joined target totals and retained leader permissions")||
       !GroundViewerQuiet(leader)||!GroundViewerQuiet(member)||!player_trade_live::Logout(leader,auth))return false;
    if(!CheckStep(member.Read()==guild::Event(3,"GuildEntryA")&&member.Read()==FixtureSceneRemoval(55,leader.worldId),"linked leader leave before scene removal")||
       !GroundViewerQuiet(member)||!player_trade_live::Logout(member,auth))return false;
    MonsterViewer cached{"GuildJoinB","guildjoinb",guild::memberPid,guild::memberUid,false,2};cached.x=guild::x+32;cached.y=guild::y;cached.z=0;
    if(!guild::Load(port,auth,cached,true,true,false)||!guild::Enter(cached,true)||
       !CheckStep(cached.Send(46,Bytes{8})&&cached.Read()==guild_entry_live::Status(),"cached joined member retains both members")||
       !GroundViewerQuiet(cached)||!player_trade_live::Logout(cached,auth)||!finishBeforeReload())return false;
    MonsterViewer reloaded{"GuildJoinB","guildjoinb",guild::memberPid,guild::memberUid,false,2};reloaded.x=guild::x+32;reloaded.y=guild::y;reloaded.z=0;
    return guild::Load(port,auth,reloaded,true,true,false)&&player_trade_live::Logout(reloaded,auth)&&
        CheckStep(listener.WorldPopulation()==0,"guild invitation three entered saves plus loaded-only SQL reload");
}
