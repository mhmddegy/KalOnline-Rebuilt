#pragma once
namespace player_lethal_live {
constexpr std::uint32_t firstUid=9063,secondUid=9064,firstPid=8144,secondPid=8145;
constexpr std::uint16_t swordIndex=60066;
constexpr std::uint32_t swordIid=5490;
using player_combat_live::Id;
Bytes Inventory(bool first){
    Bytes body{static_cast<std::uint8_t>(first?1:0)};
    if(first){AppendNumber(body,swordIid);AppendNumber(body,swordIndex,2);body.push_back(0);AppendNumber(body,1);AppendNumber(body,1);
        body.insert(body.end(),{100,100,197,0,0,0,0,0,0,0,0});}
    else {AppendNumber(body,5492);AppendNumber(body,60070,2);body.push_back(0);AppendNumber(body,0);AppendNumber(body,3);body[0]=1;}
    return Frame(4,body);
}
Bytes Snapshot(bool first,bool knockedOut){
    Bytes body{0,0,static_cast<std::uint8_t>(0)};AppendNumber(body,0,2);body.insert(body.end(),{60,1,1,1,5});
    for(const auto value:{knockedOut?0:149,149,157,157,first?1016:16,1,0})AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);
    for(const auto value:{first?200:21,first?200:33,0xfffc,0xfffd,0})AppendNumber(body,value,2);
    AppendNumber(body,0,2);body.insert(body.end(),9,0);return Frame(66,body);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool first,bool knockedOut,bool emptyVictim=false){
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
        if(!CheckStep(viewer.Read()==Frame(69,Bytes{9,0xf8,3})&&viewer.Read()==Frame(69,Bytes{27,200,0,200,0})&&
            viewer.Read()==Frame(69,Bytes{17,0xe8,3}),"activate exact fixed200 sword hit, attack and speed"))return false;
    }
    if(!CheckStep(viewer.Read()==(emptyVictim && !first ? Frame(4,Bytes{0}) : Inventory(first))&&viewer.Read()==Snapshot(first,knockedOut),"load full inventory and GRole property snapshot"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==viewer.x&&
        ReadNumber(position,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"load persisted player combat coordinates and map");
}

bool Enter(MonsterViewer& viewer,MonsterViewer* peer=nullptr,std::uint32_t peerState=0x2000,
           std::uint16_t peerDirection=1,std::uint32_t state=0) {
    if(!CheckStep(viewer.Send(11,{1,0,0,0,0}),"enter lethal combat participant")||
       !CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&liveAppearance,viewer.Weapon(),state,viewer.y))return false;
    if(peer&&!CheckStep(viewer.Read()==PlayerScene(peer->worldId,peer->name,liveAppearance,peer->x,peer->z,peerState,false,peerDirection,peer->Weapon(),peer->y),"receive exact lethal incumbent scene"))return false;
    return CheckStep(viewer.Read()==Frame(28,{0}),"complete lethal world entry")&&
        (!peer||CheckStep(peer->Read()==PlayerScene(viewer.worldId,viewer.name,liveAppearance,viewer.x,viewer.z,state,false,1,viewer.Weapon(),viewer.y),"announce lethal participant with exact KO state"));
}
} // namespace player_lethal_live

