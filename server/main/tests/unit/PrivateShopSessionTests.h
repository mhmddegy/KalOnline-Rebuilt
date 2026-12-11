#pragma once

namespace private_shop_session {
Bytes Id(std::uint32_t value) { Bytes body; AppendNumber(body,value); return body; }
Bytes Title(std::uint32_t id,const std::string& text) { Bytes b{1};AppendNumber(b,id);AppendText(b,text.c_str());return Frame(13,b); }
Bytes Action(std::uint32_t id,std::uint8_t mode,const std::string& title={}) {auto b=Id(id);b.insert(b.end(),{11,mode});AppendText(b,title.c_str());return Frame(61,b);}
Bytes Item(std::uint32_t iid,std::uint16_t index,std::uint32_t count,std::uint32_t info=0) {
    auto b=Id(iid);AppendNumber(b,index,2);b.push_back(0);AppendNumber(b,info);AppendNumber(b,count);return b;
}
Bytes Listing(std::uint32_t iid,std::uint16_t index,std::uint32_t count,std::uint32_t price,std::uint32_t info=0) {
    auto b=Item(iid,index,count,info);b.insert(b.end(),11,0);AppendNumber(b,price);return b;
}
Bytes Snapshot(const MonsterViewer& seller,std::uint32_t revision,const std::vector<Bytes>& rows) {
    Bytes b{0};AppendNumber(b,seller.worldId);AppendNumber(b,revision);b.push_back(static_cast<std::uint8_t>(rows.size()));
    for(const auto& row:rows)b.insert(b.end(),row.begin(),row.end());return Frame(13,b);
}
Bytes OwnerWrite(std::uint32_t iid,std::uint32_t from,std::uint32_t to,std::uint16_t index,std::uint32_t count) {
    auto b=Id(iid);AppendNumber(b,from);AppendNumber(b,to);AppendNumber(b,index,2);b.push_back(26);AppendNumber(b,count);return Frame(7,b);
}
Bytes Removal(std::uint32_t iid) {auto b=Id(iid);b.push_back(26);return Frame(8,b);}
Bytes Deletion(std::uint32_t iid,std::uint32_t pid,std::uint16_t index,std::uint32_t count,std::uint8_t version) {
    auto b=Id(iid);AppendNumber(b,pid);AppendNumber(b,index,2);AppendNumber(b,count);b.push_back(26);AppendNumber(b,std::uint32_t{version}<<8);b.insert(b.end(),8,0);return Frame(3,b);
}
bool Add(MonsterViewer& seller,std::uint32_t iid,std::uint32_t count,std::uint32_t price) {
    Bytes b{0};AppendNumber(b,iid);AppendNumber(b,count);AppendNumber(b,price);
    return seller.Send(58,b)&&GroundViewerQuiet(seller);
}
bool Remove(MonsterViewer& seller,std::uint32_t iid) {Bytes b{1};AppendNumber(b,iid);return seller.Send(58,b)&&GroundViewerQuiet(seller);}
bool Query(MonsterViewer& viewer,const MonsterViewer& seller,std::uint8_t mode=0) {Bytes b{mode};AppendNumber(b,seller.worldId);return viewer.Send(70,b);}
bool Buy(MonsterViewer& buyer,const MonsterViewer& seller,std::uint32_t revision,
         std::initializer_list<std::pair<std::uint32_t,std::int32_t>> rows) {
    auto b=Id(seller.worldId);AppendNumber(b,revision);b.push_back(static_cast<std::uint8_t>(rows.size()));
    for(const auto& row:rows){AppendNumber(b,row.first);AppendNumber(b,static_cast<std::uint32_t>(row.second));}return buyer.Send(71,b);
}
bool Open(MonsterViewer& seller,MonsterViewer& buyer,std::uint8_t mode,const std::string& title={}) {
    const auto expected=Action(seller.worldId,mode,mode?title:std::string{});
    return seller.Send(67,Bytes{mode})&&CheckStep(seller.Read()==expected&&buyer.Read()==expected,"broadcast exact private-shop action including raw mode and title");
}
bool SetTitle(MonsterViewer& seller,const std::string& title) {Bytes b{2};AppendText(b,title.c_str());return seller.Send(58,b);}
bool Enter(std::uint16_t port,SOCKET auth,SOCKET database,MonsterViewer& a,MonsterViewer& b,const WorldFixtureLoad& first,const WorldFixtureLoad& second) {
    a.x=2048;a.y=2048;b.x=2080;b.y=2048;ScriptedWorldScene empty;empty.includeServiceActors=false;auto beside=empty;beside.incumbent=&a;
    return LoadScriptedWorldViewer(port,auth,database,a,arenaArmedStats,first)&&EnterScriptedWorldViewer(database,a,empty)&&
        LoadScriptedWorldViewer(port,auth,database,b,arenaArmedStats,second)&&EnterScriptedWorldViewer(database,b,beside);
}
bool Logout(SOCKET auth,SOCKET database,MonsterViewer& a,MonsterViewer& b) {
    return LogoutScriptedWorldViewer(auth,database,a,arenaArmedStats,&b)&&LogoutScriptedWorldViewer(auth,database,b,arenaArmedStats);
}
}

