#pragma once

namespace player_autosave_live {
constexpr std::uint32_t uid=9058;
constexpr std::uint32_t pid=8139;
constexpr std::uint32_t coordinate=128;

Bytes Snapshot(std::uint16_t hp,std::uint16_t mp)
{
    Bytes body{0,0,0};AppendNumber(body,0,2);
    body.insert(body.end(),{60,1,1,1,5});
    for(const auto value:{hp,std::uint16_t{149},mp,std::uint16_t{157},std::uint16_t{16},std::uint16_t{1},std::uint16_t{0}})
        AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);
    for(const auto value:{21,33,0xfffc,0xfffd,0})AppendNumber(body,value,2);
    AppendNumber(body,0,2);body.insert(body.end(),9,0);
    return Frame(66,body);
}

bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& owner,bool reload)
{
    const bool scriptedAuth=auth!=INVALID_SOCKET;
    if(!NegotiateClient(owner.client,port,owner.row))return false;
    owner.requestRow=owner.row;
    if(!CheckStep(owner.Send(2,LoginCredentials("saveacct",scriptedAuth?"fixturepass":"secret")),"log in to periodic autosave account"))return false;
    if(scriptedAuth){
        const auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(owner.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)),"approve periodic autosave account"))return false;
    }
    auto roster=CharacterRecord(pid,"AutosaveFixture",0,2);
    roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    Bytes selection;AppendNumber(selection,pid);AppendNumber(selection,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scriptedAuth?expiration:0)||
       !CheckStep(owner.Send(10,selection)&&owner.Read()==Frame(4,Bytes{0})&&owner.Read()==Snapshot(reload?11:10,reload?11:10),"select exact autosave snapshot and empty inventory"))return false;
    const auto position=owner.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==coordinate&&ReadNumber(position,9)==coordinate&&owner.Read()==Frame(22,Bytes{0,0}),"load persisted autosave coordinates and map");
}

bool Logout(MonsterViewer& owner,SOCKET auth,mainsvrt::CClientListener& listener)
{
    return CheckStep(shutdown(owner.client.value,SD_SEND)==0&&
        (auth==INVALID_SOCKET||CheckAuthLogout(auth,owner.sessionId,"release autosave account",uid))&&
        SocketEnded(owner.client.value)&&listener.WorldPopulation()==0,"retire periodic autosave session normally");
}

bool PeriodicVisit(MonsterViewer& owner,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,DWORD gameTick,std::uint16_t vital)
{
    return AutosaveVisits(waitLoop,wake,1,gameTick)&&
        CheckStep(owner.Read()==RecoveryNotice(7,vital)&&owner.Read()==RecoveryNotice(8,vital),"first loaded visit recovers HP then MP once")&&
        AutosaveVisits(waitLoop,wake,598,gameTick)&&
        CheckStep(SocketsQuiet(owner.client.value),"loaded-only autosave has no extra client output through599 visits")&&
        AutosaveVisits(waitLoop,wake,1,gameTick)&&
        CheckStep(SocketsQuiet(owner.client.value),"loaded-only autosave has no extra client output at600 visits");
}
} // namespace player_autosave_live

bool DriveLivePlayerAutosave(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,const std::function<bool()>& finishFirstAutosave,
    const std::function<bool()>& finishBeforeReload,const std::function<bool()>& finishReloadAutosave)
{
    MonsterViewer owner{"AutosaveFixture","saveacct",player_autosave_live::pid,player_autosave_live::uid,false,2};
    owner.x=player_autosave_live::coordinate;owner.y=player_autosave_live::coordinate;owner.z=0;
    const DWORD fixedGameTick=fixtureChatTick.load();
    std::uint32_t storageActorId=0;
    if(!player_autosave_live::Load(port,auth,owner,false)||
       !player_autosave_live::PeriodicVisit(owner,waitLoop,wake,fixedGameTick,11)||!finishFirstAutosave()||
       !CheckStep(owner.Send(11,Bytes{1,0,0,0,0}),"enter autosaved character after connected persistence readback")||
       !CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,owner.x,&liveAppearance,0,0,owner.y)||
       !CheckStaticActorAnnouncements(owner.client.value,owner.row,storageActorId,true)||
       !CheckStep(owner.Read()==Frame(28,Bytes{0}),"finish guildless autosave world entry")||
       !player_autosave_live::Logout(owner,auth,listener)||!finishBeforeReload())return false;
    MonsterViewer returned{"AutosaveFixture","saveacct",player_autosave_live::pid,player_autosave_live::uid,false,2};
    returned.x=player_autosave_live::coordinate;returned.y=player_autosave_live::coordinate;returned.z=0;
    return player_autosave_live::Load(port,auth,returned,true)&&
        player_autosave_live::PeriodicVisit(returned,waitLoop,wake,fixedGameTick,12)&&finishReloadAutosave()&&
        player_autosave_live::Logout(returned,auth,listener);
}
