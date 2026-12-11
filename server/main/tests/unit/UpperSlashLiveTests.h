#pragma once

namespace upper_live {
constexpr std::uint32_t uid=9052,pid=8133,itemId=5464,ownerX=15360,ownerY=7168,monsterX=15328;
constexpr std::uint16_t itemIndex=60050,monsterIndex=60051;

Bytes Inventory() {
    Bytes rows{1};AppendNumber(rows,itemId);AppendNumber(rows,itemIndex,2);rows.push_back(0);
    AppendNumber(rows,1);AppendNumber(rows,1);rows.insert(rows.end(),{100,100,0,0,0,0,0,0,0,0,0});
    return Frame(4,rows);
}

Bytes Snapshot(bool reload) {
    Bytes body{1,0,0,0,0,60,1,1,1,5};
    for(const auto value:{548,548,reload?290:341,341,1016,1,0})AppendNumber(body,value,2);
    body.push_back(0);AppendFixtureQword(body,reload?15:0);
    for(const auto value:{121,121,0xfffc,0xfffd,0,reload?1:3})AppendNumber(body,value,2);
    body.insert(body.end(),5,0);AppendNumber(body,reload?54:0);
    return Frame(66,body);
}

bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool reload) {
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials("upperacct",scripted?"fixturepass":"secret")),"log in to the UpperSlash account"))return false;
    if(scripted){
        const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"authenticate the UpperSlash owner"))return false;
    }
    auto roster=CharacterRecord(pid,"UpperFixture",0,25);roster.resize(roster.size()-8);
    roster.insert(roster.end(),{60,1,1,1,5,0,0,1});AppendNumber(roster,itemIndex,2);
    Bytes selected;AppendNumber(selected,pid);AppendNumber(selected,0);
    const Bytes skills=reload?Bytes{2,3,5,7,2}:Bytes{1,3,5};
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,selected)&&viewer.Read()==Frame(16,skills)&&
          viewer.Read()==RecoveryNotice(9,1016)&&viewer.Read()==Frame(69,Bytes{27,121,0,121,0})&&
          viewer.Read()==RecoveryNotice(17,1000)&&viewer.Read()==Inventory()&&viewer.Read()==Snapshot(reload),
          "load exact UpperSlash prerequisite/rank, neutral worn sword and full signed state"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==ownerX&&ReadNumber(position,9)==ownerY&&viewer.Read()==Frame(22,Bytes{0,0}),
        "retain the UpperSlash owner position and neutral map state");
}

bool Enter(MonsterViewer& viewer) {
    return viewer.Send(11,Bytes{1,0,0,0,0})&&CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,
        viewer.name,ownerX,&liveAppearance,itemIndex,0,ownerY);
}

bool Progress(MonsterViewer& viewer) {
    return CheckStep(viewer.Send(41,Bytes{7})&&viewer.Read()==RecoveryNotice(24,2)&&viewer.Read()==Frame(81,Bytes{7,1})&&
        viewer.Send(42,Bytes{7})&&viewer.Read()==RecoveryNotice(24,1)&&viewer.Read()==Frame(81,Bytes{7,2}),
        "learn actual UpperSlash rank1 and upgrade rank2 with exact paid SU2/SU1");
}

bool Logout(MonsterViewer& viewer,SOCKET auth,mainsvrt::CClientListener& listener) {
    return CheckStep(shutdown(viewer.client.value,SD_SEND)==0&&
        (auth==INVALID_SOCKET||CheckAuthLogout(auth,viewer.sessionId,"release UpperSlash account",uid))&&
        SocketEnded(viewer.client.value)&&listener.WorldPopulation()==0,"retire the UpperSlash resident through the ordinary save path");
}
}

bool DriveLiveUpperSlash(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,const std::function<bool()>& finishProgressionBeforeCombat,
    const std::function<bool()>& finishBeforeReload) {
    MonsterViewer owner{"UpperFixture","upperacct",upper_live::pid,upper_live::uid,true,25,upper_live::itemIndex};
    owner.x=upper_live::ownerX;owner.y=upper_live::ownerY;owner.z=0;
    fixtureWaitClock.Pause();
    if(!upper_live::Load(port,auth,owner,false)||!upper_live::Enter(owner))return false;
    ArenaMonster monster{upper_live::monsterIndex,upper_live::monsterX,upper_live::ownerY,549};
    auto entered=owner.Read();const bool generated=entered.size()>=3&&entered[2]==51;
    if(generated){if(!CheckStep(CheckArenaMonsterCreate(entered,monster),"bind an earlier generated UpperSlash target"))return false;entered=owner.Read();}
    if(!CheckStep(entered==Frame(28,Bytes{0}),"enter the UpperSlash arena")||!upper_live::Progress(owner)||!finishProgressionBeforeCombat())return false;
    const auto origin=fixtureWaitClock.Read();const DWORD before=fixtureChatTick.load();
    const DWORD start=(std::max)(before+1000,monsterExperienceStartTick);
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,before)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,start)||
       (!generated&&!CheckStep(CheckArenaMonsterCreate(owner.Read(),monster),"generate exact level25 HP549 target")))return false;
    if(!upper_fixture::Cast(owner,listener,start,monster.id,221,324,22)||
       !upper_fixture::Cast(owner,listener,start+500,monster.id,110,307,33)||
       !upper_fixture::Kill(owner,listener,start+1500,monster.id,218,290,54,15,15)||
       !GroundViewerQuiet(owner)||!upper_live::Logout(owner,auth,listener)||!finishBeforeReload())return false;
    MonsterViewer returned{"UpperFixture","upperacct",upper_live::pid,upper_live::uid,true,25,upper_live::itemIndex};
    returned.x=upper_live::ownerX;returned.y=upper_live::ownerY;returned.z=0;
    return upper_live::Load(port,auth,returned,true)&&upper_live::Enter(returned)&&
        CheckStep(returned.worldId!=owner.worldId&&returned.Read()==Frame(28,Bytes{0}),
            "reenter from normal Auth/Data selection with rank2/SU1 MP290 EXP15 Rage54 and retired target absent")&&
        GroundViewerQuiet(returned)&&upper_live::Logout(returned,auth,listener);
}
