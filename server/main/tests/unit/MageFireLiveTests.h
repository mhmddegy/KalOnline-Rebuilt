#pragma once

namespace mage_live {
constexpr std::uint32_t uid=9084,pid=8165,itemId=5590,ownerX=28672,ownerY=7168,monsterX=28640;
constexpr std::uint16_t itemIndex=60085,monsterIndex=60086;

Bytes Inventory() {
    Bytes rows{1};AppendNumber(rows,itemId);AppendNumber(rows,itemIndex,2);rows.push_back(0);
    AppendNumber(rows,1);AppendNumber(rows,1);rows.insert(rows.end(),{100,100,197,0,0,0,0,0,0,0,0});
    return Frame(4,rows);
}

Bytes Snapshot(bool reload) {
    Bytes body{1,0,0,0,0,1,1,60,1,5};
    for(const auto value:{271,271,reload?192:213,213,0,1,0})AppendNumber(body,value,2);
    body.push_back(0);AppendFixtureQword(body,reload?15:0);
    for(const auto value:{5,9,100,100,0,reload?1:3})AppendNumber(body,value,2);
    body.insert(body.end(),{6,6,6,0,0});AppendNumber(body,reload?25:0);
    return Frame(66,body);
}

bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool reload) {
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials("fireacct",scripted?"fixturepass":"secret")),"log in to the MageFire account"))return false;
    if(scripted){
        const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"authenticate the MageFire owner"))return false;
    }
    auto roster=CharacterRecord(pid,"MageFixture",1,9);roster.resize(roster.size()-8);
    roster.insert(roster.end(),{1,1,60,1,5,0,0,1});AppendNumber(roster,itemIndex,2);
    Bytes selected;AppendNumber(selected,pid);AppendNumber(selected,0);
    const Bytes skills=reload?Bytes{1,2,2}:Bytes{0};
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,selected)&&(!reload||viewer.Read()==Frame(16,skills))&&
          viewer.Read()==mage_fixture::Magic(100,100)&&
          viewer.Read()==RecoveryNotice(17,1000)&&viewer.Read()==Inventory()&&viewer.Read()==Snapshot(reload),
          "load exact MageFire prerequisite/rank, neutral worn sword and full signed state"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==ownerX&&ReadNumber(position,9)==ownerY&&viewer.Read()==Frame(22,Bytes{0,0}),
        "retain the MageFire owner position and neutral map state");
}

bool Enter(MonsterViewer& viewer) {
    const SceneAppearance appearance{1,0,0};
    return viewer.Send(11,Bytes{1,0,0,0,0})&&CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,
        viewer.name,ownerX,&appearance,itemIndex,0,ownerY);
}

bool Progress(MonsterViewer& viewer) {
    return CheckStep(viewer.Send(41,Bytes{2})&&viewer.Read()==RecoveryNotice(24,2)&&viewer.Read()==Frame(81,Bytes{2,1})&&
        viewer.Send(42,Bytes{2})&&viewer.Read()==RecoveryNotice(24,1)&&viewer.Read()==Frame(81,Bytes{2,2}),
        "learn actual MageFire rank1 and upgrade rank2 with exact paid SU2/SU1");
}

bool Logout(MonsterViewer& viewer,SOCKET auth,mainsvrt::CClientListener& listener) {
    return CheckStep(shutdown(viewer.client.value,SD_SEND)==0&&
        (auth==INVALID_SOCKET||CheckAuthLogout(auth,viewer.sessionId,"release MageFire account",uid))&&
        SocketEnded(viewer.client.value)&&listener.WorldPopulation()==0,"retire the MageFire resident through the ordinary save path");
}
}

bool DriveLiveMageFire(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,const std::function<bool()>& finishProgressionBeforeCombat,
    const std::function<bool()>& finishBeforeReload) {
    MonsterViewer owner{"MageFixture","fireacct",mage_live::pid,mage_live::uid,true,9,mage_live::itemIndex};
    owner.x=mage_live::ownerX;owner.y=mage_live::ownerY;owner.z=0;owner.characterClass=1;
    fixtureWaitClock.Pause();
    if(!mage_live::Load(port,auth,owner,false)||!mage_live::Enter(owner))return false;
    ArenaMonster monster{mage_live::monsterIndex,mage_live::monsterX,mage_live::ownerY,272};
    auto entered=owner.Read();const bool generated=entered.size()>=3&&entered[2]==51;
    if(generated){if(!CheckStep(CheckArenaMonsterCreate(entered,monster),"bind an earlier generated MageFire target"))return false;entered=owner.Read();}
    if(!CheckStep(entered==Frame(28,Bytes{0}),"enter the MageFire arena")||!mage_live::Progress(owner)||!finishProgressionBeforeCombat())return false;
    const auto origin=fixtureWaitClock.Read();const DWORD before=fixtureChatTick.load();
    const DWORD start=(std::max)(before+1000,monsterExperienceStartTick);
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,before)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,start)||
       (!generated&&!CheckStep(CheckArenaMonsterCreate(owner.Read(),monster),"generate exact level9 HP272 target")))return false;
    if(!mage_fixture::Prepare(owner,monster.id)||
       !mage_fixture::Cast(owner,listener,start,monster.id,128,206,12)||
       !mage_fixture::Cast(owner,listener,start+1900,monster.id,128,199,24)||
       !mage_fixture::Cast(owner,listener,start+3800,monster.id,16,192,25,nullptr,true)||
       !GroundViewerQuiet(owner)||!mage_live::Logout(owner,auth,listener)||!finishBeforeReload())return false;
    MonsterViewer returned{"MageFixture","fireacct",mage_live::pid,mage_live::uid,true,9,mage_live::itemIndex};
    returned.x=mage_live::ownerX;returned.y=mage_live::ownerY;returned.z=0;returned.characterClass=1;
    return mage_live::Load(port,auth,returned,true)&&mage_live::Enter(returned)&&
        CheckStep(returned.worldId!=owner.worldId&&returned.Read()==Frame(28,Bytes{0}),
            "reenter from normal Auth/Data selection with rank2/SU1 MP192 EXP15 Rage25 and retired target absent")&&
        GroundViewerQuiet(returned)&&mage_live::Logout(returned,auth,listener);
}