bool DriveScriptedPrivateShop(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener)
{
    using namespace private_shop_session;
    fixtureWaitClock.Pause();
    for(unsigned mode=0;mode<4;++mode) {
        const bool whole=mode==1||mode==2,merge=mode==2,money=mode==3;
        MonsterViewer a{"ShopSeller","shopacct",8149,9068,false,2},b{"ShopBuyer","buyacct",8150,9069,false,2};
        WorldFixtureLoad first,second;
        AppendWorldFixtureGeneral(first,5520,60070,whole?2:5,0,197);
        if(mode!=1)AppendWorldFixtureGeneral(first,5521,31,100);
        if(merge)AppendWorldFixtureGeneral(second,5522,60070,5,0,145);
        AppendWorldFixtureGeneral(second,5523,31,1000);
        if(!Enter(port,auth,database,a,b,first,second))return false;
        const auto iid=money?5521u:5520u;const std::uint16_t index=money?31:60070;
        const auto listed=money?40u:whole?2u:4u,quantity=money?25u:2u,price=money?2u:10u;
        if(!SetTitle(a,"Native shop")||!Add(a,iid,listed,price)||!Query(b,a))return false;
        const auto actual=b.Read(),expected=Snapshot(a,0,{Listing(iid,index,listed,price)});
        if(actual!=expected){std::fprintf(stderr,"Shop initial listing mode%u expected:",mode);for(auto x:expected)std::fprintf(stderr,"%02X",x);std::fprintf(stderr," actual:");for(auto x:actual)std::fprintf(stderr,"%02X",x);std::fputc('\n',stderr);}
        if(!CheckStep(actual==expected,"closed shop query caches the exact30-byte listing")||
           !Open(a,b,7,"Native shop"))return false;
        const auto currencyBefore=listener.CurrencyChange();
        if(!Buy(b,a,0,{{iid,static_cast<std::int32_t>(quantity)}}))return false;
        if(whole) {
            if(a.Read()!=Removal(iid)||ReadFrame(database)!=OwnerWrite(iid,a.pid,0,index,2))return false;
            if(merge) {
                if(!ReadMerchantQuantity(b,database,5522,60070,7,2,26)||ReadFrame(database)!=Deletion(iid,b.pid,60070,2,197))return false;
            }else if(b.Read()!=Frame(7,Item(iid,index,2,4))||ReadFrame(database)!=OwnerWrite(iid,0,b.pid,index,2))return false;
        }else {
            if(!ReadMerchantQuantity(a,database,iid,index,money?75:3,-static_cast<std::int32_t>(quantity),26))return false;
            if(money) {if(!ReadMerchantQuantity(b,database,5523,31,1025,25,26))return false;}
            else {std::uint32_t fresh=0;if(!ReadNewMerchantItem(b,database,60070,2,26,fresh)||!fresh)return false;}
        }
        const auto cost=quantity*price;
        if(!ReadMerchantQuantity(b,database,5523,31,money?975:980,-static_cast<std::int32_t>(cost),26))return false;
        if(mode==1) {std::uint32_t fresh=0;if(!ReadNewMerchantItem(a,database,31,20,26,fresh))return false;}
        else if(!ReadMerchantQuantity(a,database,5521,31,money?125:120,static_cast<std::int32_t>(cost),26))return false;
        const std::vector<Bytes> remainder=whole?std::vector<Bytes>{}:std::vector<Bytes>{Listing(iid,index,listed-quantity,price)};
        if(!CheckStep(b.Read()==Snapshot(a,0,remainder)&&a.Read()==Snapshot(a,0,remainder),"purchase refreshes buyer then seller without revision change")||
           !CheckStep(listener.CurrencyChange()==currencyBefore+(mode==1?20:0),"reason26 counts only a newly inserted seller wallet")||
           !Open(a,b,0)||!GroundViewerQuiet(a)||!GroundViewerQuiet(b)||!SocketsQuiet(database)||!Logout(auth,database,a,b))return false;
    }
    return true;
}

