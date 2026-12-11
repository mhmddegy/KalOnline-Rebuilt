#pragma once

namespace item_destruction_session {
constexpr WorldFixtureStats stats{149,157,60,5};
Bytes Id(std::uint32_t value){Bytes b;AppendNumber(b,value);return b;}
Bytes Gear(unsigned slot,bool database=false) {
    Bytes row;
    if(database){AppendNumber(row,60120+slot,2);AppendNumber(row,5800+slot);}
    else{AppendNumber(row,5800+slot);AppendNumber(row,60120+slot,2);}
    row.push_back(0);AppendNumber(row,slot==3?0:136);AppendNumber(row,1);
    row.insert(row.end(),{static_cast<std::uint8_t>(slot<3?100:4),static_cast<std::uint8_t>(slot<3?99:3),
        static_cast<std::uint8_t>(197+slot),1,2,3,4,1,6,static_cast<std::uint8_t>(slot<3||database?7:0),
        static_cast<std::uint8_t>(slot<3||database?8:0)});
    return row;
}
Bytes Simple(std::uint32_t iid,std::uint16_t index,std::uint32_t quantity,std::uint8_t version,
             std::uint32_t info=136,bool database=false) {
    Bytes row;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(7);AppendNumber(row,info);AppendNumber(row,quantity);
    if(database)row.insert(row.end(),{13,12,version,1,2,3,4,1,6,7,8});
    return row;
}
WorldFixtureLoad Load(bool peer=false,bool reload=false) {
    WorldFixtureLoad load;
    const auto add=[&](const Bytes& database,const Bytes& client){
        load.databaseRows.insert(load.databaseRows.end(),database.begin(),database.end());++load.databaseRows.front();
        load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());++load.clientRows.front();
    };
    if(peer) {
        add(Simple(5813,60129,2,145,136,true),Simple(5813,60129,2,145));
        add(Simple(5814,60129,1,145,0,true),Simple(5814,60129,1,145,0));
        add(Simple(5815,60130,100,146,136,true),Simple(5815,60130,100,146));
    }else{
        if(!reload){
            for(unsigned i=0;i<9;++i)add(Gear(i,true),Gear(i));
            add(Simple(5809,60129,3,206,0,true),Simple(5809,60129,3,206,0));
            add(Simple(5810,60130,1000,207,136,true),Simple(5810,60130,1000,207));
        }
        add(Simple(5811,60130,200,222,136,true),Simple(5811,60130,200,222));
    }
    return load;
}
Bytes Deletion(std::uint32_t iid,std::uint32_t owner) {
    // Literal class audit words from the matching Original traces, independent of the production codec.
    constexpr std::uint32_t gearWords[9][3]={
        {0x0064c501,0x02000400,0x06070800},{0x0064c601,0x02000400,0x06070800},{0x0064c701,0x02000400,0x06070800},
        {0x0004c800,0x00030001,0x06000000},{0x0004c900,0x00030001,0x06000000},{0x0004ca00,0x00030001,0x06000000},
        {0x0004cb00,0x00030001,0x06000000},{0x0004cc00,0x00030001,0x06000000},{0x0004cd00,0x00030001,0x06000000}};
    const bool gear=iid>=5800&&iid<=5808;
    const auto index=gear?60120+iid-5800:iid==5810?60130:60129;
    const auto count=iid==5809?3u:iid==5813?2u:iid==5810?1000u:1u;
    auto b=Id(iid);AppendNumber(b,owner);AppendNumber(b,index,2);AppendNumber(b,count);b.push_back(4);
    if(gear)for(const auto word:gearWords[iid-5800])AppendNumber(b,word);
    else{AppendNumber(b,iid==5810?0u:iid==5809?0xce00u:0x9100u);b.insert(b.end(),8,0);}
    return Frame(3,b);
}
bool Destroy(MonsterViewer& owner,SOCKET database,std::uint32_t iid) {
    auto removed=Id(iid);removed.push_back(4);
    return CheckStep(owner.Send(63,Id(iid))&&owner.Read()==Frame(8,removed)&&
        (database==INVALID_SOCKET||ReadFrame(database)==Deletion(iid,owner.pid)),"destroy whole owned item with exact class audit words");
}
bool Quiet(MonsterViewer& a,MonsterViewer& b,SOCKET database) {
    return GroundViewerQuiet(a)&&GroundViewerQuiet(b)&&(database==INVALID_SOCKET||SocketsQuiet(database));
}
bool Wear(MonsterViewer& owner,MonsterViewer& observer,SOCKET database,unsigned slot,bool wear) {
    if(!owner.Send(wear?65:66,Id(5800+slot)))return false;
    const auto property=[](unsigned code,std::initializer_list<int> values){return equipment_transfer_session::Property(code,values);};
    if(slot==3) {
        const std::vector<Bytes> notices=wear?std::vector<Bytes>{property(15,{6}),property(15,{9}),property(10,{2})}:
            std::vector<Bytes>{property(15,{3}),property(15,{0}),property(10,{1})};
        for(const auto& n:notices)if(!CheckStep(owner.Read()==n,"apply carried shield effects before its destruction guard"))return false;
    }else{
        const std::vector<Bytes> notices=wear?
            std::vector<Bytes>{property(9,{1016}),property(27,{20,20}),property(28,{2,6}),property(17,{1000}),property(27,{21,21}),property(28,{4,8}),property(9,{1020})}:
            std::vector<Bytes>{property(9,{20}),property(27,{22,34}),property(28,{-2,-1}),property(17,{65535}),property(27,{21,33}),property(28,{-4,-3}),property(9,{16})};
        for(const auto& n:notices)if(!CheckStep(owner.Read()==n,"apply protected sword effects before its destruction guard"))return false;
    }
    auto event=Id(owner.worldId);AppendNumber(event,5800+slot);AppendNumber(event,60120+slot,2);
    return CheckStep(owner.Read()==Frame(wear?5:6,event)&&observer.Read()==Frame(wear?5:6,event)&&
        (database==INVALID_SOCKET||ReadFrame(database)==Frame(wear?4:5,Id(5800+slot))),"retain worn item and persist only normal wear changes");
}
Bytes Listing(bool armor) {
    auto row=armor?Gear(3):Simple(5809,60129,3,206,0);
    if(!armor)row.insert(row.end(),11,0);
    AppendNumber(row,10);return row;
}
Bytes Stock() {auto row=Simple(5814,60129,1,145,0);row.insert(row.end(),11,0);AppendNumber(row,10);return row;}
bool Query(MonsterViewer& viewer,MonsterViewer& seller,const std::vector<Bytes>& rows) {
    return private_shop_session::Query(viewer,seller)&&CheckStep(viewer.Read()==private_shop_session::Snapshot(seller,0,rows),
        "retain or remove only the exact owned/cached listing rows");
}
bool Stale(MonsterViewer& buyer,MonsterViewer& seller,SOCKET database,std::uint32_t iid,const std::vector<Bytes>& rows) {
    const auto snapshot=private_shop_session::Snapshot(seller,0,rows);
    return CheckStep(private_shop_session::Buy(buyer,seller,0,{{iid,1}})&&buyer.Read()==Frame(67,Bytes{47})&&
        buyer.Read()==snapshot&&seller.Read()==snapshot,"buyer stale-owned-item47 removes cached row without charging")&&Quiet(buyer,seller,database);
}
bool Begin(MonsterViewer& a,MonsterViewer& b,SOCKET database) {
    for(const auto iid:{0u,5829u,0x7fffffffu})if(!a.Send(63,Id(iid)))return false;
    if(!Quiet(a,b,database)||!Wear(a,b,database,0,true)||
       !CheckStep(a.Send(34,Id(b.worldId))&&b.Read()==Frame(75,Id(a.worldId)),"create pending trade before destruction")||
       !Destroy(b,database,5813)||!CheckStep(a.Send(34,Id(b.worldId))&&a.Read()==Frame(67,Bytes{19}),"pending destruction preserves busy flag")||
       !player_trade_session::Started(a,b,false))return false;
    for(const auto iid:{5800u,5809u,5810u})if(!a.Send(63,Id(iid)))return false;
    if(!Quiet(a,b,database)||!a.Send(36,{})||!player_trade_session::Ended(a,b,3)||
       !CheckStep(a.Send(63,Id(5800))&&a.Read()==Frame(67,Bytes{11}),"active trade veto precedes worn denial; canceled trade restores11")||
       !Wear(a,b,database,0,false)||!Wear(a,b,database,3,true)||
       !CheckStep(a.Send(63,Id(5803))&&a.Read()==Frame(67,Bytes{11}),"worn shield is retained with private11")||!Wear(a,b,database,3,false))return false;
    if(!private_shop_session::Add(a,5809,3,10)||!private_shop_session::Add(a,5803,1,10)||!Destroy(a,database,5809)||
       !Query(b,a,{Listing(true),Listing(false)})||
       !CheckStep(a.Send(65,Id(5809))&&a.Read()==Frame(67,Bytes{52}),"stale listed IID is still found before owned wear lookup")||
       !private_shop_session::Open(a,b,1)||!Destroy(a,database,5803)||!Query(b,a,{Listing(true),Listing(false)})||
       !Stale(b,a,database,5809,{Listing(true)})||!Stale(b,a,database,5803,{})||!private_shop_session::Open(a,b,0))return false;
    for(unsigned i=0;i<9;++i)if(i!=3&&!Destroy(a,database,5800+i))return false;
    if(!Destroy(a,database,5810)||!private_shop_session::Add(b,5814,1,10)||!private_shop_session::Open(b,a,1))return false;
    const auto snapshot=private_shop_session::Snapshot(b,0,{Stock()});
    return CheckStep(private_shop_session::Buy(a,b,0,{{5814,1}})&&a.Read()==snapshot&&b.Read()==snapshot,
        "destroying noncached wallet clears cache despite funded second wallet")&&Quiet(a,b,database)&&private_shop_session::Open(b,a,0);
}
bool Money(MonsterViewer& viewer,SOCKET database,std::uint32_t iid,std::uint32_t count,std::int32_t change) {
    auto notice=Id(iid);AppendNumber(notice,count);notice.push_back(26);
    auto write=Id(iid);AppendNumber(write,viewer.pid);AppendNumber(write,60130,2);AppendNumber(write,static_cast<std::uint32_t>(change));write.push_back(26);
    return CheckStep(viewer.Read()==Frame(9,notice)&&(database==INVALID_SOCKET||ReadFrame(database)==Frame(8,write)),"restored existing wallet settles exact reason26 change");
}
bool Finish(MonsterViewer& a,MonsterViewer& b,SOCKET database) {
    if(!private_shop_session::Add(b,5814,1,10)||!private_shop_session::Open(b,a,1)||!private_shop_session::Buy(a,b,0,{{5814,1}}))return false;
    auto removed=Id(5814);removed.push_back(26);
    auto ownerWrite=[&](std::uint32_t from,std::uint32_t to){auto w=Id(5814);AppendNumber(w,from);AppendNumber(w,to);AppendNumber(w,60129,2);w.push_back(26);AppendNumber(w,1);return Frame(7,w);};
    if(!CheckStep(b.Read()==Frame(8,removed)&&(database==INVALID_SOCKET||ReadFrame(database)==ownerWrite(b.pid,0))&&
       a.Read()==Frame(7,Simple(5814,60129,1,145,4))&&(database==INVALID_SOCKET||ReadFrame(database)==ownerWrite(0,a.pid)),
       "normal selection reload restores wallet cache and permits whole retained-IID purchase")||
       !Money(a,database,5811,190,-10)||!Money(b,database,5815,110,10)||
       !CheckStep(a.Read()==private_shop_session::Snapshot(b,0,{})&&b.Read()==private_shop_session::Snapshot(b,0,{}),"successful purchase refreshes both exact empty listings")||
       !Destroy(a,database,5814)||!private_shop_session::Open(b,a,0))return false;
    return Quiet(a,b,database);
}
} // namespace item_destruction_session