bool DriveLivePlayerLethal(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishKoBeforeReload,
    const std::function<bool(std::uint32_t,std::uint32_t,std::uint32_t)>& finishFinalSaves) {
    using namespace player_lethal_live;
    MonsterViewer a{"CombatFixtureA","combataccta",firstPid,firstUid,true,2};a.weaponIndex=swordIndex;a.x=19456;a.y=7168;a.z=0;
    MonsterViewer b{"CombatFixtureB","combatacctb",secondPid,secondUid,false,2};b.x=19488;b.y=7168;b.z=0;
    if(!Load(port,auth,a,true,false)||!Enter(a)||!Load(port,auth,b,false,false)||!Enter(b,&a)||
       !player_combat_live::Attack(a,b)||!player_combat_live::Fence(a,1)||!player_combat_live::Fence(b,1)||
       !private_shop_session::SetTitle(b,"Death stall")||!private_shop_session::Add(b,5492,3,9)||
       !private_shop_session::Query(a,b)||!CheckStep(a.Read()==private_shop_session::Snapshot(b,0,{private_shop_session::Listing(5492,60070,3,9)}),"read exact live stock before opening")||
       !private_shop_session::Open(b,a,7,"Death stall")||!player_combat_live::Pk(a,b,true))return false;
    fixtureChatTick.store(fixtureChatTick.load()+2000);listener.SeedHandshake(3);
    Bytes penalty{3};AppendNumber(penalty,a.worldId);
    auto death=Id(b.worldId);death.push_back(9);
    auto result=Id(a.worldId);AppendNumber(result,b.worldId);AppendNumber(result,149,2);AppendNumber(result,0,2);result.push_back(1);
    const auto close=private_shop_session::Action(b.worldId,0);
    if(!CheckStep(player_combat_live::Attack(a,b)&&b.Read()==Frame(95,penalty)&&a.Read()==close&&b.Read()==close&&a.Read()==Frame(61,death)&&
       b.Read()==Frame(61,death)&&a.Read()==Frame(62,result)&&b.Read()==Frame(62,result),"PK private95, public death61 and full149 result62 in exact per-viewer order")||
       !private_shop_session::Query(a,b)||!CheckStep(a.Read()==private_shop_session::Snapshot(b,0,{}),"lethal KO cleared live shop map without touching owned stock")||
       !private_shop_session::Query(a,b,1)||!CheckStep(a.Read()==private_shop_session::Title(b.worldId,"Death stall"),"lethal shop close retains title")||
       !player_combat_live::Pk(a,b,false)||!player_combat_live::Fence(b,0)||
       !player_combat_live::Logout(b,auth,&a)||!finishKoBeforeReload())return false;
    MonsterViewer reloaded{"CombatFixtureB","combatacctb",secondPid,secondUid,false,2};reloaded.x=19488;reloaded.y=7168;reloaded.z=0;
    if(!Load(port,auth,reloaded,false,true)||!Enter(reloaded,&a,0,0x2000,2)||
       !CheckStep(reloaded.Send(37,{})&&reloaded.Read()==RecoveryNotice(7,149)&&reloaded.Read()==RecoveryNotice(8,157),"revive normally reloaded KO with full vitals and no level2 EXP notice"))return false;
    const auto offer=reloaded.Read();
    if(!CheckStep(offer.size()==17&&offer[2]==70&&offer[3]==0&&offer[16]==0&&ReadNumber(offer,12)==16168&&
       ReadNumber(offer,4)>=257298&&ReadNumber(offer,4)<=257362&&ReadNumber(offer,8)>=259358&&ReadNumber(offer,8)<=259422&&
       reloaded.Read()==Frame(22,{0,0}),"bind real bounded revival coordinates and destination map"))return false;
    if(!CheckStep(reloaded.Send(37,{})&&reloaded.Send(18,{0,23,0,0,0}),"keep pending revival unchanged on duplicate and zero ACK")||
       !player_combat_live::Fence(reloaded,1))return false;
    Bytes state=Id(reloaded.worldId);AppendNumber(state,0);
    if(!CheckStep(reloaded.Send(18,{1,23,0,0,0})&&a.Read()==Frame(55,Id(reloaded.worldId))&&reloaded.Read()==Frame(46,state),"acknowledge real destination, remove old scene and clear KO with same identity"))return false;
    reloaded.x=ReadNumber(offer,4);reloaded.y=ReadNumber(offer,8);reloaded.z=23;
    if(!player_combat_live::Fence(reloaded,1)||!player_combat_live::Logout(a,auth)||!player_combat_live::Logout(reloaded,auth))return false;
    return finishFinalSaves(reloaded.x,reloaded.y,reloaded.z)&&CheckStep(listener.WorldPopulation()==0,"finish lethal persistence and reload with no entered players");
}

// Exercises a neutral attacker defeating an empty-inventory PK victim through a real Data peer.
bool DriveLivePkVictim(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener,
    const std::function<bool()>& verifyKo, const std::function<bool()>& verifyFinal, bool dropItem=false) {
    using namespace player_lethal_live;
    MonsterViewer a{"CombatFixtureA","combataccta",firstPid,firstUid,true,2}; a.weaponIndex=swordIndex; a.x=19456; a.y=7168; a.z=0;
    MonsterViewer b{"CombatFixtureB","combatacctb",secondPid,secondUid,false,2}; b.x=19488; b.y=7168; b.z=0;
    if (!Load(port,auth,a,true,false)||!Enter(a)||!Load(port,auth,b,false,false,!dropItem)||!Enter(b,&a)||
        !player_combat_live::Attack(a,b)||!player_combat_live::Fence(a,1)||!player_combat_live::Attack(b,a)||!player_combat_live::Fence(b,1)||
        !player_combat_live::Pk(b,a,true)) return false;
    fixtureChatTick.store(fixtureChatTick.load()+2000); listener.SeedHandshake(dropItem?17:3);
    auto notice=Id(b.worldId); notice.insert(notice.begin(),5);
    auto death=Id(b.worldId); death.push_back(9);
    auto result=Id(a.worldId); AppendNumber(result,b.worldId); AppendNumber(result,149,2); AppendNumber(result,0,2); result.push_back(1);
    if (!player_combat_live::Attack(a,b)) return false;
    if (dropItem) {
        Bytes removal=Id(5492); removal.push_back(11);
        if (!CheckStep(b.Read()==Frame(8,removal), "PK drop removes owned item reason11")) return false;
        const auto ground=a.Read();
        if (!CheckStep(ground.size()==21&&ground[2]==54&&(ground[3]|(static_cast<unsigned>(ground[4])<<8))==60070&&ReadNumber(ground,5)!=0&&
            ReadNumber(ground,17)==3&&b.Read()==ground, "PK dropped stack appears to both clients")) return false;
        const auto dx=static_cast<std::int64_t>(ReadNumber(ground,9))-b.x;
        const auto dy=static_cast<std::int64_t>(ReadNumber(ground,13))-b.y;
        if (!CheckStep(std::abs(dx)>=8&&std::abs(dx)<=16&&std::abs(dy)>=8&&std::abs(dy)<=16,
            "PK drop scatter is within original bounds")) return false;
    }
    if (!CheckStep(b.Read()==Frame(95,Bytes{2})&&a.Read()==Frame(95,notice)&&
        a.Read()==Frame(61,death)&&b.Read()==Frame(61,death)&&a.Read()==Frame(62,result)&&b.Read()==Frame(62,result),
        "live PK victim defeat and exact notices")||!player_combat_live::Fence(b,0)||
        !player_combat_live::Logout(b,auth,&a)||!verifyKo()||!player_combat_live::Logout(a,auth)||!verifyFinal()) return false;
    return CheckStep(listener.WorldPopulation()==0,"finish PK victim SQL retirement");
}
