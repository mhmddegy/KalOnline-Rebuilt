#pragma once

// Two real Data/Auth-backed participants. Call only in the dedicated disposable fixture.
namespace mentoring_sql_live {
using namespace party_exp_session;
std::array<std::uint32_t,5> starterIds{};
Bytes Starter(std::uint32_t iid,std::uint16_t index){return generated_quest_live::ChainRow(iid,index);}
Bytes Roster(std::uint8_t type,std::uint32_t pid,const char* name,bool online,std::uint8_t level){
    Bytes body{1,1,type};AppendNumber(body,pid);AppendText(body,name);body.push_back(online?1:0);body.push_back(0);body.push_back(level);return Frame(100,body);
}
bool ColdLoad(std::uint16_t port,SOCKET auth,MonsterViewer& student){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(student.client,port,student.row))return false;student.requestRow=student.row;
    if(!student.Send(2,LoginCredentials(student.login,scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);student.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(student.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(student.sessionId,1,student.uid)),"mentoring cold Auth approval"))return false;}
    auto roster=CharacterRecord(student.pid,student.name,0,student.level);roster.resize(roster.size()-14);roster.insert(roster.end(),{0,student.level});AppendNumber(roster,0);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(student.pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,student.client.value,student.row,student.sessionId,student.uid,roster,nullptr,scripted?expiration:0)||!student.Send(10,select))return false;
    Bytes inventory{5};for(unsigned i=0;i<5;++i){auto row=Starter(starterIds[i],static_cast<std::uint16_t>(6+i));inventory.insert(inventory.end(),row.begin(),row.end());}
    if(!CheckStep(student.Read()==Frame(4,inventory)&&student.Read()==guild_creation_live::Snapshot(2),"cold mentor starter rows and properties"))return false;
    const auto pos=student.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==student.x&&ReadNumber(pos,9)==student.y&&student.Read()==Frame(22,Bytes{0,0}),"cold mentor position");
}
}

bool DriveLiveMentoring(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& persisted){
    namespace f=mentoring_sql_live;fixtureWaitClock.Pause();
    MonsterViewer mentor{"GuildTrialA","guildtrial0",8420,9340,false,30},student{"GuildTrialF","guildtrial5",8425,9345,false,2};
    mentor.x=106560;student.x=106720;mentor.y=student.y=7168;mentor.z=student.z=0;
    if(!guild_creation_live::Load(port,auth,mentor,true,false)||!guild_creation_live::Enter(mentor,{})||
       !guild_creation_live::Load(port,auth,student,false,false)||!guild_creation_live::Enter(student,{&mentor}))return false;
    Bytes consent{2,1};AppendNumber(consent,mentor.worldId);if(!student.Send(85,consent))return false;
    for(unsigned i=0;i<5;++i){const auto frame=student.Read();const auto iid=frame.size()>=7?ReadNumber(frame,3):0;
        if(!CheckStep(iid&&frame==Frame(7,f::Starter(iid,static_cast<std::uint16_t>(6+i))),"mentoring exact generated starter"))return false;
        f::starterIds[i]=iid;}
    Bytes mentorResult{43,17,1};AppendText(mentorResult,student.name);Bytes studentResult{43,18,0};AppendText(studentResult,mentor.name);
    if(!CheckStep(mentor.Read()==Frame(68,mentorResult)&&student.Read()==Frame(68,studentResult),"mentoring acceptance results"))return false;
    if(!student.Send(85,Bytes{4})||!mentor.Send(85,Bytes{4})||
       !CheckStep(student.Read()==f::Roster(2,mentor.pid,mentor.name,true,30)&&mentor.Read()==f::Roster(4,student.pid,student.name,true,2),"mentoring live reciprocal rosters"))return false;
    if(!player_trade_live::Logout(mentor,auth,&student)||!player_trade_live::Logout(student,auth)||!persisted())return false;
    MonsterViewer cold{"GuildTrialF","guildtrial5",8425,9345,false,2};cold.x=106720;cold.y=7168;cold.z=0;
    return f::ColdLoad(port,auth,cold)&&guild_creation_live::Enter(cold,{})&&cold.Send(85,Bytes{4})&&
        CheckStep(cold.Read()==f::Roster(2,mentor.pid,mentor.name,false,30),"cold mentor roster")&&
        player_trade_live::Logout(cold,auth)&&CheckStep(listener.WorldPopulation()==0,"mentoring cold reload retired");
}