bool DriveItemDestruction(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener) {
    namespace trash=item_destruction_session;
    fixtureWaitClock.Pause();const auto before=listener.CurrencyChange();
    MonsterViewer a{"TrashOwner","trashown",8201,9120,false,2},b{"TrashPeer","trashpeer",8202,9121,false,2};
    a.x=40960;b.x=40992;a.y=b.y=7168;
    ScriptedWorldScene empty;empty.includeServiceActors=false;auto beside=empty;beside.incumbent=&a;
    if(FixtureOptionEnabled("MAINSVRT_TEST_SESSION_TRACE"))std::fputs("TEST destruction initial pair entry\n",stderr);
    if(!LoadScriptedWorldViewer(port,auth,database,a,trash::stats,trash::Load())||!a.Send(63,trash::Id(5800))||
       !EnterScriptedWorldViewer(database,a,empty)||!LoadScriptedWorldViewer(port,auth,database,b,trash::stats,trash::Load(true))||
       !EnterScriptedWorldViewer(database,b,beside)||!trash::Begin(a,b,database)||!LogoutScriptedWorldViewer(auth,database,a,trash::stats,&b))return false;
    if(FixtureOptionEnabled("MAINSVRT_TEST_SESSION_TRACE"))std::fputs("TEST destruction carried wallet reload after full first phase\n",stderr);
    MonsterViewer returned{"TrashOwner","trashown",8201,9120,false,2};returned.x=a.x;returned.y=a.y;beside.incumbent=&b;
    return LoadScriptedWorldViewer(port,auth,database,returned,trash::stats,trash::Load(false,true))&&EnterScriptedWorldViewer(database,returned,beside)&&
        CheckStep(returned.worldId!=a.worldId,"reload actual surviving wallet with a new registered owner")&&trash::Finish(returned,b,database)&&
        CheckStep(listener.CurrencyChange()==static_cast<std::int32_t>(static_cast<std::uint32_t>(before)-1000u),"Money destruction subtracts whole loaded balance; reason26 changes remain excluded")&&
        LogoutScriptedWorldViewer(auth,database,returned,trash::stats,&b)&&LogoutScriptedWorldViewer(auth,database,b,trash::stats)&&
        CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(database),"finish destruction without extra mutation or retained residents");
}
