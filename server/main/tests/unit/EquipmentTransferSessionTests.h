#pragma once

namespace equipment_transfer_session {
constexpr unsigned itemCount=9;
constexpr std::uint32_t firstItem=5600;
constexpr std::uint16_t firstIndex=60090;
constexpr WorldFixtureStats stats{149,157,60,5};

Bytes Row(unsigned slot,std::uint32_t info=0,bool database=false) {
    Bytes row;
    if(database){AppendNumber(row,firstIndex+slot,2);AppendNumber(row,firstItem+slot);}
    else{AppendNumber(row,firstItem+slot);AppendNumber(row,firstIndex+slot,2);}
    row.push_back(0);AppendNumber(row,info);AppendNumber(row,1);
    row.insert(row.end(),{static_cast<std::uint8_t>(slot<3?100:4),static_cast<std::uint8_t>(slot<3?99:3),
        static_cast<std::uint8_t>(197+slot),1,2,3,4,1,6,static_cast<std::uint8_t>(slot<3||database?7:0),
        static_cast<std::uint8_t>(slot<3||database?8:0)});
    return row;
}

WorldFixtureLoad Load(bool recipient=false,bool capacity=false,bool protectedHelmet=false) {
    WorldFixtureLoad load;
    if(!recipient)for(unsigned i=0;i<itemCount;++i){
        const auto info=protectedHelmet&&i==4?136u:0u;
        const auto db=Row(i,info,true),client=Row(i,info);
        load.databaseRows.insert(load.databaseRows.end(),db.begin(),db.end());++load.databaseRows.front();
        load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());++load.clientRows.front();
    }
    AppendWorldFixtureGeneral(load,recipient?5610:5609,60099,recipient?100:1000);
    if(capacity)for(unsigned i=0;i<59;++i)AppendWorldFixtureGeneral(load,5620+i,60100,1);
    return load;
}

