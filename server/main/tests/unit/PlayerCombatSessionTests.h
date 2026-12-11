#pragma once

namespace player_combat_session {
Bytes Id(std::uint32_t id) { Bytes out; AppendNumber(out,id); return out; }
Bytes Save(const MonsterViewer& v,unsigned hp,unsigned role) {
    Bytes b=Id(v.pid);b.insert(b.end(),{2,0,0,0});b.insert(b.end(),8,0);
    b.insert(b.end(),{static_cast<std::uint8_t>(role),60,1,1,1,5});AppendNumber(b,hp,2);AppendNumber(b,157,2);
    b.insert(b.end(),6,0);AppendNumber(b,v.x);AppendNumber(b,v.y);AppendNumber(b,v.z);b.insert(b.end(),5,0);
    return Frame(2,b);
}
bool Retire(SOCKET auth,SOCKET db,MonsterViewer& v,unsigned hp,unsigned role,std::initializer_list<MonsterViewer*> peers) {
    if(!CheckStep(shutdown(v.client.value,SD_SEND)==0&&ReadFrame(db)==Save(v,hp,role),"persist exact nonlethal player HP and combat-role byte"))return false;
    for(auto peer:peers)if(!CheckStep(peer->Read()==Frame(55,Id(v.worldId)),"remove retired combat participant from exact peer scene"))return false;
    return CheckAuthLogout(auth,v.sessionId,"release scripted combat account",v.uid)&&CheckStep(SocketEnded(v.client.value),"finish scripted combat transport");
}
bool Enter(SOCKET db,MonsterViewer& v,std::initializer_list<MonsterViewer*> peers,bool shield=false,
           std::uint32_t peerState=0x2000,std::uint16_t peerDirection=1,std::uint32_t selfState=0) {
    std::array<std::uint16_t,7> armor{};if(shield)armor[1]=60035;
    if(!CheckStep(v.Send(11,{1,0,0,0,0}),"enter native player combat participant")||
       !CheckSelfScene(v.client.value,v.row,false,v.worldId,v.name,v.x,&liveAppearance,v.Weapon(),selfState,v.y,shield?&armor:nullptr))return false;
    for(auto peer:peers)if(!CheckStep(v.Read()==PlayerScene(peer->worldId,peer->name,liveAppearance,peer->x,0,peerState,false,peerDirection,peer->Weapon(),peer->y),"receive exact incumbent combat scene"))return false;
    if(!CheckStep(v.Read()==Frame(28,{0}),"finish native combat world entry"))return false;
    Bytes request=Id(v.worldId);AppendNumber(request,v.pid);
    if(!CheckStep(ReadFrame(db)==Frame(70,request),"request ordinary combat saved positions"))return false;
    for(auto peer:peers)if(!CheckStep(peer->Read()==PlayerScene(v.worldId,v.name,liveAppearance,v.x,0,selfState,false,1,v.Weapon(),v.y,shield?&armor:nullptr),"announce exact new combat participant"))return false;
    return true;
}
WorldFixtureLoad Sword(unsigned role) {
    WorldFixtureLoad load;load.combatRole=static_cast<std::uint8_t>(role);
    AppendWorldFixtureSword(load,5490,60065,FixtureWear::Equipped);
    load.verifyEquipment=true;
    load.activationNotices={RecoveryNotice(9,1016),Frame(69,Bytes{27,20,0,20,0}),RecoveryNotice(17,1000)};
    return load;
}
WorldFixtureLoad Shield() {
    WorldFixtureLoad load;load.skills={1,6,100};
    AppendPersistedItem(load.databaseRows,60035,5491,1,197);load.databaseRows.front()=1;
    auto* row=load.databaseRows.data()+1;mainsvrt::protocol::WriteU32(row+7,1);row[15]=4;row[16]=3;
    load.clientRows={1};AppendNumber(load.clientRows,5491);AppendNumber(load.clientRows,60035,2);
    load.clientRows.insert(load.clientRows.end(),row+6,row+24);load.clientRows.insert(load.clientRows.end(),2,0);
    load.verifyEquipment=true;load.activationNotices={RecoveryNotice(15,6)};load.defense=6;return load;
}
bool Result(MonsterViewer& a,MonsterViewer& b,unsigned hp,unsigned flags) {
    Bytes packet=Id(a.worldId);AppendNumber(packet,b.worldId);AppendNumber(packet,hp,2);AppendNumber(packet,0,2);packet.push_back(static_cast<std::uint8_t>(flags));
    return CheckStep(a.Read()==Frame(62,packet)&&b.Read()==Frame(62,packet),"deliver complete matching player attack result to both participants");
}
bool Run(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,unsigned initialRole,bool blocking) {
    MonsterViewer a{"CombatFixtureA","combataccta",8144,9063,true,2};a.weaponIndex=60065;a.x=2048;a.y=2048;a.z=0;
    MonsterViewer b{"CombatFixtureB","combatacctb",8145,9064,false,2};b.x=2080;b.y=2048;b.z=0;
    const auto shield=blocking?Shield():WorldFixtureLoad{};
    if(!LoadScriptedWorldViewer(port,auth,db,a,arenaArmedStats,Sword(initialRole))||!Enter(db,a,{})||
       !LoadScriptedWorldViewer(port,auth,db,b,arenaArmedStats,shield)||
       !b.Send(mainsvrt::protocol::client_to_main::announceActorAction,Bytes{193})||
       !b.Send(mainsvrt::protocol::client_to_main::relayClaimedAction,Bytes{0x78,0x56,0x34,0x12,193})||
       !Enter(db,b,{&a},blocking)||
       !CheckClientActionRelays(a,b,db)||
       !CheckClientResting(a,b,db)||
       !player_combat_live::Attack(a,b)||!player_combat_live::Attack(b,a)||
       !player_combat_live::Fence(a,1)||!player_combat_live::Fence(b,1)||!SocketsQuiet(db)||
       !player_combat_live::Pk(a,b,true))return false;
    fixtureChatTick.store(fixtureChatTick.load()+2000);listener.SeedHandshake(3);
    if(!player_combat_live::Attack(a,b)||!Result(a,b,blocking?0:22,blocking?4:1))return false;
    if(!blocking) {
        listener.SeedHandshake(3);
        if(!player_combat_live::Attack(a,b)||!Result(a,b,0,0))return false;
        fixtureChatTick.store(fixtureChatTick.load()+1000);listener.SeedHandshake(9);
        if(!player_combat_live::Attack(a,b)||!Result(a,b,0,0))return false;
    }
    if(!player_combat_live::Pk(a,b,false)||!player_combat_live::Attack(a,b)||
       !player_combat_live::Attack(a,a)||!player_combat_live::Fence(a,1)||
       !player_combat_live::Fence(b,blocking?1:0)||!SocketsQuiet(db))return false;
    const unsigned finalRole=blocking?initialRole:initialRole<3?3:initialRole;
    return Retire(auth,db,a,149,finalRole,{&b})&&Retire(auth,db,b,blocking?149:127,0,{})&&
        CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"finish nonlethal combat without item,skill or quest writes");
}

