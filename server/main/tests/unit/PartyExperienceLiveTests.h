#pragma once

namespace party_exp_live {
constexpr std::uint32_t firstUid=9080,secondUid=9081,firstPid=8161,secondPid=8162;
Bytes Inventory(bool sword){
    Bytes body{static_cast<std::uint8_t>(sword?1:0)};
    if(sword){AppendNumber(body,party_exp_session::swordIid);AppendNumber(body,party_exp_session::swordIndex,2);
        body.push_back(0);AppendNumber(body,1);AppendNumber(body,1);body.insert(body.end(),{100,100,0,0,0,0,0,0,0,0,0});}
    return Frame(4,body);
}
Bytes Snapshot(bool sword,bool reloaded){
    Bytes body{0,0,0};AppendNumber(body,0,2);body.insert(body.end(),{60,1,1,1,5});
    for(const auto value:{reloaded?167:149,reloaded?167:149,reloaded?165:157,reloaded?165:157,sword?1016:16,1,0})AppendNumber(body,value,2);
    body.push_back(0);AppendFixtureQword(body,reloaded?3:0);
    for(const auto value:{sword?(reloaded?122:121):(reloaded?22:21),sword?(reloaded?122:121):(reloaded?34:33),0xfffc,0xfffd,reloaded?5:0})AppendNumber(body,value,2);
    AppendNumber(body,reloaded?1:0,2);body.insert(body.end(),9,0);return Frame(66,body);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool reloaded){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(viewer.armed?"pexpaccta":"pexpacctb",scripted?"fixturepass":"secret")),"log in owned party EXP account"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve owned party EXP account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,reloaded?3:2);roster.resize(roster.size()-8);
    roster.insert(roster.end(),{60,1,1,1,5,0,0,static_cast<std::uint8_t>(viewer.armed?1:0)});
    if(viewer.armed)AppendNumber(roster,party_exp_session::swordIndex,2);
    auto request=party_exp_session::Id(viewer.pid);AppendNumber(request,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,request),"select owned party EXP participant"))return false;
    if(viewer.armed&&!CheckStep(viewer.Read()==RecoveryNotice(9,1016)&&viewer.Read()==Frame(69,Bytes{27,
        static_cast<std::uint8_t>(reloaded?122:121),0,static_cast<std::uint8_t>(reloaded?122:121),0})&&viewer.Read()==RecoveryNotice(17,1000),
        "load exact party EXP sword hit, physical pair and speed"))return false;
    if(!CheckStep(viewer.Read()==Inventory(viewer.armed)&&viewer.Read()==Snapshot(viewer.armed,reloaded),"load complete party EXP item and property snapshot"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==viewer.x&&
        ReadNumber(position,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"load exact persisted party EXP position and map");
}
bool Enter(MonsterViewer& viewer,MonsterViewer* peer,ArenaMonster* monster=nullptr){
    if(!CheckStep(viewer.Send(11,Bytes{1,0,0,0,0}),"enter ordinary party EXP participant")||
       !CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&liveAppearance,viewer.Weapon(),0,viewer.y))return false;
    auto next=viewer.Read();
    if(monster&&next.size()>=3&&next[2]==51){
        const auto previousId=monster->id;
        if(!CheckStep(CheckArenaMonsterCreate(next,*monster)&&(!previousId||previousId==monster->id),"bind complete earlier generated HP1 party target during normal entry"))return false;
        next=viewer.Read();
    }else if(monster&&monster->id)return CheckStep(false,"both nearby party entrants must see the same earlier generated target");
    if(peer){if(!CheckStep(next==party_exp_session::Scene(*peer,0x2000),"load complete party EXP existing peer scene"))return false;next=viewer.Read();}
    return CheckStep(next==Frame(28,Bytes{0}),"finish ordinary party EXP entry")&&
        (!peer||CheckStep(peer->Read()==party_exp_session::Scene(viewer,0),"announce party EXP entrant before protection"));
}
bool Logout(MonsterViewer& viewer,SOCKET auth,MonsterViewer* peer=nullptr){
    if(!CheckStep(shutdown(viewer.client.value,SD_SEND)==0,"retire owned party EXP participant"))return false;
    if(peer&&(!party_exp_session::Expect(*peer,party_exp_session::Left(viewer),{peer,&viewer},"retirement removes party EXP slot")||
       !party_exp_session::Expect(*peer,Frame(67,Bytes{36}),{},"retirement dissolves singleton party")||
       !party_exp_session::Expect(*peer,party_exp_session::Removed(viewer),{},"retirement removes party EXP scene")))return false;
    return (auth==INVALID_SOCKET||CheckAuthLogout(auth,viewer.sessionId,"release party EXP account",viewer.uid))&&
        CheckStep(SocketEnded(viewer.client.value),"finish party EXP transport retirement");
}
bool KickAndRejoin(MonsterViewer& a,MonsterViewer& b){
    using namespace party_exp_session;
    Bytes kicked{33};AppendNumber(kicked,b.worldId);
    return CheckStep(b.Send(48,Id(a.worldId)),"live nonleader kick stays quiet")&&Quiet(b,{&a,&b})&&
        CheckStep(a.Send(48,Id(a.worldId)),"live leader self kick stays quiet")&&Quiet(a,{&a,&b})&&
        CheckStep(a.Send(48,Id(b.worldId)),"live leader removes party partner")&&
        Expect(b,Frame(67,Bytes{33}),{&a,&b},"live removed partner gets exact33")&&
        Expect(a,Frame(68,kicked),{&a,&b},"live leader gets removed partner identity")&&
        Expect(a,Frame(67,Bytes{36}),{},"live singleton dissolves")&&Quiet(a,{})&&Quiet(b,{})&&Pair(a,b);
}
} // namespace party_exp_live