Bytes Id(std::uint32_t id){Bytes b;AppendNumber(b,id);return b;}
Bytes Property(unsigned code,std::initializer_list<int> words) {
    Bytes b{static_cast<std::uint8_t>(code)};for(auto word:words)AppendNumber(b,static_cast<std::uint16_t>(word),2);return Frame(69,b);
}
Bytes OwnerWrite(unsigned slot,unsigned from,unsigned to,unsigned reason) {
    auto b=Id(firstItem+slot);AppendNumber(b,from);AppendNumber(b,to);AppendNumber(b,firstIndex+slot,2);
    b.push_back(static_cast<std::uint8_t>(reason));AppendNumber(b,1);return Frame(7,b);
}
Bytes Snapshot(const MonsterViewer& seller,bool empty=false,std::uint32_t info=0) {
    Bytes b{0};AppendNumber(b,seller.worldId);AppendNumber(b,0);b.push_back(empty?0:itemCount);
    if(!empty)for(unsigned i=0;i<itemCount;++i){auto row=Row(i,info);AppendNumber(row,10);b.insert(b.end(),row.begin(),row.end());}
    return Frame(13,b);
}
bool Quiet(MonsterViewer& a,MonsterViewer& b,SOCKET database) {
    return GroundViewerQuiet(a)&&GroundViewerQuiet(b)&&(database==INVALID_SOCKET||SocketsQuiet(database));
}
bool Wear(MonsterViewer& owner,MonsterViewer& observer,SOCKET database,unsigned slot,bool wear,int& defense,int& dodge) {
    const auto iid=firstItem+slot;
    if(!owner.Send(wear?65:66,Id(iid)))return false;
    if(slot>=3){
        const auto sign=wear?1:-1;defense+=6*sign;
        if(!CheckStep(owner.Read()==Property(15,{defense}),"apply armor definition before persisted defense"))return false;
        defense+=3*sign;dodge+=sign;
        if(!CheckStep(owner.Read()==Property(15,{defense})&&owner.Read()==Property(10,{dodge}),
            "apply flat XDefense and XDodge on the transferred armor"))return false;
    }else{
        const std::vector<Bytes> expected=wear?
            std::vector<Bytes>{Property(9,{1016}),Property(27,{20,20}),Property(28,{2,6}),Property(17,{1000}),
                              Property(27,{21,21}),Property(28,{4,8}),Property(9,{1020})}:
            std::vector<Bytes>{Property(9,{20}),Property(27,{22,34}),Property(28,{-2,-1}),Property(17,{65535}),
                              Property(27,{21,33}),Property(28,{-4,-3}),Property(9,{16})};
        for(const auto& frame:expected)if(!CheckStep(owner.Read()==frame,"apply transferred weapon effects in original order"))return false;
    }
    auto event=Id(owner.worldId);AppendNumber(event,iid);AppendNumber(event,firstIndex+slot,2);
    const auto packet=Frame(wear?5:6,event);
    return CheckStep(owner.Read()==packet&&observer.Read()==packet&&(database==INVALID_SOCKET||ReadFrame(database)==Frame(wear?4:5,Id(iid))),
        "broadcast and persist the exact transferred IID wear state");
}
bool Transfer(MonsterViewer& source,MonsterViewer& recipient,SOCKET database,unsigned slot,unsigned reason) {
    auto removed=Id(firstItem+slot);removed.push_back(static_cast<std::uint8_t>(reason));
    return CheckStep(source.Read()==Frame(8,removed)&&(database==INVALID_SOCKET||ReadFrame(database)==OwnerWrite(slot,source.pid,0,reason))&&
        recipient.Read()==Frame(7,Row(slot,reason==26?4:0))&&(database==INVALID_SOCKET||ReadFrame(database)==OwnerWrite(slot,0,recipient.pid,reason)),
        "move complete equipment rows with retained IID/metadata and ordered detach/adoption");
}
bool Money(MonsterViewer& a,MonsterViewer& b,SOCKET database,unsigned remaining,unsigned total) {
    auto quantity=[&](unsigned iid,unsigned value){auto p=Id(iid);AppendNumber(p,value);p.push_back(26);return Frame(9,p);};
    auto write=[&](unsigned iid,unsigned pid,int delta){auto p=Id(iid);AppendNumber(p,pid);AppendNumber(p,60099,2);AppendNumber(p,static_cast<std::uint32_t>(delta));p.push_back(26);return Frame(8,p);};
    return CheckStep(a.Read()==quantity(5609,remaining)&&(database==INVALID_SOCKET||ReadFrame(database)==write(5609,a.pid,-10))&&
        b.Read()==quantity(5610,total)&&(database==INVALID_SOCKET||ReadFrame(database)==write(5610,b.pid,10)),
        "charge buyer money after equipment and credit the existing seller wallet");
}
bool Enter(std::uint16_t port,SOCKET auth,SOCKET database,MonsterViewer& a,MonsterViewer& b,
           bool capacity=false,bool protectedHelmet=false) {
    a.x=31744;a.y=7168;b.x=31776;b.y=7168;
    ScriptedWorldScene empty;empty.includeServiceActors=false;auto beside=empty;beside.incumbent=&a;
    return LoadScriptedWorldViewer(port,auth,database,a,stats,Load(false,false,protectedHelmet))&&EnterScriptedWorldViewer(database,a,empty)&&
        LoadScriptedWorldViewer(port,auth,database,b,stats,Load(true,capacity))&&EnterScriptedWorldViewer(database,b,beside);
}
bool Exchange(MonsterViewer& a,MonsterViewer& b,SOCKET database) {
    Bytes offers{itemCount},rows{itemCount};
    for(unsigned i=0;i<itemCount;++i){AppendNumber(offers,firstItem+i);AppendNumber(offers,1);auto row=Row(i);rows.insert(rows.end(),row.begin(),row.end());}
    if(!a.Send(28,offers)||!CheckStep(b.Read()==Frame(79,rows),"stage all nine full equipment-class rows")||
        !player_trade_session::Confirm(a,b))return false;
    for(unsigned i=0;i<itemCount;++i)if(!Transfer(a,b,database,i,10))return false;
    if(!player_trade_session::Ended(a,b,1)||!Quiet(a,b,database))return false;
    for(unsigned i=0;i<itemCount;++i)if(!private_shop_session::Add(b,firstItem+i,1,10))return false;
    if(!private_shop_session::Query(a,b)||!CheckStep(a.Read()==Snapshot(b),"cache full equipment extensions before the price DWORD")||
       !b.Send(65,Id(5602))||b.Read()!=Frame(67,Bytes{52})||!private_shop_session::Query(a,b)||a.Read()!=Snapshot(b)||
       !private_shop_session::Open(b,a,1))return false;
    auto buy=Id(b.worldId);AppendNumber(buy,0);buy.push_back(itemCount);
    for(unsigned i=0;i<itemCount;++i){AppendNumber(buy,firstItem+i);AppendNumber(buy,1);}
    if(!a.Send(71,buy))return false;
    for(unsigned i=0;i<itemCount;++i)if(!Transfer(b,a,database,i,26)||!Money(a,b,database,990-10*i,110+10*i))return false;
    if(!CheckStep(a.Read()==Snapshot(b,true)&&b.Read()==Snapshot(b,true),"finish buyer then seller complete stock inquiries")||
       !private_shop_session::Open(b,a,0)||!Quiet(a,b,database))return false;
    return true;
}

bool Use(MonsterViewer& owner,MonsterViewer& b,SOCKET database) {
    int defense=0,dodge=1;
    for(unsigned i=0;i<3;++i)if(!Wear(owner,b,database,i,true,defense,dodge)||!Wear(owner,b,database,i,false,defense,dodge))return false;
    for(unsigned i=3;i<9;++i)if(!Wear(owner,b,database,i,true,defense,dodge))return false;
    if(!Wear(owner,b,database,0,true,defense,dodge)||!owner.Send(65,Id(5601))||owner.Read()!=Frame(67,Bytes{10})||
        !Wear(owner,b,database,0,false,defense,dodge)||!owner.Send(65,Id(5601))||!Quiet(owner,b,database)||
        !Wear(owner,b,database,3,false,defense,dodge)||!Wear(owner,b,database,1,true,defense,dodge)||
        !owner.Send(65,Id(5603))||!Quiet(owner,b,database)||!Wear(owner,b,database,1,false,defense,dodge)||
        !Wear(owner,b,database,3,true,defense,dodge)||!Wear(owner,b,database,0,true,defense,dodge)||
        !Wear(owner,b,database,0,false,defense,dodge))return false;
    for(unsigned i=3;i<9;++i)if(!Wear(owner,b,database,i,false,defense,dodge))return false;
    return CheckStep(defense==0&&dodge==1,"balance all nine transferred class effects")&&Quiet(owner,b,database);
}

}

