#pragma once

namespace player_combat_live {
constexpr std::uint32_t firstUid=9063,secondUid=9064,firstPid=8144,secondPid=8145;
constexpr std::uint32_t firstX=19456,secondX=19488,y=7168,swordIid=5490;
constexpr std::uint16_t swordIndex=60065;
Bytes Id(std::uint32_t value){Bytes body;AppendNumber(body,value);return body;}
Bytes Inventory(bool first){
    Bytes body{static_cast<std::uint8_t>(first?1:0)};
    if(first){AppendNumber(body,swordIid);AppendNumber(body,swordIndex,2);body.push_back(0);AppendNumber(body,1);AppendNumber(body,1);
        body.insert(body.end(),{100,100,197,0,0,0,0,0,0,0,0});}
    return Frame(4,body);
}
Bytes Snapshot(bool first,bool reloaded){
    Bytes body{0,0,static_cast<std::uint8_t>(first&&reloaded?3:0)};AppendNumber(body,0,2);body.insert(body.end(),{60,1,1,1,5});
    for(const auto value:{149,149,157,157,first?1016:16,1,0})AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);
    for(const auto value:{first?20:21,first?20:33,0xfffc,0xfffd,0})AppendNumber(body,value,2);
    AppendNumber(body,0,2);body.insert(body.end(),9,0);return Frame(66,body);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool first,bool reloaded){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(first?"combataccta":"combatacctb",scripted?"fixturepass":"secret")),"log in owned player combat participant"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve player combat account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,static_cast<std::uint8_t>(first?1:0)});
    if(first)AppendNumber(roster,swordIndex,2);
    Bytes selection=Id(viewer.pid);AppendNumber(selection,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,selection),"select ordinary player combat character"))return false;
    if(first){
        if(!CheckStep(viewer.Read()==Frame(69,Bytes{9,0xf8,3})&&viewer.Read()==Frame(69,Bytes{27,20,0,20,0})&&
            viewer.Read()==Frame(69,Bytes{17,0xe8,3}),"activate exact fixed20 sword hit, attack and speed"))return false;
    }
    if(!CheckStep(viewer.Read()==Inventory(first)&&viewer.Read()==Snapshot(first,reloaded),"load full inventory and GRole property snapshot"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==viewer.x&&
        ReadNumber(position,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"load persisted player combat coordinates and map");
}
Bytes Scene(const MonsterViewer& viewer,bool first,std::uint32_t state){
    return PlayerScene(viewer.worldId,viewer.name,liveAppearance,viewer.x,0,state,false,1,first?swordIndex:0,viewer.y);
}
bool Enter(MonsterViewer& viewer,bool first,MonsterViewer* peer=nullptr,std::uint32_t peerState=0x2000){
    if(!CheckStep(viewer.Send(11,Bytes{1,0,0,0,0}),"enter player combat participant normally")||
       !CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&liveAppearance,first?swordIndex:0,0,viewer.y))return false;
    if(peer&&!CheckStep(viewer.Read()==Scene(*peer,!first,peerState),"receive exact existing player peer scene"))return false;
    return CheckStep(viewer.Read()==Frame(28,Bytes{0}),"complete player combat entry with neutral scene state")&&
        (!peer||CheckStep(peer->Read()==Scene(viewer,first,0),"announce player combat entrant before protection"));
}
bool Fence(MonsterViewer& viewer,std::uint8_t permitted){
    return CheckStep(viewer.Send(27,{})&&viewer.Read()==Frame(93,Bytes{permitted}),"receive exact player combat exit permission");
}
bool Attack(MonsterViewer& owner,const MonsterViewer& target){
    Bytes body{0};AppendNumber(body,target.worldId);return owner.Send(15,body);
}
bool Pk(MonsterViewer& owner,MonsterViewer& observer,bool enabled){
    const auto choice=enabled?1u:2u;Bytes state=Id(owner.worldId);AppendNumber(state,enabled?256u:0u);
    return CheckStep(owner.Send(51,Id((15032u<<16)|choice))&&owner.Read()==Frame(46,state)&&observer.Read()==Frame(46,state)&&
        owner.Read()==Frame(74,Id(75100u+choice)),"apply authored PK state before quest continuation");
}
bool Logout(MonsterViewer& viewer,SOCKET auth,MonsterViewer* peer=nullptr){
    if(!CheckStep(shutdown(viewer.client.value,SD_SEND)==0,"retire player combat participant normally"))return false;
    if(peer&&!CheckStep(peer->Read()==Frame(55,Id(viewer.worldId)),"remove retired player combat peer"))return false;
    return (auth==INVALID_SOCKET||CheckAuthLogout(auth,viewer.sessionId,"release player combat account",viewer.uid))&&
        CheckStep(SocketEnded(viewer.client.value),"finish player combat transport retirement");
}
} // namespace player_combat_live

bool DriveLivePlayerCombat(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishFirstSaveBeforeReload,const std::function<bool()>& finishFinalSaves){
    MonsterViewer first{"CombatFixtureA","combataccta",player_combat_live::firstPid,player_combat_live::firstUid,false,2};
    first.x=player_combat_live::firstX;first.y=player_combat_live::y;first.z=0;
    MonsterViewer second{"CombatFixtureB","combatacctb",player_combat_live::secondPid,player_combat_live::secondUid,false,2};
    second.x=player_combat_live::secondX;second.y=player_combat_live::y;second.z=0;
    if(!player_combat_live::Load(port,auth,first,true,false)||!player_combat_live::Enter(first,true)||
       !player_combat_live::Load(port,auth,second,false,false)||!player_combat_live::Enter(second,false,&first)||
       !CheckClientActionRelays(first,second,INVALID_SOCKET)||
       !CheckClientResting(first,second,INVALID_SOCKET)||
       !player_combat_live::Attack(first,second)||!player_combat_live::Fence(first,1)||!player_combat_live::Fence(second,1)||
       !player_combat_live::Attack(second,first)||!player_combat_live::Fence(first,1)||!player_combat_live::Fence(second,1)||
       !player_combat_live::Pk(first,second,true))return false;
    fixtureChatTick.store(fixtureChatTick.load()+2000);
    listener.SeedHandshake(3);
    Bytes result=player_combat_live::Id(first.worldId);AppendNumber(result,second.worldId);AppendNumber(result,22,2);AppendNumber(result,0,2);result.push_back(1);
    if(!CheckStep(player_combat_live::Attack(first,second)&&first.Read()==Frame(62,result)&&second.Read()==Frame(62,result),
          "deliver exact nonlethal player damage22 to attacker and target")||
       !player_combat_live::Pk(first,second,false)||!player_combat_live::Attack(first,second)||
       !player_combat_live::Fence(first,1)||!player_combat_live::Fence(second,0)||
       !player_combat_live::Logout(first,auth,&second)||!finishFirstSaveBeforeReload())return false;
    MonsterViewer reloaded{"CombatFixtureA","combataccta",player_combat_live::firstPid,player_combat_live::firstUid,false,2};
    reloaded.x=player_combat_live::firstX;reloaded.y=player_combat_live::y;reloaded.z=0;
    return player_combat_live::Load(port,auth,reloaded,true,true)&&player_combat_live::Enter(reloaded,true,&second,0)&&
        player_combat_live::Attack(reloaded,second)&&player_combat_live::Fence(reloaded,1)&&player_combat_live::Fence(second,0)&&
        player_combat_live::Logout(reloaded,auth,&second)&&player_combat_live::Logout(second,auth)&&finishFinalSaves()&&
        CheckStep(listener.WorldPopulation()==0,"finish player combat saves and reload with no entered players");
}