bool DriveLivePartyExperience(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,const std::function<bool()>& finishConnected,
    const std::function<bool()>& finishBeforeReload){
    MonsterViewer a{"PartyExpA","pexpaccta",party_exp_live::firstPid,party_exp_live::firstUid,true,2,party_exp_session::swordIndex};
    a.x=party_exp_session::leaderX;a.y=party_exp_session::y;a.z=0;
    MonsterViewer b{"PartyExpB","pexpacctb",party_exp_live::secondPid,party_exp_live::secondUid,false,2};
    b.x=party_exp_session::memberX;b.y=party_exp_session::y;b.z=0;
    ArenaMonster monster{party_exp_session::monsterIndex,party_exp_session::monsterX,party_exp_session::y,1};
    if(!party_exp_live::Load(port,auth,a,false)||!party_exp_live::Enter(a,nullptr,&monster)||
       !party_exp_live::Load(port,auth,b,false)||!party_exp_live::Enter(b,&a,&monster)||!party_exp_session::Pair(a,b)||
       !party_exp_live::KickAndRejoin(a,b))return false;
    const bool generated=monster.id!=0;
    std::fprintf(stderr,"TEST live party EXP existing_target=%u actor=%u\n",generated?1u:0u,monster.id);
    const auto origin=fixtureWaitClock.Read();
    const DWORD before=fixtureChatTick.load();
    const DWORD attackStart=(std::max)(before+1000,monsterExperienceStartTick);
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,before)||
       !AdvanceFixtureTimers(waitLoop,wake,origin+2102,attackStart))return false;
    if(!generated){
        const auto spawn=party_exp_session::Read(a,{&a,&b});
        if(!CheckStep(CheckArenaMonsterCreate(spawn,monster),"bind generated ordinary HP1 party EXP target")||
           !party_exp_session::Expect(b,spawn,{&a,&b},"both owners see exact same party EXP target"))return false;
    }
    listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,monster.id);
    if(!CheckStep(a.Send(15,attack),"kill party EXP target through ordinary C2S15")||
       !party_exp_session::Settle(a,b,monster.id)||
       !party_exp_session::Quiet(a,{&a,&b})||!party_exp_session::Quiet(b,{&a,&b})||!finishConnected()||
       !party_exp_live::Logout(b,auth,&a)||!party_exp_live::Logout(a,auth)||!finishBeforeReload())return false;
    MonsterViewer returnedA{"PartyExpA","pexpaccta",party_exp_live::firstPid,party_exp_live::firstUid,true,3,party_exp_session::swordIndex};
    returnedA.x=a.x;returnedA.y=a.y;returnedA.z=0;
    MonsterViewer returnedB{"PartyExpB","pexpacctb",party_exp_live::secondPid,party_exp_live::secondUid,false,3};
    returnedB.x=b.x;returnedB.y=b.y;returnedB.z=0;
    return party_exp_live::Load(port,auth,returnedA,true)&&party_exp_live::Logout(returnedA,auth)&&
        party_exp_live::Load(port,auth,returnedB,true)&&party_exp_live::Logout(returnedB,auth)&&
        CheckStep(listener.WorldPopulation()==0,"finish party EXP loaded-only reloads without extra saves");
}
