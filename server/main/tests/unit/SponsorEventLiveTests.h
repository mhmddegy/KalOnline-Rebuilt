#pragma once

// Real Data38 lookup and real Auth11 event registration on disposable SQL rows.
namespace sponsor_event_live {
constexpr std::uint32_t uid=443210,pid=8861,sponsorUid=443211,sponsorPid=8862,x=19456,y=7168;
using player_combat_live::Id;
bool Drive(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener){
    fixtureWaitClock.Pause();
    MonsterViewer viewer{"SponsorOwner","sponsoracct",pid,uid,false,5};viewer.x=x;viewer.y=y;viewer.z=0;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    const bool scripted=auth!=INVALID_SOCKET;
    if(!viewer.Send(2,LoginCredentials(viewer.login,scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"sponsor Auth approval"))return false;}
    auto roster=CharacterRecord(pid,viewer.name,0,5);roster.resize(roster.size()-14);roster.insert(roster.end(),{0,5});AppendNumber(roster,0);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    if(!CheckStep(viewer.Read()==Frame(4,Bytes{0})&&viewer.Read()==guild_creation_live::Snapshot(5),"sponsor empty inventory and exact properties"))return false;
    const auto pos=viewer.Read();if(!CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==x&&ReadNumber(pos,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"sponsor position"))return false;
    const SceneAppearance appearance{0,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,x,&appearance,0,0,y)||!CheckStep(viewer.Read()==Frame(28,Bytes{0}),"sponsor world entry"))return false;
    const auto request=[&](const char* name,std::uint8_t result){Bytes payload{3};AppendText(payload,name);if(!viewer.Send(68,payload))return false;
        const auto frame=viewer.Read();const auto expected=Frame(68,Bytes{43,result,0});
        if(frame!=expected){std::fprintf(stderr,"Sponsor %s expected %u got:",name,result);for(auto b:frame)std::fprintf(stderr,"%02X",b);std::fputc('\n',stderr);}
        return CheckStep(frame==expected,"sponsor lookup and Auth result");};
    if(!request("MissingSponsor",6)||!request("OfflineSponsor",9)||!request("OfflineSponsor",4))return false;
    return player_combat_live::Logout(viewer,auth)&&CheckStep(listener.WorldPopulation()==0,"sponsor retirement");
}
} // namespace sponsor_event_live
