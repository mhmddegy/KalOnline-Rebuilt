#pragma once

namespace batch_storage_session {
constexpr WorldFixtureStats stats{149,157,60,5};
struct DynamicIds {std::uint32_t money=0,stored=0,carried=0;};
Bytes Id(std::uint32_t id){Bytes b;AppendNumber(b,id);return b;}
Bytes Gear(unsigned slot,bool database=false,std::uint32_t info=136,bool cached=false){
    Bytes b;
    if(database){AppendNumber(b,60220+slot,2);AppendNumber(b,6200+slot);}
    else{AppendNumber(b,6200+slot);AppendNumber(b,60220+slot,2);}
    b.push_back(0);AppendNumber(b,info);AppendNumber(b,1);
    const bool armor=slot>=4;
    b.insert(b.end(),{static_cast<std::uint8_t>(armor?4:100),static_cast<std::uint8_t>(armor?3:99),
        static_cast<std::uint8_t>(197+slot),1,2,3,4,1,6,
        static_cast<std::uint8_t>(armor&&(!database||cached)?0:7),static_cast<std::uint8_t>(armor&&(!database||cached)?0:8)});
    return b;
}
Bytes Simple(std::uint32_t iid,unsigned index,unsigned quantity,unsigned info,unsigned version,unsigned prefix=7,
             bool database=false,bool rich=true){
    Bytes b;
    if(database){AppendNumber(b,index,2);AppendNumber(b,iid);}else{AppendNumber(b,iid);AppendNumber(b,index,2);}
    b.push_back(static_cast<std::uint8_t>(prefix));AppendNumber(b,info);AppendNumber(b,quantity);
    if(database){
        if(rich)b.insert(b.end(),{13,12,static_cast<std::uint8_t>(version),1,2,3,4,1,6,7,8});
        else b.insert(b.end(),{0,0,static_cast<std::uint8_t>(version),0,0,0,0,0,0,0,0});
    }
    return b;
}
void Add(WorldFixtureLoad& load,const Bytes& db,const Bytes& client){
    ++load.databaseRows.front();load.databaseRows.insert(load.databaseRows.end(),db.begin(),db.end());
    ++load.clientRows.front();load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());
}
void Stored(WorldFixtureLoad& load,const Bytes& row){++load.storageRows.front();load.storageRows.insert(load.storageRows.end(),row.begin(),row.end());}
WorldFixtureLoad Load(unsigned kind,unsigned phase=0,DynamicIds ids={}){
    WorldFixtureLoad l;
    if(kind==0){
        if(phase!=1){for(unsigned i=0;i<10;++i)Add(l,Gear(i,true),Gear(i));
            Add(l,Simple(6210,60230,3,136,210,7,true),Simple(6210,60230,3,136,210));}
        Add(l,Simple(6212,60232,phase?9280:10000,136,207,7,true),Simple(6212,60232,phase?9280:10000,136,207));
        if(phase==1){for(unsigned i=0;i<10;++i)Stored(l,Gear(i,true,152));Stored(l,Simple(6210,60230,3,152,210,7,true));}
    }else if(kind==1){
        Add(l,Simple(6213,60232,1000,136,207,7,true),Simple(6213,60232,1000,136,207));
        Stored(l,Simple(6220,60232,50,152,222,7,true));
    }else if(kind==4){
        Add(l,Simple(6215,60232,1000,136,207,7,true),Simple(6215,60232,1000,136,207));
        Stored(l,Simple(6222,60232,20,16,222,7,true));
    }else if(kind==3){
        Add(l,Simple(6213,60232,2147483637u,136,207,7,true),Simple(6213,60232,2147483637u,136,207));
        Stored(l,Simple(6220,60232,20,152,222,7,true));
    }else{
        if(!phase)Add(l,Simple(6211,60231,5,8,211,7,true),Simple(6211,60231,5,8,211));
        Add(l,Simple(6214,60232,phase?880:1000,136,207,7,true),Simple(6214,60232,phase?880:1000,136,207));
        if(phase)Add(l,Simple(ids.carried,60233,6,8,213,0,true,false),Simple(ids.carried,60233,6,8,213,0));
        if(!phase)Stored(l,Simple(6221,60233,6,24,213,7,true));
        else Stored(l,Simple(ids.stored,60231,5,24,211,0,true,false));
    }
    return l;
}
bool Data(SOCKET db,const Bytes& expected,const char* stage){return db==INVALID_SOCKET||CheckStep(ReadFrame(db)==expected,stage);}
Bytes Deposit(const MonsterViewer& v,unsigned iid,unsigned amount,unsigned mode=0){auto b=Id(iid);AppendNumber(b,v.pid);AppendNumber(b,v.uid);b.push_back(static_cast<std::uint8_t>(mode));AppendNumber(b,amount);return Frame(11,b);}
Bytes Withdrawal(const MonsterViewer& v,unsigned iid,unsigned amount,unsigned mode=0){auto b=Id(iid);AppendNumber(b,v.pid);b.push_back(static_cast<std::uint8_t>(mode));AppendNumber(b,amount);return Frame(12,b);}
Bytes Change(const MonsterViewer& v,unsigned iid,unsigned index,int delta){auto b=Id(iid);AppendNumber(b,v.pid);AppendNumber(b,index,2);AppendNumber(b,static_cast<std::uint32_t>(delta));b.push_back(15);return Frame(8,b);}
Bytes Insert(unsigned owner,unsigned iid,unsigned index,unsigned quantity,unsigned info,unsigned version){auto b=Simple(iid,index,quantity,info,version,0);b.insert(b.end(),{0,static_cast<std::uint8_t>(version)});AppendNumber(b,owner);b.push_back(15);return Frame(6,b);}
Bytes Delete(const MonsterViewer& v,unsigned iid,unsigned index,unsigned quantity,unsigned version=0){auto b=Id(iid);AppendNumber(b,v.pid);AppendNumber(b,index,2);AppendNumber(b,quantity);b.push_back(15);AppendNumber(b,version<<8);b.insert(b.end(),8,0);return Frame(3,b);}
Bytes Quantity(unsigned iid,unsigned quantity){auto b=Id(iid);AppendNumber(b,quantity);b.push_back(15);return Frame(9,b);}
Bytes Credit(unsigned iid,unsigned quantity){auto b=Id(iid);AppendNumber(b,quantity);return Frame(90,b);}
bool Send(MonsterViewer& v,bool deposit,unsigned actor,unsigned count,std::initializer_list<std::pair<unsigned,int>> rows){
    auto b=Id(actor);b.push_back(static_cast<std::uint8_t>(count));for(const auto& r:rows){AppendNumber(b,r.first);AppendNumber(b,static_cast<std::uint32_t>(r.second));}return v.Send(deposit?49:50,b);
}
bool Fee(MonsterViewer& v,SOCKET db,unsigned iid,unsigned quantity,unsigned amount){return CheckStep(v.Read()==Quantity(iid,quantity),"publish exact owned-entry fee including zero")&&Data(db,Change(v,iid,60232,-static_cast<int>(amount)),"persist reason15 fee after notice");}
bool Query(MonsterViewer& v,std::vector<Bytes> rows){
    std::sort(rows.begin(),rows.end(),[](const Bytes& a,const Bytes& b){return static_cast<std::int32_t>(ReadNumber(a,2))<static_cast<std::int32_t>(ReadNumber(b,2));});
    Bytes body{static_cast<std::uint8_t>(rows.size())};for(const auto& r:rows)body.insert(body.end(),r.begin(),r.end());
    return CheckStep(v.Send(52,{})&&v.Read()==Frame(88,body),"query exact signed-IID storage rows without changing backend metadata");
}
bool Enter(SOCKET db,MonsterViewer& v,std::array<unsigned,3>& actors){
    const auto appearance=v.WorldAppearance();
    if(!CheckStep(v.Send(11,Bytes{1,0,0,0,0}),"enter normal account-storage client")||
       !CheckSelfScene(v.client.value,v.row,false,v.worldId,v.name,v.x,&appearance,0,0,v.y))return false;
    const unsigned order[]={0,2,1};
    for(const auto i:order){
        const auto f=v.Read();const auto actor=f.size()==32?ReadNumber(f,3):0;
        if(!actor||actor==v.worldId||(actors[i]&&actors[i]!=actor))return CheckStep(false,"bind complete stationary service identity");
        actors[i]=actor;auto b=Id(actor);AppendNumber(b,8801+i,2);b.push_back(0);AppendNumber(b,i==0?57344:i==1?57408:57409);AppendNumber(b,i==1?7232:7168);AppendNumber(b,0);b.insert(b.end(),{255,255});b.insert(b.end(),8,0);
        if(!CheckStep(f==Frame(52,b),"validate full near, diagonal64 and distant65 service appearances"))return false;
    }
    auto lookup=Id(v.worldId);AppendNumber(lookup,v.pid);
    return CheckStep(v.Read()==Frame(28,Bytes{0}),"complete service scene entry")&&Data(db,Frame(70,lookup),"ordinary saved-position lookup");
}
bool End(SOCKET auth,SOCKET db,MonsterViewer& v,bool loadedOnly=false){
    if(!loadedOnly&&!GroundViewerQuiet(v))return false;
    if(!CheckStep(shutdown(v.client.value,SD_SEND)==0,"retire storage client normally"))return false;
    if(!loadedOnly){auto save=Id(v.pid);save.insert(save.end(),{2,0,0,0});save.insert(save.end(),8,0);save.insert(save.end(),{0,60,1,1,1,5,149,0,157,0});save.insert(save.end(),6,0);AppendNumber(save,v.x);AppendNumber(save,v.y);save.insert(save.end(),9,0);
        if(!Data(db,Frame(2,save),"persist exact unchanged full character at storage retirement"))return false;}
    return (auth==INVALID_SOCKET||CheckAuthLogout(auth,v.sessionId,"release storage account",v.uid))&&CheckStep(SocketEnded(v.client.value),"finish storage transport retirement");
}
bool Wear(MonsterViewer& v,SOCKET db,bool putOn){
    if(!v.Send(putOn?65:66,Id(6200)))return false;
    using equipment_transfer_session::Property;
    const std::vector<Bytes> notices=putOn?std::vector<Bytes>{Property(9,{1016}),Property(27,{20,20}),Property(28,{2,6}),Property(17,{1000}),Property(27,{21,21}),Property(28,{4,8}),Property(9,{1020})}:
        std::vector<Bytes>{Property(9,{20}),Property(27,{22,34}),Property(28,{-2,-1}),Property(17,{65535}),Property(27,{21,33}),Property(28,{-4,-3}),Property(9,{16})};
    for(const auto& n:notices)if(!CheckStep(v.Read()==n,"apply exact stored-and-returned Sword effects"))return false;
    auto b=Id(v.worldId);AppendNumber(b,6200);AppendNumber(b,60220,2);
    return CheckStep(v.Read()==Frame(putOn?5:6,b),"publish exact returned equipment appearance")&&Data(db,Frame(putOn?4:5,Id(6200)),"persist normal equipment wear ownership");
}
bool GearIn(MonsterViewer& v,SOCKET db,unsigned actor){
    if(!Send(v,true,actor,101,{})||!CheckStep(v.Read()==Frame(67,Bytes{39}),"capacity100 precedes batch rows")||
       !Send(v,false,actor,49,{})||!CheckStep(v.Read()==Frame(67,Bytes{40}),"inventory12 plus requested49 exceeds60")||
       !Wear(v,db,true)||!Send(v,true,actor,1,{{0,0},{6200,1}})||!Fee(v,db,6212,9940,60)||!Query(v,{})||!Wear(v,db,false))return false;
    auto b=Id(actor);b.push_back(11);AppendNumber(b,0);AppendNumber(b,0);for(unsigned i=0;i<11;++i){AppendNumber(b,6200+i);AppendNumber(b,1);}
    if(!v.Send(49,b))return false;
    std::vector<Bytes> cache;
    for(unsigned i=0;i<11;++i){if(!CheckStep(v.Read()==Quantity(6200+i,0),"whole supported class removed without General truncation")||!Data(db,Deposit(v,6200+i,i==10?3:1),"Data11 full quantity and owners"))return false;
        cache.push_back(i<10?Gear(i,true,136,true):Simple(6210,60230,3,136,210,0,true,false));}
    return Fee(v,db,6212,9280,660)&&Query(v,cache);
}
bool GearOut(MonsterViewer& v,SOCKET db,unsigned actor){
    std::vector<Bytes> raw;for(unsigned i=0;i<10;++i)raw.push_back(Gear(i,true,152));raw.push_back(Simple(6210,60230,3,152,210,7,true));
    if(!Query(v,raw)||!Send(v,false,actor,1,{{6228,1}})||!GroundViewerQuiet(v))return false;
    auto b=Id(actor);b.push_back(11);for(unsigned i=0;i<11;++i){AppendNumber(b,6200+i);AppendNumber(b,1);}
    if(!v.Send(50,b))return false;
    for(unsigned i=0;i<11;++i)if(!CheckStep(v.Read()==Frame(89,i<10?Gear(i):Simple(6210,60230,3,136,210)),"withdraw whole class-specific row and strip only storedInfo")||!Data(db,Withdrawal(v,6200+i,i==10?3:1),"Data12 full returned quantity"))return false;
    return Query(v,{})&&Wear(v,db,true)&&Wear(v,db,false);
}
bool Money(MonsterViewer& v,SOCKET db,unsigned actor,DynamicIds& ids){
    if(!Query(v,{Simple(6220,60232,50,152,222,7,true)})||!Send(v,true,actor,1,{{6213,100}})||
       !Data(db,Deposit(v,6220,100,1),"Money credit before source debit")||!Data(db,Change(v,6213,60232,-100),"Money principal debit")||
       !CheckStep(v.Read()==Quantity(6213,900),"Money source notice before fee")||!Fee(v,db,6213,840,60)||
       !Send(v,false,actor,1,{{6220,80}})||!CheckStep(v.Read()==Credit(6213,920),"merge Money by template only")||
       !Data(db,Change(v,6213,60232,80),"Money withdrawal inventory credit")||!Data(db,Withdrawal(v,6220,80,1),"Money stored debit")||
       !Send(v,true,actor,1,{{0,0},{6213,920}})||!Data(db,Deposit(v,6220,920,1),"full wallet stored credit")||
       !Data(db,Delete(v,6213,60232,920),"rawV207 Money deletion uses allzero metadata")||!CheckStep(v.Read()==Quantity(6213,0),"delete captured wallet and skip fee")||
       !GroundViewerQuiet(v)||!Query(v,{Simple(6220,60232,990,152,222,7,true)})||!Send(v,false,actor,1,{{6220,20}}))return false;
    const auto fresh=v.Read();ids.money=fresh.size()==18?ReadNumber(fresh,3):0;
    if(!CheckStep(ids.money&&fresh==Frame(89,Simple(ids.money,60232,20,152,0)),"bind new wallet with temporary storedInfo and raw registered prefix")||
       !Data(db,Withdrawal(v,6220,20,1),"partial Money stored debit")||!Data(db,Insert(v.pid,ids.money,60232,20,136,0),"Money insert has prefix0/version0")||
       !Send(v,true,actor,1,{{0,0},{ids.money,1}})||!GroundViewerQuiet(v)||!Send(v,false,actor,1,{{6220,970}})||
       !CheckStep(v.Read()==Credit(ids.money,990),"credit fresh wallet without phantom fee")||!Data(db,Change(v,ids.money,60232,970),"fresh wallet nominal credit")||
       !Data(db,Withdrawal(v,6220,970,2),"last stored Money erased"))return false;
    return Query(v,{});
}
bool QuantityFlow(MonsterViewer& v,SOCKET db,unsigned actor,DynamicIds& ids){
    if(!Send(v,true,actor,1,{{0,0},{6211,2}}))return false;
    Bytes create;if(db!=INVALID_SOCKET){create=ReadFrame(db);ids.stored=create.size()==25?ReadNumber(create,3):0;
        if(!CheckStep(create==Insert(v.uid,ids.stored,60231,2,24,211)&&ReadFrame(db)==Change(v,6211,60231,-2),"General split insertion/debit literal order"))return false;}
    if(!CheckStep(v.Read()==Quantity(6211,3),"partial General source notice")||!Fee(v,db,6214,940,60)||!v.Send(52,{}))return false;
    const auto stored=v.Read();
    if(!ids.stored&&stored.size()==56){const auto a=ReadNumber(stored,6),b=ReadNumber(stored,32);ids.stored=a==6221?b:a;}
    std::vector<Bytes> rows{Simple(ids.stored,60231,2,8,211,0,true,false),Simple(6221,60233,6,24,213,7,true)};
    std::sort(rows.begin(),rows.end(),[](const Bytes& a,const Bytes& b){return static_cast<std::int32_t>(ReadNumber(a,2))<static_cast<std::int32_t>(ReadNumber(b,2));});
    Bytes expected{2};for(const auto& r:rows)expected.insert(expected.end(),r.begin(),r.end());
    if(!CheckStep(ids.stored&&stored==Frame(88,expected),"bind only new exact cached General row")||
       !Send(v,true,actor,1,{{0,0},{6211,3}})||!Data(db,Deposit(v,ids.stored,3,1),"General stored credit")||!Data(db,Delete(v,6211,60231,3,211),"General deletion carries version only")||
       !CheckStep(v.Read()==Quantity(6211,0),"depleted General notice")||!Fee(v,db,6214,880,60)||!Send(v,false,actor,1,{{6221,2}}))return false;
    const auto fresh=v.Read();ids.carried=fresh.size()==18?ReadNumber(fresh,3):0;
    if(!CheckStep(ids.carried&&fresh==Frame(89,Simple(ids.carried,60233,2,24,213)),"partial General client retains prefix7 and stored bit")||
       !Data(db,Withdrawal(v,6221,2,1),"partial General stored debit")||!Data(db,Insert(v.pid,ids.carried,60233,2,8,213),"General new inventory uses prefix0 Info88 sourceVersion")||
       !Send(v,false,actor,1,{{6221,4}})||!CheckStep(v.Read()==Credit(ids.carried,6),"General stack merge client credit")||
       !Data(db,Change(v,ids.carried,60233,4),"General target persisted credit")||!Data(db,Withdrawal(v,6221,4,2),"General stored source erased"))return false;
    return Query(v,{Simple(ids.stored,60231,5,8,211,0,true,false)});
}
bool Flags(MonsterViewer& v,SOCKET db,unsigned actor){
    return Query(v,{Simple(6222,60232,20,16,222,7,true)})&&Send(v,false,actor,1,{{6222,20}})&&
        CheckStep(v.Read()==Credit(6215,1020),"Money merges despite different Info88 and raw versions")&&
        Data(db,Change(v,6215,60232,20),"different-flags credit carries no class/Info/version hint")&&
        Data(db,Withdrawal(v,6222,20,2),"different-flags Money stored source erased")&&Query(v,{});
}
bool Cap(MonsterViewer& v,SOCKET db,unsigned actor){
    return Send(v,false,actor,1,{{6220,20}})&&CheckStep(v.Read()==Credit(6213,0x7fffffffu),"clamp positive Money merge to INT_MAX")&&
        Data(db,Change(v,6213,60232,20),"clamped client still queues nominal positive delta")&&Data(db,Withdrawal(v,6220,20,2),"clamped credit still consumes stored source")&&Query(v,{});
}
} // namespace batch_storage_session

