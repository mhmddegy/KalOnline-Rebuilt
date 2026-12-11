#pragma once
namespace guild_appointment_live {
using namespace guild_entry_live;
constexpr std::uint32_t targetPid=8373,ownReadback=0x7fff3200u,otherReadback=0x7fff3201u,fence=0x7fff3202u;
Bytes Info(bool finished){Bytes body{6};AppendNumber(body,pid);AppendText(body,"FixtureGuild");
    for(const auto title:{"Leader","Deputy","Cent","Ten","Member","Temp"})AppendText(body,title);
    body.push_back(2);AppendText(body,"GuildEntryA");body.insert(body.end(),{1,2});
    AppendText(body,"GuildTarget");body.push_back(finished?5:6);body.push_back(0);return Frame(94,body);}
bool MatchesProfile(const mainsvrt::CharacterProfile& profile,bool finished,bool snapshot){
    auto base=profile;base.guildTrailer={};if(!MatchesReadback(base,false))return false;
    if(!snapshot)return !profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot;
    const auto& trailer=profile.guildTrailer;const auto& g=trailer.snapshot;
    if(trailer.id!=pid||!trailer.hasSnapshot||g.id!=pid||g.name!="FixtureGuild"||g.date!=123||g.experience||
       !g.todayMessage.empty()||g.allianceId||g.permissions!=initialPermissions||g.members.size()!=2||
       g.titles!=std::array<std::string,6>{{"Leader","Deputy","Cent","Ten","Member","Temp"}})return false;
    const auto& owner=g.members[0];const auto& target=g.members[1];
    return owner.playerId==pid&&owner.name=="GuildEntryA"&&owner.rank==1&&owner.connectTell==1&&!owner.contribution&&!owner.date&&
        target.playerId==targetPid&&target.name=="GuildTarget"&&target.rank==(finished?5:6)&&target.connectTell==0&&!target.contribution&&!target.date;
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& owner,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(owner.client,port,owner.row))return false;owner.requestRow=owner.row;
    if(!owner.Send(2,LoginCredentials("guildentrya",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(owner.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)),"approve appointment owner"))return false;}
    auto roster=CharacterRecord(pid,"GuildEntryA",0,2);roster.resize(roster.size()-14);roster.insert(roster.end(),{0,2});AppendNumber(roster,pid);
    roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(pid);AppendNumber(select,pid);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scripted?expiration:0)||!owner.Send(10,select)||
       !CheckStep(owner.Read()==Info(finished)&&owner.Read()==Status()&&owner.Read()==Frame(4,Bytes{0})&&owner.Read()==player_trade_live::Snapshot(),"guild appointment snapshot and owned profile"))return false;
    const auto pos=owner.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==x&&ReadNumber(pos,9)==y&&owner.Read()==Frame(22,Bytes{0,0}),"guild appointment position");
}
} // namespace guild_appointment_live
bool DriveLiveGuildAppointment(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& readback){
    namespace appointment=guild_appointment_live;fixtureWaitClock.Pause();MonsterViewer owner{"GuildEntryA","guildentrya",appointment::pid,appointment::uid,false,2};owner.x=appointment::x;owner.y=appointment::y;owner.z=0;
    if(!appointment::Load(port,auth,owner,false)||!appointment::Enter(owner))return false;
    Bytes command;AppendText(command,"/appointfx GuildTarget 5");Bytes broadcast{0,42};AppendText(broadcast,"GuildTarget");broadcast.push_back(5);
    if(!CheckStep(owner.Send(17,command)&&owner.Read()==Frame(94,broadcast),"offline guild appointment broadcasts rank5"))return false;
    if(!player_trade_live::Logout(owner,auth)||!readback())return false;
    MonsterViewer reloaded{"GuildEntryA","guildentrya",appointment::pid,appointment::uid,false,2};reloaded.x=appointment::x;reloaded.y=appointment::y;reloaded.z=0;
    return appointment::Load(port,auth,reloaded,true)&&player_trade_live::Logout(reloaded,auth)&&CheckStep(listener.WorldPopulation()==0,"guild appointment cold selection");
}
