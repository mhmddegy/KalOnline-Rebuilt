#pragma once

namespace player_trade_session {

Bytes Id(std::uint32_t value) { Bytes body; AppendNumber(body,value); return body; }
Bytes Drop(std::uint32_t iid,std::uint32_t quantity) {auto body=Id(iid);AppendNumber(body,quantity);return body;}
Bytes Answer(std::uint8_t mode,std::uint32_t id) { Bytes body{mode};AppendNumber(body,id);return body; }
Bytes Offers(std::initializer_list<std::pair<std::uint32_t,std::int32_t>> entries)
{
    Bytes body{static_cast<std::uint8_t>(entries.size())};
    for(const auto& entry:entries){AppendNumber(body,entry.first);AppendNumber(body,static_cast<std::uint32_t>(entry.second));}
    return body;
}
Bytes Item(std::uint32_t id,std::uint16_t index,std::uint32_t quantity)
{
    Bytes body;AppendNumber(body,id);AppendNumber(body,index,2);body.insert(body.end(),5,0);AppendNumber(body,quantity);return body;
}
Bytes OwnerWrite(std::uint32_t id,std::uint32_t from,std::uint32_t to,std::uint16_t index,std::uint32_t quantity)
{
    Bytes b;AppendNumber(b,id);AppendNumber(b,from);AppendNumber(b,to);AppendNumber(b,index,2);b.push_back(10);AppendNumber(b,quantity);return Frame(7,b);
}
Bytes Removal(std::uint32_t iid) {auto b=Id(iid);b.push_back(10);return Frame(8,b);}
Bytes Deletion(std::uint32_t iid,std::uint32_t owner,std::uint16_t index,std::uint32_t count)
{
    Bytes b;AppendNumber(b,iid);AppendNumber(b,owner);AppendNumber(b,index,2);AppendNumber(b,count);b.push_back(10);
    b.insert(b.end(),12,0);return Frame(3,b);
}
bool Started(MonsterViewer& first,MonsterViewer& second,bool request=true)
{
    return (!request || (first.Send(34,Id(second.worldId))&&second.Read()==Frame(75,Id(first.worldId)))) &&
        second.Send(35,Answer(1,first.worldId)) &&
        CheckStep(first.Read()==Frame(77,Answer(1,second.worldId))&&second.Read()==Frame(77,Answer(1,first.worldId)),
                  "normal acceptance shares a trade and binds both actor identities");
}
bool Staged(MonsterViewer& owner,MonsterViewer& other,
             std::initializer_list<std::pair<std::uint32_t,std::int32_t>> offers,
             const std::vector<Bytes>& rows)
{
    Bytes b{static_cast<std::uint8_t>(rows.size())};for(const auto& row:rows)b.insert(b.end(),row.begin(),row.end());
    return owner.Send(28,Offers(offers)) && CheckStep(other.Read()==Frame(79,b),"stage exact counted item rows only to the counterpart");
}
bool Ended(MonsterViewer& first,MonsterViewer& second,std::uint8_t mode)
{
    return CheckStep(first.Read()==Frame(78,Bytes{mode})&&second.Read()==Frame(78,Bytes{mode}),"send exact trade completion/cancel mode to both participants");
}
bool Confirm(MonsterViewer& first,MonsterViewer& second,bool repeat=false)
{
    if(!first.Send(62,{})||second.Read()!=Frame(67,Bytes{22})||!GroundViewerQuiet(first))return false;
    if(repeat && (!first.Send(62,{})||second.Read()!=Frame(67,Bytes{22})))return false;
    return second.Send(62,{})&&first.Read()==Frame(67,Bytes{22});
}
bool Enter(std::uint16_t port,SOCKET auth,SOCKET database,MonsterViewer& a,MonsterViewer& b,
           const WorldFixtureLoad& aLoad,const WorldFixtureLoad& bLoad)
{
    a.x=2048;a.y=2048;b.x=2080;b.y=2048;
    ScriptedWorldScene empty;empty.includeServiceActors=false;auto beside=empty;beside.incumbent=&a;
    return LoadScriptedWorldViewer(port,auth,database,a,arenaArmedStats,aLoad)&&
        EnterScriptedWorldViewer(database,a,empty)&&LoadScriptedWorldViewer(port,auth,database,b,arenaArmedStats,bLoad)&&
        EnterScriptedWorldViewer(database,b,beside);
}
bool Logout(SOCKET auth,SOCKET database,MonsterViewer& a,MonsterViewer& b)
{
    return LogoutScriptedWorldViewer(auth,database,a,arenaArmedStats,&b)&&
        LogoutScriptedWorldViewer(auth,database,b,arenaArmedStats);
}
}