bool State(MonsterViewer& source,unsigned choice,std::uint32_t state,std::initializer_list<MonsterViewer*> viewers) {
    Bytes b=Id(source.worldId);AppendNumber(b,state);
    if(!CheckStep(source.Send(51,Id((15032u<<16)|choice)),"set ordinary quest state for minute combat role"))return false;
    for(auto viewer:viewers)if(!CheckStep(viewer->Read()==Frame(46,b),"publish exact minute-fixture state to current scene"))return false;
    return QuestPage(source,75100+choice);
}
bool LoadedTarget(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener) {
    MonsterViewer a{"CombatFixtureA","combataccta",8144,9063,true,2};a.weaponIndex=60065;a.x=2048;a.y=2048;a.z=0;
    MonsterViewer b{"CombatFixtureB","combatacctb",8145,9064,false,2};b.x=2080;b.y=2048;b.z=0;
    if(!LoadScriptedWorldViewer(port,auth,db,a,arenaArmedStats,Sword(0))||!Enter(db,a,{})||
       !LoadScriptedWorldViewer(port,auth,db,b,arenaArmedStats))return false;
    // This authored fixture has no intervening registered actor. Bind the
    // candidate to the later real self-scene ID before accepting the result.
    const auto candidate=a.worldId+1;b.worldId=candidate;
    if(!player_combat_live::Attack(a,b)||!player_combat_live::Fence(a,1)||
       !CheckStep(SocketsQuiet(b.client.value,db),"loaded-only neutral target receives no spatial announcement")||
       !State(a,1,256,{&a}))return false;
    fixtureChatTick.store(fixtureChatTick.load()+2000);listener.SeedHandshake(3);
    Bytes packet=Id(a.worldId);AppendNumber(packet,candidate);AppendNumber(packet,22,2);AppendNumber(packet,0,2);packet.push_back(1);
    if(!CheckStep(player_combat_live::Attack(a,b)&&a.Read()==Frame(62,packet)&&SocketsQuiet(b.client.value,db),
          "registered loaded target takes exact22 without becoming a spatial recipient")||!State(a,2,0,{&a}))return false;
    b.worldId=0;
    if(!Enter(db,b,{&a},false,0,0x2000)||!CheckStep(b.worldId==candidate,"bind attacked loaded identifier to eventual self scene")||
       !player_combat_live::Fence(b,0))return false;
    return Retire(auth,db,a,149,3,{&b})&&Retire(auth,db,b,127,0,{})&&SocketsQuiet(db);
}
bool Minute(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& loop,HANDLE wake,bool enabled) {
    struct ResetBias{~ResetBias(){fixtureCensusClockBias.store(0);}}reset;
    fixtureCensusClockBias.store(500);
    MonsterViewer a{"MinuteRoleA","minutea",8200,9200,false,2};a.x=a.y=2048;a.z=0;
    MonsterViewer b{"MinuteRoleB","minuteb",8201,9201,false,2};b.x=2080;b.y=2048;b.z=0;
    MonsterViewer c{"MinuteRoleC","minutec",8202,9202,false,2};c.x=c.y=2368;c.z=0;
    MonsterViewer d{"MinuteRoleD","minuted",8203,9203,false,2};d.x=d.y=2400;d.z=0;
    WorldFixtureLoad first;first.combatRole=255;WorldFixtureLoad second;second.combatRole=3;
    if(!LoadScriptedWorldViewer(port,auth,db,a,arenaArmedStats,first)||!Enter(db,a,{})||
       !LoadScriptedWorldViewer(port,auth,db,b,arenaArmedStats,second)||!Enter(db,b,{&a})||
       !LoadScriptedWorldViewer(port,auth,db,c,arenaArmedStats)||!Enter(db,c,{&a,&b})||
       !LoadScriptedWorldViewer(port,auth,db,d,arenaArmedStats)||!Enter(db,d,{&a,&b,&c}))return false;
    for(auto viewer:{&a,&b,&c,&d})if(!player_combat_live::Attack(*viewer,*viewer)||!player_combat_live::Fence(*viewer,1))return false;
    if(!State(a,1,256,{&a,&b,&c,&d})||!State(b,1,256,{&a,&b,&c,&d})||
       !AdvanceFixtureTimers(loop,wake,1000,fixtureChatTick.load()))return false;
    if(!enabled) {
        return CheckStep(SocketsQuiet(a.client.value,b.client.value)&&SocketsQuiet(c.client.value,d.client.value)&&SocketsQuiet(db),"System2 suppresses the role consumer without changing PK flags")&&
            Retire(auth,db,d,149,0,{&a,&b,&c})&&Retire(auth,db,c,149,0,{&a,&b})&&
            Retire(auth,db,b,149,3,{&a})&&Retire(auth,db,a,149,255,{});
    }
    const bool roles=a.Read()==Frame(95,{14})&&b.Read()==Frame(95,{14})&&c.Read()==Frame(95,{14})&&c.Read()==Frame(95,{14});
    const bool farQuiet=SocketsQuiet(d.client.value,db);
    if(!farQuiet&&!SocketsQuiet(d.client.value)) {
        const auto frame=TransformClientFrame(ReadFrame(d.client.value),d.row,false);
        std::fprintf(stderr,"Minute distant viewer actual:");for(auto x:frame)std::fprintf(stderr,"%02X",static_cast<unsigned>(x));std::fputc('\n',stderr);
    }
    if(!CheckStep(roles&&farQuiet,"minute visits both PK owners and includes diagonal10 tiles but excludes11"))return false;
    if(!State(c,3,16,{&a,&b,&c,&d})||!Retire(auth,db,a,149,254,{&b,&c,&d}))return false;
    fixtureCensusClockBias.store(60500);
    if(!AdvanceFixtureTimers(loop,wake,1500,fixtureChatTick.load())||
       !CheckStep(b.Read()==Frame(95,{14})&&SocketsQuiet(c.client.value,d.client.value)&&SocketsQuiet(db),
           "retained deleted PK owner still notifies before sweep; shop recipient and far tile stay excluded"))return false;
    if(!AdvanceFixtureTimers(loop,wake,2000,fixtureChatTick.load()))return false;
    fixtureCensusClockBias.store(120500);
    if(!AdvanceFixtureTimers(loop,wake,2500,fixtureChatTick.load())||
       !CheckStep(SocketsQuiet(b.client.value,c.client.value)&&SocketsQuiet(d.client.value,db),"sweep removes deleted minute producer; role0 PK owner remains harmless without recipients"))return false;
    return Retire(auth,db,d,149,0,{&b,&c})&&Retire(auth,db,c,149,0,{&b})&&Retire(auth,db,b,149,0,{})&&
        CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"finish exact minute-role saves without immediate Data updates");
}
} // namespace player_combat_session

bool DrivePlayerCombat(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener) {
    return player_combat_session::Run(port,auth,db,listener,0,false)&&
        player_combat_session::Run(port,auth,db,listener,255,false)&&player_combat_session::Run(port,auth,db,listener,0,true)&&
        player_combat_session::LoadedTarget(port,auth,db,listener);
}
