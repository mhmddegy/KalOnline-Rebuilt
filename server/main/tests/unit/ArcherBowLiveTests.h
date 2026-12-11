#pragma once

namespace archer_bow_live {
using namespace archer_bow_session;
Bytes Snapshot(bool worn,unsigned rage){
    Bytes b{0,0,0};AppendNumber(b,0,2);b.insert(b.end(),{60,1,1,1,5});
    for(auto v:{149,149,157,157,worn?1016:16,1,0})AppendNumber(b,v,2);
    b.push_back(0);b.insert(b.end(),8,0);
    for(auto v:{worn?20:21,worn?20:33,65532,65533,0,0})AppendNumber(b,v,2);
    b.insert(b.end(),5,0);AppendNumber(b,rage);return Frame(66,b);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& owner,unsigned rage){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(owner.client,port,owner.row))return false;owner.requestRow=owner.row;
    if(!owner.Send(2,LoginCredentials("bowacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!owner.sessionId||!SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)))return false;}
    auto roster=Id(pid);AppendText(roster,"BowFixture");roster.insert(roster.end(),{2,2,0,0,0,0,60,1,1,1,5,0,0,1});AppendNumber(roster,index,2);
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !owner.Send(10,select)||!CheckStep(owner.Read()==Property(9,{1016})&&owner.Read()==Property(27,{20,20})&&
        owner.Read()==Property(17,{1000}),"activate neutral class2 bow through ordinary Data load"))return false;
    auto inventory=Bytes{1};const auto item=Item(false);inventory.insert(inventory.end(),item.begin(),item.end());
    if(!CheckStep(owner.Read()==Frame(4,inventory)&&owner.Read()==Snapshot(true,rage),"load complete bow-only inventory and exact property snapshot"))return false;
    const auto position=owner.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&
        ReadNumber(position,9)==y&&owner.Read()==Frame(22,{0,0}),"load exact archer point and bounded calendar");
}
bool Enter(MonsterViewer& owner){
    const auto appearance=owner.WorldAppearance();
    return owner.Send(11,{1,0,0,0,0})&&CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,x,&appearance,index,0,y)&&
        CheckStep(owner.Read()==Frame(28,{0}),"enter class2 archer normally");
}
bool Logout(MonsterViewer& owner,SOCKET auth){return CheckStep(shutdown(owner.client.value,SD_SEND)==0&&
    (auth==INVALID_SOCKET||CheckAuthLogout(auth,owner.sessionId,"retire bow account",uid))&&SocketEnded(owner.client.value),"finish archer ordinary retirement");}
}

bool DriveLiveArcherBow(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,
                        const std::function<bool()>& finishBeforeReload,const std::function<bool()>& finishFinalSaves){
    using namespace archer_bow_session;
    fixtureWaitClock.Pause();
    MonsterViewer owner{"BowFixture","bowacct",pid,uid,true,2,index};owner.characterClass=2;owner.x=x;owner.y=y;owner.z=0;
    if(!archer_bow_live::Load(port,auth,owner,0)||!archer_bow_live::Enter(owner)||
       !AdvanceFixtureTimers(waitLoop,wake,1000,monsterExperienceStartTick))return false;
    ArenaMonster monster{60111,x-32,y,40};
    if(!CheckStep(CheckArenaMonsterCreate(owner.Read(),monster),"bind live generated bow HP40 target"))return false;
    const auto start=monsterExperienceStartTick+2000;
    if(!Wear(owner,INVALID_SOCKET,false)||!Quiet(owner,INVALID_SOCKET)||!owner.Send(15,[&]{Bytes b{1};AppendNumber(b,monster.id);return b;}())||
       !Quiet(owner,INVALID_SOCKET)||!Wear(owner,INVALID_SOCKET,true)||!Quiet(owner,INVALID_SOCKET)||
       !Attack(owner,listener,monster.id,start,true,2)||!Attack(owner,listener,monster.id,start+1000,true,4,true)||
       !owner.Send(15,[&]{Bytes b{1};AppendNumber(b,monster.id);return b;}())||!Quiet(owner,INVALID_SOCKET)||
       !archer_bow_live::Logout(owner,auth)||!finishBeforeReload())return false;
    MonsterViewer reloaded{"BowFixture","bowacct",pid,uid,true,2,index};reloaded.characterClass=2;reloaded.x=x;reloaded.y=y;reloaded.z=0;
    return archer_bow_live::Load(port,auth,reloaded,4)&&archer_bow_live::Enter(reloaded)&&Wear(reloaded,INVALID_SOCKET,false)&&
        Quiet(reloaded,INVALID_SOCKET)&&archer_bow_live::Logout(reloaded,auth)&&finishFinalSaves()&&
        CheckStep(listener.WorldPopulation()==0,"complete archer kill, selection reload and durable unwear");
}