bool DriveScriptedPlayerTrade(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener)
{
    using namespace player_trade_session;
    fixtureWaitClock.Pause();
    for(unsigned mode=0;mode<4;++mode){
        const bool merge=mode==1,wholeMoney=mode==2,reverse=mode==3;
        const std::uint16_t bIndex=merge?60060:60061;
        MonsterViewer a{"TradeFixtureA","tradeaccta",8141,9060,false,2};
        MonsterViewer b{"TradeFixtureB","tradeacctb",8142,9061,false,2};
        WorldFixtureLoad aLoad,bLoad;
        AppendWorldFixtureGeneral(aLoad,5470,60060,2);AppendWorldFixtureGeneral(aLoad,5471,31,100);
        AppendWorldFixtureGeneral(bLoad,5472,bIndex,5);if(!wholeMoney)AppendWorldFixtureGeneral(bLoad,5473,31,40);
        if(!Enter(port,auth,database,a,b,aLoad,bLoad)||!Started(a,b))return false;
        const auto amount=wholeMoney?100:25;
        if(reverse){if(!Staged(a,b,{{5471,amount},{5470,2}},{Item(5471,31,amount),Item(5470,60060,2)}))return false;}
        else if(!Staged(a,b,{{5470,2},{5471,amount}},{Item(5470,60060,2),Item(5471,31,amount)}))return false;
        if(!Staged(b,a,{{5472,2}},{Item(5472,bIndex,2)})||!SocketsQuiet(database)||!Confirm(a,b,true))return false;
        const auto general=[&]{
            if(a.Read()!=Removal(5470)||ReadFrame(database)!=OwnerWrite(5470,a.pid,0,60060,2))return false;
            if(merge)return ReadMerchantQuantity(b,database,5472,60060,7,2,10)&&ReadFrame(database)==Deletion(5470,b.pid,60060,2);
            return b.Read()==Frame(7,Item(5470,60060,2))&&ReadFrame(database)==OwnerWrite(5470,0,b.pid,60060,2);
        };
        const auto money=[&]{
            if(wholeMoney)return a.Read()==Removal(5471)&&ReadFrame(database)==OwnerWrite(5471,a.pid,0,31,100)&&
                b.Read()==Frame(7,Item(5471,31,100))&&ReadFrame(database)==OwnerWrite(5471,0,b.pid,31,100);
            return ReadMerchantQuantity(a,database,5471,31,75,-25,10)&&ReadMerchantQuantity(b,database,5473,31,65,25,10);
        };
        if(!(reverse?(money()&&general()):(general()&&money())))return false;
        std::uint32_t fresh=0;
        if(!ReadMerchantQuantity(b,database,5472,bIndex,merge?5:3,-2,10)||
           !ReadNewMerchantItem(a,database,bIndex,2,10,fresh)||!fresh||fresh==5470||fresh==5472||
           !Ended(a,b,1)||!CheckStep(listener.CurrencyChange()==0,"trade transfers and wallet merges preserve the global currency statistic")||
           !GroundViewerQuiet(a)||!GroundViewerQuiet(b)||!SocketsQuiet(database)||!Logout(auth,database,a,b))return false;
    }
    return true;
}

