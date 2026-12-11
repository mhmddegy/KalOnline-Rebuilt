#pragma once

namespace archer_passive_live {
using namespace archer_passive_session;
Bytes ClientInventory(){
    Bytes b{1};AppendNumber(b,iid);AppendNumber(b,bowIndex,2);b.push_back(0);AppendNumber(b,1);AppendNumber(b,1);
    b.insert(b.end(),{100,99,197,0,0,0,0,0,0,0,0});return Frame(4,b);
}
Bytes Snapshot(bool reloaded){
    Bytes b{1,0,0};AppendNumber(b,0,2);b.insert(b.end(),{60,1,1,1,5});
    for(auto v:{149,149,157,157,1016,1,0})AppendNumber(b,v,2);b.push_back(0);b.insert(b.end(),8,0);
    for(auto v:{reloaded?122:121,reloaded?122:120,0xfffc,0xfffd,0,reloaded?1:3})AppendNumber(b,v,2);
    b.insert(b.end(),5,0);AppendNumber(b,reloaded?12:0);return Frame(66,b);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& owner,bool reloaded){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(owner.client,port,owner.row))return false;owner.requestRow=owner.row;
    if(!CheckStep(owner.Send(2,LoginCredentials("apassacct",scripted?"fixturepass":"secret")),"log in owned archer passive account"))return false;
    if(scripted){const auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(owner.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)),"approve archer passive account"))return false;}
    auto roster=Id(pid);AppendText(roster,"APassiveFixture");roster.insert(roster.end(),{2,2,0,0,0,0,60,1,1,1,5,0,0,1});AppendNumber(roster,bowIndex,2);
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scripted?expiration:0)||!CheckStep(owner.Send(10,select),"select owned archer passive profile"))return false;
    if(reloaded&&!CheckStep(owner.Read()==Property(12,35)&&owner.Read()==Property(11,22)&&owner.Read()==Frame(16,Bytes{1,2,2}),"reload max/min passive before raw skill snapshot"))return false;
    Bytes physical{27};AppendNumber(physical,reloaded?122:121,2);AppendNumber(physical,reloaded?122:120,2);
    if(!CheckStep(owner.Read()==Property(9,1016)&&owner.Read()==Frame(69,physical)&&owner.Read()==Property(17,1000)&&owner.Read()==ClientInventory()&&owner.Read()==Snapshot(reloaded),
        "activate exact class2 bow and complete persisted property snapshot"))return false;
    const auto position=owner.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&owner.Read()==Frame(22,Bytes{0,0}),"load exact archer passive map/coordinates and valid calendar");
}
bool Enter(MonsterViewer& owner,ArenaMonster& monster){
    const auto appearance=owner.WorldAppearance();
    if(!CheckStep(owner.Send(11,Bytes{1,0,0,0,0}),"enter live archer passive world")||!CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,x,&appearance,bowIndex,0,y))return false;
    auto next=owner.Read();
    if(next.size()>=3&&next[2]==51){if(!CheckStep(CheckArenaMonsterCreate(next,monster),"bind full earlier generated live archer target"))return false;next=owner.Read();}
    return CheckStep(next==Frame(28,Bytes{0}),"finish normal archer passive entry");
}
bool Progress(MonsterViewer& owner,bool upgrade){
    const std::uint8_t rank=upgrade?2:1;
    return CheckStep(owner.Send(upgrade?42:41,Bytes{2})&&owner.Read()==Property(12,120+rank)&&owner.Read()==Property(11,121+rank/2)&&
        owner.Read()==Property(24,upgrade?1:2)&&owner.Read()==Frame(81,Bytes{2,rank}),"live archer max/min before paid SU/rank update");
}
bool Logout(MonsterViewer& owner,SOCKET auth){return CheckStep(shutdown(owner.client.value,SD_SEND)==0,"retire live archer passive")&&
    (auth==INVALID_SOCKET||CheckAuthLogout(auth,owner.sessionId,"release archer passive account",uid))&&CheckStep(SocketEnded(owner.client.value),"finish archer passive retirement");}
} // namespace archer_passive_live

bool DriveLiveArcherPassive(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,
    const std::function<bool()>& finishProgressionBeforeCombat,const std::function<bool()>& finishBeforeReload){
    using namespace archer_passive_session;
    MonsterViewer owner{"APassiveFixture","apassacct",pid,uid,true,2,bowIndex};owner.characterClass=2;owner.x=x;owner.y=y;owner.z=0;
    ArenaMonster monster{monsterIndex,monsterX,y,150};
    if(!archer_passive_live::Load(port,auth,owner,false)||!archer_passive_live::Enter(owner,monster)||!archer_passive_live::Progress(owner,false)||!archer_passive_live::Progress(owner,true)||
        !CheckStep(owner.Send(41,Bytes{2})&&owner.Send(42,Bytes{2}),"live duplicate learn and LV2 rank3 controls")||!GroundViewerQuiet(owner)||!finishProgressionBeforeCombat())return false;
    const bool generated=monster.id!=0;const auto origin=fixtureWaitClock.Read();const DWORD before=fixtureChatTick.load();const auto attackStart=(std::max)(before+1000,monsterExperienceStartTick);
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,before)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,attackStart))return false;
    if(!generated&&!CheckStep(CheckArenaMonsterCreate(owner.Read(),monster),"bind generated full HP150 live archer target"))return false;
    listener.SeedHandshake(3);Bytes request{1};AppendNumber(request,monster.id);auto result=Id(owner.worldId);AppendNumber(result,monster.id);result.insert(result.end(),{122,0,0,0,1});
    if(!CheckStep(owner.Send(15,request)&&owner.Read()==Frame(69,Bytes{35,12,0,0,0})&&owner.Read()==Frame(62,result),"live equipped bow consumes actual122 passive damage and Rage12")||
       !archer_passive_live::Logout(owner,auth)||!finishBeforeReload())return false;
    MonsterViewer reloaded{"APassiveFixture","apassacct",pid,uid,true,2,bowIndex};reloaded.characterClass=2;reloaded.x=x;reloaded.y=y;reloaded.z=0;
    return archer_passive_live::Load(port,auth,reloaded,true)&&archer_passive_live::Logout(reloaded,auth)&&CheckStep(listener.WorldPopulation()==0,"loaded-only archer reload adds no second full save");
}