bool DriveScriptedPrivateShopControls(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener&)
{
    using namespace private_shop_session;
    fixtureWaitClock.Pause();
    MonsterViewer a{"ShopSeller","shopacct",8149,9068,false,2},b{"ShopBuyer","buyacct",8150,9069,false,2};
    WorldFixtureLoad first,second;AppendWorldFixtureGeneral(first,5520,60070,5);AppendWorldFixtureGeneral(second,5523,31,1000);
    if(!Enter(port,auth,database,a,b,first,second)||!SetTitle(a,"Original title")||!Add(a,5520,4,10)||!Open(a,b,3,"Original title")||
       !a.Send(67,Bytes{9})||!GroundViewerQuiet(a)||!GroundViewerQuiet(b)||!Add(a,5520,1,99)||!Query(b,a)||
       b.Read()!=Snapshot(a,1,{Listing(5520,60070,4,10)})||!Buy(b,a,0,{{5520,1}})||
       b.Read()!=Snapshot(a,1,{Listing(5520,60070,4,10)})||b.Read()!=Frame(67,Bytes{48})||
       !Buy(b,a,1,{{5529,1},{5520,5},{5520,0},{5520,-1}})||b.Read()!=Frame(68,Bytes{45,0x99,0x15,0,0})||
       b.Read()!=Frame(68,Bytes{46,0x90,0x15,0,0})||b.Read()!=Snapshot(a,1,{Listing(5520,60070,4,10)})||a.Read()!=Snapshot(a,1,{Listing(5520,60070,4,10)}))return false;
    for(const auto& text:{std::string(64,'A'),std::string(65,'B')}) {
        const auto effective=text.size()==64?text:std::string{};
        if(!SetTitle(a,text)||a.Read()!=Title(a.worldId,effective)||b.Read()!=Title(a.worldId,effective))return false;
    }
    // Original45DB40 rejects listed IIDs before class wear, preserving stock/revision.
    if(!a.Send(65,Id(5520))||a.Read()!=Frame(67,Bytes{52})||!GroundViewerQuiet(a)||
       !Query(b,a)||b.Read()!=Snapshot(a,1,{Listing(5520,60070,4,10)})||
       !Remove(a,5520)||!Add(a,5520,4,0x40000000u)||
       !Buy(b,a,3,{{5520,2}})||b.Read()!=Snapshot(a,3,{Listing(5520,60070,4,0x40000000u)})||
       a.Read()!=Snapshot(a,3,{Listing(5520,60070,4,0x40000000u)})||!SocketsQuiet(database)||
       !Remove(a,12345)||!Query(b,a)||b.Read()!=Snapshot(a,4,{Listing(5520,60070,4,0x40000000u)})||
       !Open(a,b,0)||!Buy(b,a,4,{{5520,1}})||b.Read()!=Frame(67,Bytes{50}))return false;
    if(!a.Send(15,Bytes{1,0,0,0,0})||!GroundViewerQuiet(a)||
       !quest_general_state_session::Set(a,4,256,74904,&b)||
       !a.Send(58,Bytes{99})||a.Read()!=Frame(95,Bytes{10})||!Query(b,a,99)||a.Read()!=Frame(95,Bytes{10})||
       !a.Send(67,Bytes{1})||!GroundViewerQuiet(a)||!GroundViewerQuiet(b)||
       !quest_general_state_session::Set(a,5,0,74905,&b)||
       !a.Send(34,Id(b.worldId))||b.Read()!=Frame(75,Id(a.worldId))||!b.Send(67,Bytes{1})||!GroundViewerQuiet(b)||
       !player_trade_session::Started(a,b,false)||!a.Send(67,Bytes{1})||!GroundViewerQuiet(a)||!GroundViewerQuiet(b)||
       !a.Send(36,{})||!player_trade_session::Ended(a,b,3)||!quest_party_session::Pair(a,b)||
       !a.Send(67,Bytes{1})||!GroundViewerQuiet(a)||!GroundViewerQuiet(b)||!b.Send(47,{})||
       b.Read()!=Frame(67,Bytes{32})||a.Read()!=quest_party_session::Left(b)||a.Read()!=Frame(67,Bytes{36}))return false;
    return CheckStep(Logout(auth,database,a,b),"shop state controls and pending/active trade/party guards leave ordinary retirement intact");
}