bool DriveScriptedPlayerTradeControls(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener&)
{
    using namespace player_trade_session;
    fixtureWaitClock.Pause();
    MonsterViewer a{"TradeFixtureA","tradeaccta",8141,9060,false,2};
    MonsterViewer b{"TradeFixtureB","tradeacctb",8142,9061,false,2};
    WorldFixtureLoad aLoad,bLoad;
    AppendWorldFixtureGeneral(aLoad,5470,60060,5);AppendWorldFixtureGeneral(aLoad,5471,31,100);
    AppendWorldFixtureGeneral(bLoad,5472,60061,5);AppendWorldFixtureGeneral(bLoad,5473,31,40);
    if(!Enter(port,auth,database,a,b,aLoad,bLoad)||
       !a.Send(15,Bytes{1,0,0,0,0})||!GroundViewerQuiet(a)||
       !b.Send(15,Bytes{1,0,0,0,0})||!GroundViewerQuiet(b)||
       !quest_general_state_session::Set(a,4,256,74904,&b)||!a.Send(34,Id(b.worldId))||a.Read()!=Frame(95,Bytes{7})||
       !quest_general_state_session::Set(a,5,0,74905,&b)||!quest_general_state_session::Set(b,4,256,74904,&a)||
       !a.Send(34,Id(b.worldId))||a.Read()!=Frame(95,Bytes{8})||
       !Started(a,b,false)||!a.Send(36,{})||!Ended(a,b,3)||!quest_general_state_session::Set(b,5,0,74905,&a)||
       !quest_general_state_session::Set(a,14,16,74917,&b)||!a.Send(34,Id(b.worldId))||!GroundViewerQuiet(a)||!GroundViewerQuiet(b)||
       !b.Send(35,Answer(1,a.worldId))||b.Read()!=Frame(67,Bytes{60})||!quest_general_state_session::Set(a,15,0,74918,&b)||
       !a.Send(34,Id(a.worldId))||!a.Send(34,Id(0x7fffffff))||
       !GroundViewerQuiet(a)||!a.Send(34,Id(b.worldId))||b.Read()!=Frame(75,Id(a.worldId))||
       !a.Send(34,Id(b.worldId))||a.Read()!=Frame(67,Bytes{19})||
       !b.Send(35,Answer(0,a.worldId))||a.Read()!=Frame(77,Answer(0,b.worldId))||!GroundViewerQuiet(b)||
       !a.Send(34,Id(b.worldId))||b.Read()!=Frame(75,Id(a.worldId))||!a.Send(36,{})||
       !a.Send(34,Id(b.worldId))||a.Read()!=Frame(67,Bytes{19})||
       // The absent-target answer clears B's pending flag without a reply. Wait
       // for B's ordinary ordered fence before issuing A's new request: two
       // independent TCP streams do not establish this dependency by send order.
       !b.Send(35,Answer(0,0x7fffffff))||!GroundViewerQuiet(b)||!Started(a,b)||!a.Send(36,{})||!Ended(a,b,3)||
       !a.Send(36,{})||!GroundViewerQuiet(a)||!GroundViewerQuiet(b))return false;
    // An unsolicited answer is accepted. Invalid staging clears all accumulated earlier offers.
    if(!Started(a,b,false)||!a.Send(28,Offers({}))||!GroundViewerQuiet(a)||!GroundViewerQuiet(b)||
       !a.Send(28,Offers({{5470,0}}))||a.Read()!=Frame(67,Bytes{21})||
       !a.Send(28,Offers({{5470,-1}}))||a.Read()!=Frame(67,Bytes{21})||
       !Staged(a,b,{{5470,1}},{Item(5470,60060,1)})||
       !a.Send(28,Offers({{5470,1},{5479,1}}))||a.Read()!=Frame(67,Bytes{21})||
       !Confirm(a,b)||!Ended(a,b,1)||!SocketsQuiet(database))return false;
    // Duplicate and repeated staging retain both vector entries rather than overwriting by IID.
    std::uint32_t fresh=0;
    if(!Started(a,b,false)||!Staged(a,b,{{5470,1},{5470,1}},{Item(5470,60060,1),Item(5470,60060,1)})||
       !a.Send(26,Drop(5470,1))||!GroundViewerQuiet(a)||!GroundViewerQuiet(b)||!SocketsQuiet(database)||
       !Confirm(a,b)||!ReadMerchantQuantity(a,database,5470,60060,4,-1,10)||
       !ReadNewMerchantItem(b,database,60060,1,10,fresh)||!ReadMerchantQuantity(a,database,5470,60060,3,-1,10)||
       !ReadMerchantQuantity(b,database,fresh,60060,2,1,10)||!Ended(a,b,1))return false;
    if(!Started(a,b,false)||!Staged(a,b,{{5470,1}},{Item(5470,60060,1)})||
       !Staged(a,b,{{5470,1}},{Item(5470,60060,1)})||!Confirm(a,b)||
       !ReadMerchantQuantity(a,database,5470,60060,2,-1,10)||!ReadMerchantQuantity(b,database,fresh,60060,3,1,10)||
       !ReadMerchantQuantity(a,database,5470,60060,1,-1,10)||!ReadMerchantQuantity(b,database,fresh,60060,4,1,10)||
       !Ended(a,b,1)||!Logout(auth,database,a,b))return false;
    return true;
}

