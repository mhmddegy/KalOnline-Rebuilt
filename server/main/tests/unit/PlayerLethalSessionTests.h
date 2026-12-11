#pragma once

namespace player_lethal_session {
using player_combat_session::Id;
Bytes Marker(const MonsterViewer& viewer,unsigned type,unsigned remaining,unsigned mode) {
    Bytes b=Id(viewer.pid);b.push_back(static_cast<std::uint8_t>(type));AppendNumber(b,remaining);b.push_back(static_cast<std::uint8_t>(mode));return Frame(25,b);
}
bool Finish(SOCKET auth,MonsterViewer& viewer) {
    return CheckAuthLogout(auth,viewer.sessionId,"release lethal combat account",viewer.uid)&&
        CheckStep(SocketEnded(viewer.client.value),"finish lethal participant transport");
}
bool Offer(MonsterViewer& b,SOCKET db,std::uint16_t hp,std::uint16_t mp,bool penalty,unsigned remaining) {
    if(!CheckStep(b.Send(37,{})&&b.Read()==RecoveryNotice(7,hp)&&b.Read()==RecoveryNotice(8,mp),"restore lethal victim HP then MP"))return false;
    if(penalty) {
        Bytes experience{25};AppendFixtureQword(experience,18);AppendFixtureQword(experience,std::uint64_t{0}-1);
        if(!CheckStep(b.Read()==Frame(69,experience),"PK marker64 divides level6 revival loss10 to1"))return false;
    }
    if(remaining&&!CheckStep(ReadFrame(db)==Marker(b,67,remaining,1)&&ReadFrame(db)==Marker(b,65,remaining,1),"remove PK marker67 then KO65 before travel"))return false;
    const auto offer=b.Read();
    if(!CheckStep(offer.size()==17&&offer[2]==70&&offer[3]==0&&ReadNumber(offer,12)==16168&&offer[16]==0&&
        ReadNumber(offer,4)>=257298&&ReadNumber(offer,4)<=257362&&ReadNumber(offer,8)>=259358&&ReadNumber(offer,8)<=259422&&
        b.Read()==Frame(22,{0,0}),"validate complete bounded revival destination and map"))return false;
    b.x=ReadNumber(offer,4);b.y=ReadNumber(offer,8);b.z=23;
    return true;
}
bool Run(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,bool penalty,bool shop=false,bool open=true) {
    MonsterViewer a{"CombatFixtureA","combataccta",8144,9063,true,2};a.weaponIndex=60066;a.x=a.y=2048;a.z=0;
    MonsterViewer b{"CombatFixtureB","combatacctb",8145,9064,false,2};b.x=2080;b.y=2048;b.z=0;
    WorldFixtureLoad stock;if(shop)AppendWorldFixtureGeneral(stock,5492,60070,3,0,197);
    WorldFixtureLoad sword;AppendWorldFixtureSword(sword,5490,60066,FixtureWear::Equipped);sword.verifyEquipment=true;
    sword.activationNotices={RecoveryNotice(9,1016),Frame(69,{27,200,0,200,0}),RecoveryNotice(17,1000)};
    if(!LoadScriptedWorldViewer(port,auth,db,a,arenaArmedStats,sword)||!player_combat_session::Enter(db,a,{})||
       !LoadScriptedWorldViewer(port,auth,db,b,arenaArmedStats,stock)||!player_combat_session::Enter(db,b,{&a})||
       !player_combat_live::Attack(a,b)||!player_combat_live::Fence(a,1)||!player_combat_live::Fence(b,1)||
       (penalty&&!shop&&!player_trade_session::Started(a,b)))return false;
    if(shop) {
        if(!private_shop_session::SetTitle(b,"Death stall")||!private_shop_session::Add(b,5492,3,9)||
           !private_shop_session::Query(a,b)||!CheckStep(a.Read()==private_shop_session::Snapshot(b,0,{private_shop_session::Listing(5492,60070,3,9)}),"cache exact owned stock before lethal shop test")||
           (open&&!private_shop_session::Open(b,a,7,"Death stall")))return false;
    }
    if(!player_combat_live::Pk(a,b,true))return false;
    fixtureChatTick.store(fixtureChatTick.load()+2000);listener.SeedHandshake(3);
    if(!player_combat_live::Attack(a,b)||
       (penalty&&!shop&&!player_trade_session::Ended(a,b,2)))return false;
    Bytes notice{3};AppendNumber(notice,a.worldId);
    const auto death=Frame(61,Bytes{static_cast<std::uint8_t>(b.worldId),static_cast<std::uint8_t>(b.worldId>>8),static_cast<std::uint8_t>(b.worldId>>16),static_cast<std::uint8_t>(b.worldId>>24),9});
    const auto close=private_shop_session::Action(b.worldId,0);
    if(!CheckStep((!penalty||b.Read()==Frame(95,notice))&&
        (!(shop&&open)||(a.Read()==close&&b.Read()==close))&&a.Read()==death&&b.Read()==death,"private PK penalty precedes victim-centered death action")||
       !player_combat_session::Result(a,b,149,1)||!player_combat_live::Fence(b,0)||!CheckStep(SocketsQuiet(db),"no immediate death save or marker attachment"))return false;
    if(shop) {
        const auto rows=open?std::vector<Bytes>{}:std::vector<Bytes>{private_shop_session::Listing(5492,60070,3,9)};
        if(!private_shop_session::Query(a,b)||!CheckStep(a.Read()==private_shop_session::Snapshot(b,0,rows),"KO clears only open shop cached stock")||
           !private_shop_session::Query(a,b,1)||!CheckStep(a.Read()==private_shop_session::Title(b.worldId,"Death stall"),"KO retains shop title without item mutation"))return false;
    }
    if(!CheckStep(shutdown(b.client.value,SD_SEND)==0&&ReadFrame(db)==Marker(b,65,600,0)&&
       (!penalty||ReadFrame(db)==Marker(b,67,600,0))&&ReadFrame(db)==player_combat_session::Save(b,0,0)&&
       (!penalty||ReadFrame(db)==Marker(b,67,600,2))&&ReadFrame(db)==Marker(b,65,600,2)&&
       a.Read()==Frame(55,Id(b.worldId)),"persist exact marker inserts, Killed0 fullsave and head-ordered updates")||!Finish(auth,b))return false;
    if(penalty) {
        MonsterViewer reload{"CombatFixtureB","combatacctb",8145,9064,false,2};reload.x=2080;reload.y=2048;reload.z=0;
        WorldFixtureLoad load=stock;load.stateMarkers={2,65};AppendNumber(load.stateMarkers,600);load.stateMarkers.push_back(67);AppendNumber(load.stateMarkers,600);
        if(!LoadScriptedWorldViewer(port,auth,db,reload,{0,157,60,5},load)||
           !player_combat_session::Enter(db,reload,{&a},false,256,0x2000,2)||!Offer(reload,db,149,157,false,600))return false;
        if(!CheckStep(reload.Send(18,{0,23,0,0,0}),"retain revival offer on zero ACK")||!player_combat_live::Fence(reload,1))return false;
        Bytes cleared=Id(reload.worldId);AppendNumber(cleared,0);
        if(!CheckStep(reload.Send(18,{1,23,0,0,0})&&a.Read()==Frame(55,Id(reload.worldId))&&reload.Read()==Frame(46,cleared)&&SocketsQuiet(db),"commit actual revival destination with unchanged identity and no immediate save")||
           !player_combat_session::Retire(auth,db,reload,149,0,{}))return false;
    }
    return player_combat_session::Retire(auth,db,a,149,3,{})&&CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"finish lethal combat without item or skill mutation");
}
bool LoadedPenalty(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener&,mainsvrt::CIOWaitLoop& loop,HANDLE wake) {
    MonsterViewer b{"CombatFixtureB","combatacctb",8145,9064,false,6};b.x=2080;b.y=2048;b.z=0;
    WorldFixtureLoad load;load.stateMarkers={2,65};AppendNumber(load.stateMarkers,61);load.stateMarkers.push_back(67);AppendNumber(load.stateMarkers,61);
    if(!LoadScriptedWorldViewer(port,auth,db,b,{0,10,1,1,0,19},load)||!player_combat_session::Enter(db,b,{},false,0,1,2)||
       !AdvanceFixtureTimers(loop,wake,1000,fixtureChatTick.load())||
       !CheckStep(ReadFrame(db)==Marker(b,67,60,2)&&ReadFrame(db)==Marker(b,65,60,2),"checkpoint both loaded markers in original head order before revival")||
       !Offer(b,db,219,189,true,60))return false;
    Bytes cleared=Id(b.worldId);AppendNumber(cleared,0);
    if(!CheckStep(b.Send(18,{1,23,0,0,0})&&b.Read()==Frame(46,cleared)&&shutdown(b.client.value,SD_SEND)==0,"accept loaded penalty revival then retire"))return false;
    auto expected=player_combat_session::Save(b,219,0);expected[7]=6;expected[11]=18;expected[20]=1;expected[24]=1;
    mainsvrt::protocol::WriteU16(expected.data()+27,189);
    return CheckStep(ReadFrame(db)==expected&&SocketsQuiet(db),"persist loaded penalty EXP18/Killed0, restored vitals and real destination")&&Finish(auth,b);
}
} // namespace player_lethal_session