bool DriveScriptedPrivateShopResting(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener,
                                    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake)
{
    using namespace private_shop_session;
    fixtureWaitClock.Pause();
    for(unsigned mode=0;mode<5;++mode) {
        const bool learned=mode==2;
        const bool noPoints=mode==3;
        MonsterViewer a{"ShopSeller","shopacct",8149,9068,false,static_cast<std::uint8_t>(learned||noPoints?30:2)};
        MonsterViewer b{"ShopBuyer","buyacct",8150,9069,false,2};
        a.x=2048;a.y=2048;b.x=2080;b.y=2048;
        WorldFixtureStats stats{10,10,60,5};
        if(learned||noPoints){stats.specialty=2;stats.skillPoints=learned?3:0;}
        WorldFixtureLoad inventory;if(mode==1)inventory.skills=Bytes{2,11,1,11,2};
        if(noPoints)inventory.skills=Bytes{1,11,1};
        FixtureActivationVitals activation;
        ScriptedWorldScene empty;empty.includeServiceActors=false;auto beside=empty;beside.incumbent=&a;
        const auto gameStart=ReadFixtureChatTick();
        if(!LoadScriptedWorldViewer(port,auth,database,a,stats,inventory,{},&activation)||!EnterScriptedWorldViewer(database,a,empty)||
           !LoadScriptedWorldViewer(port,auth,database,b,arenaArmedStats)||!EnterScriptedWorldViewer(database,b,beside))return false;
        if(learned) {
            auto learn=Id(a.pid);learn.push_back(11);AppendNumber(learn,3,2);
            auto upgrade=Id(a.pid);upgrade.insert(upgrade.end(),{11,2});AppendNumber(upgrade,3,2);
            if(!a.Send(41,Bytes{11})||a.Read()!=Frame(81,Bytes{11,1})||ReadFrame(database)!=Frame(9,learn)||
               !a.Send(42,Bytes{11})||a.Read()!=Frame(81,Bytes{11,2})||ReadFrame(database)!=Frame(10,upgrade)||
               !a.Send(42,Bytes{11})||!GroundViewerQuiet(a)||!SocketsQuiet(database))return false;
        }
        if(noPoints&&(!a.Send(42,Bytes{11})||!a.Send(41,Bytes{11})||!GroundViewerQuiet(a)||!SocketsQuiet(database)))return false;
        if(mode==4) {
            auto identity=Id(a.worldId);auto magic=identity;magic.insert(magic.end(),8,0);
            auto start=identity;start.insert(start.end(),{3,255});auto stop=identity;stop.insert(stop.end(),{3,0});
            if(!a.Send(mainsvrt::protocol::client_to_main::setResting,Bytes{255})||
               a.Read()!=Frame(71,magic)||a.Read()!=Frame(61,start)||b.Read()!=Frame(71,magic)||b.Read()!=Frame(61,start))return false;
            auto timer=fixtureWaitClock.Read();
            if(!AdvanceFixtureTimers(waitLoop,wake,timer+1100,gameStart+4999)||
               a.Read()!=RecoveryNotice(7,11)||a.Read()!=RecoveryNotice(8,11)||!GroundViewerQuiet(a)||
               !a.Send(mainsvrt::protocol::client_to_main::setResting,Bytes{1})||!GroundViewerQuiet(a)||
               !AdvanceFixtureTimers(waitLoop,wake,timer+2202,gameStart+5000)||
               a.Read()!=RecoveryNotice(7,36)||a.Read()!=RecoveryNotice(8,31)||
               !a.Send(mainsvrt::protocol::client_to_main::setResting,Bytes{0})||
               a.Read()!=Frame(61,stop)||b.Read()!=Frame(61,stop))return false;
            stats.hp=36;stats.mp=31;
            if(!LogoutScriptedWorldViewer(auth,database,a,stats,&b)||!LogoutScriptedWorldViewer(auth,database,b,arenaArmedStats))return false;
            continue;
        }
        if(!Open(a,b,1))return false;
        listener.SeedHandshake(17);mainsvrt::CServerRandom random;random.Seed(17);
        const auto rank=noPoints?1u:mode?2u:0u;
        stats.hp=static_cast<std::uint16_t>(10+(std::min)(activation.maxHp/100,40));
        stats.mp=static_cast<std::uint16_t>(10+(std::min)(activation.maxMp/100,20));
        const auto standingHp=stats.hp,standingMp=stats.mp;
        stats.hp=static_cast<std::uint16_t>(stats.hp+7*rank+(rank?random.Next()%(2*rank+1):0)+25);
        stats.mp=static_cast<std::uint16_t>(stats.mp+6*rank+(rank?random.Next()%(2*rank+1):0)+20);
        auto timer=fixtureWaitClock.Read();
        if(!AdvanceFixtureTimers(waitLoop,wake,timer+1100,gameStart)||
           !CheckStep(a.Read()==RecoveryNotice(7,standingHp)&&a.Read()==RecoveryNotice(8,standingMp)&&
                      a.Read()==RecoveryNotice(7,stats.hp)&&a.Read()==RecoveryNotice(8,stats.mp),
                      "standing recovery precedes exact resting HP/MP, using final loaded or freely upgraded skill11")||
           !SocketsQuiet(database))return false;
        if(mode==0) {
            timer=fixtureWaitClock.Read();
            if(!AdvanceFixtureTimers(waitLoop,wake,timer+1100,gameStart+3999)||!GroundViewerQuiet(a)||
               !AdvanceFixtureTimers(waitLoop,wake,timer+2202,gameStart+4000))return false;
            stats.hp+=25;stats.mp+=20;
            if(a.Read()!=RecoveryNotice(7,stats.hp)||a.Read()!=RecoveryNotice(8,stats.mp)||!Open(a,b,0))return false;
            timer=fixtureWaitClock.Read();
            if(!AdvanceFixtureTimers(waitLoop,wake,timer+1100,gameStart+8000)||a.Read()!=RecoveryNotice(7,++stats.hp)||
               !GroundViewerQuiet(a)||!Open(a,b,1)||!AdvanceFixtureTimers(waitLoop,wake,timer+2202,gameStart+8000))return false;
            stats.hp+=25;stats.mp+=20;
            if(!CheckStep(a.Read()==RecoveryNotice(7,stats.hp)&&a.Read()==RecoveryNotice(8,stats.mp),
                          "resting interval is unsigned4000 and close/reopen retains the due deadline"))return false;
        }
        if(!Open(a,b,0)||!LogoutScriptedWorldViewer(auth,database,a,stats,&b)||
           !LogoutScriptedWorldViewer(auth,database,b,arenaArmedStats))return false;
    }
    return true;
}