bool DriveScriptedBatchStorage(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener){
    using namespace batch_storage_session;
    fixtureWaitClock.Pause();std::array<unsigned,3> actors{};DynamicIds ids;
    MonsterViewer a{"BatchStoreA","bstoreaccta",8241,9160,false,2};a.x=57344;a.y=7168;a.z=0;
    if(!LoadScriptedWorldViewer(port,auth,db,a,stats,Load(0))||!Enter(db,a,actors)||!GearIn(a,db,actors[0])||!End(auth,db,a))return false;
    MonsterViewer returned{"BatchStoreA","bstoreaccta",8241,9160,false,2};returned.x=a.x;returned.y=a.y;returned.z=0;
    if(!LoadScriptedWorldViewer(port,auth,db,returned,stats,Load(0,1))||!Enter(db,returned,actors)||!GearOut(returned,db,actors[0])||!End(auth,db,returned))return false;
    MonsterViewer money{"BatchMoney","bstoremoney",8243,9162,false,2};money.x=a.x;money.y=a.y;money.z=0;
    if(!LoadScriptedWorldViewer(port,auth,db,money,stats,Load(1))||!Enter(db,money,actors)||!Money(money,db,actors[0],ids)||!End(auth,db,money))return false;
    MonsterViewer quantity{"BatchStack","bstorestack",8244,9163,false,2};quantity.x=a.x;quantity.y=a.y;quantity.z=0;
    if(!LoadScriptedWorldViewer(port,auth,db,quantity,stats,Load(2))||!Enter(db,quantity,actors)||!QuantityFlow(quantity,db,actors[0],ids)||!End(auth,db,quantity))return false;
    MonsterViewer capped{"BatchMoney","bstoremoney",8243,9162,false,2};capped.x=a.x;capped.y=a.y;capped.z=0;
    if(!LoadScriptedWorldViewer(port,auth,db,capped,stats,Load(3))||!Enter(db,capped,actors)||!Cap(capped,db,actors[0])||!End(auth,db,capped))return false;
    MonsterViewer flags{"BatchFlags","bstoreflags",8245,9164,false,2};flags.x=a.x;flags.y=a.y;flags.z=0;
    return LoadScriptedWorldViewer(port,auth,db,flags,stats,Load(4))&&Enter(db,flags,actors)&&Flags(flags,db,actors[0])&&End(auth,db,flags)&&CheckStep(listener.WorldPopulation()==0,"retire complete batch-storage native worlds");
}
