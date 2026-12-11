#pragma once

namespace archer_bow_session {
constexpr std::uint32_t uid=9110,pid=8191,iid=5700,x=34816,y=7168;
constexpr std::uint16_t index=60110;
constexpr WorldFixtureStats stats{149,157,60,5};
Bytes Id(std::uint32_t v){Bytes b;AppendNumber(b,v);return b;}
Bytes Property(unsigned code,std::initializer_list<int> values){Bytes b{static_cast<std::uint8_t>(code)};for(auto v:values)AppendNumber(b,static_cast<std::uint16_t>(v),2);return Frame(69,b);}
Bytes Item(bool database,bool worn=true){
    Bytes b;if(database){AppendNumber(b,index,2);AppendNumber(b,iid);}else{AppendNumber(b,iid);AppendNumber(b,index,2);}
    b.push_back(0);AppendNumber(b,worn?1:0);AppendNumber(b,1);b.insert(b.end(),{100,99,197,0,0,0,0,0,0,0,0});return b;
}
WorldFixtureLoad Load(bool worn=true){
    WorldFixtureLoad b;b.databaseRows={1};
    const auto db=Item(true,worn),client=Item(false,worn);b.databaseRows.insert(b.databaseRows.end(),db.begin(),db.end());
    b.clientRows={1};b.clientRows.insert(b.clientRows.end(),client.begin(),client.end());b.verifyEquipment=true;
    if(worn)b.activationNotices={Property(9,{1016}),Property(27,{20,20}),Property(17,{1000})};return b;
}
bool Quiet(MonsterViewer& owner,SOCKET db){return GroundViewerQuiet(owner)&&(db==INVALID_SOCKET||SocketsQuiet(db));}
bool Wear(MonsterViewer& owner,SOCKET db,bool worn){
    auto event=Id(owner.worldId);AppendNumber(event,iid);AppendNumber(event,index,2);
    return CheckStep(owner.Send(worn?65:66,Id(iid))&&owner.Read()==Property(9,{worn?1016:16})&&
        owner.Read()==Property(27,{worn?20:21,worn?20:33})&&owner.Read()==Property(17,{worn?1000:65535})&&
        owner.Read()==Frame(worn?5:6,event)&&(db==INVALID_SOCKET||ReadFrame(db)==Frame(worn?4:5,Id(iid))),
        "ordinary bow wear applies properties, publishes IID and persists only wear bit");
}
bool Attack(MonsterViewer& owner,mainsvrt::CClientListener& listener,std::uint32_t target,std::uint32_t tick,
            bool hit,unsigned rage,bool lethal=false){
    fixtureChatTick.store(tick);listener.SeedHandshake(hit?3:26);
    auto request=Bytes{1};AppendNumber(request,target);
    if(!owner.Send(15,request))return false;
    if(hit){
        if(!CheckStep(owner.Read()==Frame(69,[&]{Bytes b{35};AppendNumber(b,rage);return b;}()),"bow exact loss-derived private rage"))return false;
        if(lethal){auto dead=Id(target);dead.push_back(0);if(!CheckStep(owner.Read()==Frame(64,dead),"bow ordinary kill info"))return false;
            dead.back()=9;if(!CheckStep(owner.Read()==Frame(61,dead),"bow death before result"))return false;}
    }
    auto result=Id(owner.worldId);AppendNumber(result,target);AppendNumber(result,hit?20:0,2);AppendNumber(result,0,2);result.push_back(hit?1:0);
    return CheckStep(owner.Read()==Frame(62,result),"complete ordinary bow result preserves primary, secondary and flags");
}
}

bool DriveArcherBow(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener,
                    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,bool distant){
    using namespace archer_bow_session;
    fixtureWaitClock.Pause();
    MonsterViewer owner{"BowFixture","bowacct",pid,uid,true,2,index};owner.characterClass=2;owner.x=x;owner.y=y;owner.z=7;
    if(!LoadScriptedWorldViewer(port,auth,database,owner,stats,Load()))return false;
    ScriptedWorldScene scene;scene.includeServiceActors=false;
    if(!EnterScriptedWorldViewer(database,owner,scene)||!Quiet(owner,database)||
       !AdvanceFixtureTimers(waitLoop,wake,1000,monsterExperienceStartTick))return false;
    ArenaMonster monster{60111,x-32,y,40};
    if(!CheckStep(CheckArenaMonsterCreate(owner.Read(),monster),"bind generated ordinary bow target HP40 before attack"))return false;
    const auto start=monsterExperienceStartTick+2000;
    if(distant){
        if(!owner.Send(51,Id((15040u<<16)|1u)))return false;
        Bytes offer{0};AppendNumber(offer,36864);AppendNumber(offer,y);offer.insert(offer.end(),5,0);
        if(!CheckStep(owner.Read()==Frame(70,offer)&&owner.Read()==Frame(22,{0,0})&&owner.Read()==Frame(74,Id(75601))&&
            owner.Send(18,{1,0,0,0,0}),"commit normal far same-map quest offer and ACK"))return false;
        owner.x=36864;owner.z=0;
        if(!Quiet(owner,database)||!Attack(owner,listener,monster.id,start,true,2)||!Quiet(owner,database))return false;
        auto saved=stats;saved.rage=2;
        return LogoutScriptedWorldViewer(auth,database,owner,saved);
    }
    if(!Wear(owner,database,false)||!owner.Send(15,[&]{Bytes b{1};AppendNumber(b,monster.id);return b;}())||
       !Quiet(owner,database)||!Wear(owner,database,true))return false;
    // Exact95-percent cap miss precedes successful ordinary hits; no ammunition or durability write.
    fixtureChatTick.store(start);
    std::uint32_t missSeed=0;
    for(std::uint32_t seed=1;seed<10000;++seed){mainsvrt::CServerRandom random;random.Seed(seed);if(random.Next()%100+1>95){missSeed=seed;break;}}
    if(!CheckStep(missSeed!=0,"find deterministic native ordinary miss without changing product RNG"))return false;
    listener.SeedHandshake(missSeed);
    auto request=Bytes{1};AppendNumber(request,monster.id);
    auto miss=Id(owner.worldId);AppendNumber(miss,monster.id);miss.insert(miss.end(),5,0);
    if(!CheckStep(owner.Send(15,request)&&owner.Read()==Frame(62,miss),"native seeded bow miss has exact zero result")||!Quiet(owner,database)||
       !Attack(owner,listener,monster.id,start+1000,true,2)||!Quiet(owner,database)||
       !Attack(owner,listener,monster.id,start+2000,true,4,true)||!owner.Send(15,request)||!Quiet(owner,database))return false;
    auto saved=stats;saved.rage=4;
    if(!LogoutScriptedWorldViewer(auth,database,owner,saved))return false;
    MonsterViewer reloaded{"BowFixture","bowacct",pid,uid,true,2,index};reloaded.characterClass=2;reloaded.x=x;reloaded.y=y;reloaded.z=7;
    if(!LoadScriptedWorldViewer(port,auth,database,reloaded,saved,Load())||!EnterScriptedWorldViewer(database,reloaded,scene)||
       !Wear(reloaded,database,false)||!Quiet(reloaded,database))return false;
    return LogoutScriptedWorldViewer(auth,database,reloaded,saved)&&CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(database),"bow reload retains exact item without ammunition writes");
}