bool DriveScriptedPlayerTradeCapacity(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener&)
{
    using namespace player_trade_session;
    fixtureWaitClock.Pause();
    for(unsigned mode=0;mode<3;++mode){
        MonsterViewer a{"TradeFixtureA","tradeaccta",8141,9060,false,2};
        MonsterViewer b{"TradeFixtureB","tradeacctb",8142,9061,false,2};
        WorldFixtureLoad aLoad,bLoad;
        AppendWorldFixtureGeneral(aLoad,5470,60060,2);
        for(unsigned slot=0;slot<(mode?59u:60u);++slot)AppendWorldFixtureGeneral(bLoad,10000+slot,60061,1);
        if(!Enter(port,auth,database,a,b,aLoad,bLoad)||!Started(a,b,false))return false;
        if(mode==0){
            if(!a.Send(28,Offers({{5470,2}}))||a.Read()!=Frame(67,Bytes{20})||!GroundViewerQuiet(b)||
               !Confirm(a,b)||!Ended(a,b,1)||!SocketsQuiet(database))return false;
        }else{
            if(!Staged(a,b,{{5470,2}},{Item(5470,60060,2)}))return false;
            if(mode==1){
                for(unsigned choice=1;choice<=2;++choice){
                    std::uint32_t reward=0;
                    if(!b.Send(51,Id((15027u<<16)|choice))||!ReadNewMerchantItem(b,database,static_cast<std::uint16_t>(60061+choice),1,16,reward)||
                       !QuestPage(b,75000+choice))return false;
                }
                if(!Confirm(a,b)||a.Read()!=Removal(5470)||ReadFrame(database)!=OwnerWrite(5470,a.pid,0,60060,2)||
                   b.Read()!=Frame(7,Item(5470,60060,2))||ReadFrame(database)!=OwnerWrite(5470,0,b.pid,60060,2)||
                   !Ended(a,b,1)||!SocketsQuiet(database))return false;
            }else{
                if(!a.Send(51,Id((15027u<<16)|3u))||!ReadMerchantQuantity(a,database,5470,60060,1,-1,16)||!QuestPage(a,75003)||
                   !Confirm(a,b)||!Ended(a,b,2)||!SocketsQuiet(database))return false;
            }
        }
        if(!Logout(auth,database,a,b))return false;
    }
    return true;
}