bool DriveEquipmentTransfers(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener,
                             FixtureWorld world) {
    using namespace equipment_transfer_session;
    (void)listener;
    fixtureWaitClock.Pause();
    const bool guards=world==FixtureWorld::EquipmentTransferGuards||world==FixtureWorld::EquipmentTransferSystem;
    const bool system=world==FixtureWorld::EquipmentTransferSystem,capacity=world==FixtureWorld::EquipmentTransferCapacity;
    MonsterViewer a{"EquipOwner","equipown",8171,9090,false,2},b{"EquipBuyer","equipbuy",8172,9091,false,2};
    if(!Enter(port,auth,database,a,b,capacity,guards)||!Quiet(a,b,database))return false;
    if(guards){
        int defense=0,dodge=1;
        if(!Wear(a,b,database,0,true,defense,dodge)||!Wear(a,b,database,3,true,defense,dodge)||
            !player_trade_session::Started(a,b)||!a.Send(66,Id(5600))||!a.Send(66,Id(5603))||!Quiet(a,b,database))return false;
        for(auto iid:{5600u,5603u})if(!a.Send(28,player_trade_session::Offers({{iid,1}}))||
            !CheckStep(a.Read()==Frame(67,Bytes{21}),"reject worn equipment before System2 bypass"))return false;
        if(!a.Send(28,player_trade_session::Offers({{5604,1}})))return false;
        if(system){if(!CheckStep(b.Read()==Frame(79,Bytes([&]{Bytes rows{1};auto row=Row(4,136);rows.insert(rows.end(),row.begin(),row.end());return rows;}())),
            "System2 permits protected carried equipment only"))return false;}
        else if(!CheckStep(a.Read()==Frame(67,Bytes{21}),"Info88 rejects carried equipment without System2"))return false;
        if(!a.Send(36,{})||!player_trade_session::Ended(a,b,3))return false;
        for(auto iid:{5600u,5603u}){
            Bytes add{0};AppendNumber(add,iid);AppendNumber(add,1);AppendNumber(add,10);
            if(!a.Send(58,add)||!CheckStep(a.Read()==Snapshot(a,true),"worn listing rejection returns exact complete inquiry"))return false;
        }
        if(!Wear(a,b,database,0,false,defense,dodge)||!Wear(a,b,database,3,false,defense,dodge)||
            !private_shop_session::Add(a,5600,1,10)||!a.Send(65,Id(5600))||a.Read()!=Frame(67,Bytes{52})||!Quiet(a,b,database))return false;
        return LogoutScriptedWorldViewer(auth,database,a,stats,&b)&&LogoutScriptedWorldViewer(auth,database,b,stats);
    }
    if(!player_trade_session::Started(a,b))return false;
    if(capacity){
        if(!a.Send(28,player_trade_session::Offers({{5600,1}}))||a.Read()!=Frame(67,Bytes{20})||
           !a.Send(36,{})||!player_trade_session::Ended(a,b,3)||!private_shop_session::Add(a,5600,1,10)||
           !private_shop_session::Open(a,b,1)||!private_shop_session::Buy(b,a,0,{{5600,1}})||b.Read()!=Frame(67,Bytes{40})||
           !private_shop_session::Open(a,b,0)||!Quiet(a,b,database))return false;
        return LogoutScriptedWorldViewer(auth,database,a,stats,&b)&&LogoutScriptedWorldViewer(auth,database,b,stats);
    }
    if(!Exchange(a,b,database)||!LogoutScriptedWorldViewer(auth,database,a,stats,&b))return false;
    MonsterViewer returned{"EquipOwner","equipown",8171,9090,false,2};returned.x=a.x;returned.y=a.y;
    auto reload=Load();
    //The same durable rows survive both DB7 transfers; only the wallet quantity changed.
    mainsvrt::protocol::WriteU32(reload.databaseRows.data()+1+9*26+11,910);
    mainsvrt::protocol::WriteU32(reload.clientRows.data()+1+9*26+11,910);
    ScriptedWorldScene beside;beside.includeServiceActors=false;beside.incumbent=&b;
    if(!LoadScriptedWorldViewer(port,auth,database,returned,stats,reload)||!EnterScriptedWorldViewer(database,returned,beside)||
       !CheckStep(returned.worldId!=a.worldId,"reload the transferred inventory through a fresh normal selection"))return false;
    return Use(returned,b,database)&&
        LogoutScriptedWorldViewer(auth,database,returned,stats,&b)&&LogoutScriptedWorldViewer(auth,database,b,stats);
}
