#pragma once

namespace player_trade_live {
constexpr std::uint32_t firstUid=9060,secondUid=9061,firstPid=8141,secondPid=8142;
constexpr std::uint32_t firstX=18432,secondX=18464,y=7168;
constexpr std::uint32_t firstGeneral=5470,firstWallet=5471,secondGeneral=5472,secondWallet=5473;
constexpr std::uint16_t firstIndex=60060,secondIndex=60061;

Bytes Id(std::uint32_t value){Bytes body;AppendNumber(body,value);return body;}
Bytes Item(std::uint32_t iid,std::uint16_t index,std::uint32_t quantity){
    Bytes body=Id(iid);AppendNumber(body,index,2);body.push_back(0);AppendNumber(body,0);AppendNumber(body,quantity);return body;
}
Bytes Inventory(bool first,bool reloaded,std::uint32_t fresh){
    Bytes rows{static_cast<std::uint8_t>(first||!reloaded?2:3)};
    const auto add=[&](std::uint32_t iid,std::uint16_t index,std::uint32_t quantity){const auto item=Item(iid,index,quantity);rows.insert(rows.end(),item.begin(),item.end());};
    if(first){if(!reloaded)add(firstGeneral,firstIndex,2);add(firstWallet,31,reloaded?75:100);if(reloaded)add(fresh,secondIndex,2);}
    else{if(reloaded)add(firstGeneral,firstIndex,2);add(secondGeneral,secondIndex,reloaded?3:5);add(secondWallet,31,reloaded?65:40);}
    return Frame(4,rows);
}
Bytes Snapshot(){
    Bytes body{0,0,0};AppendNumber(body,0,2);body.insert(body.end(),{60,1,1,1,5});
    for(const auto value:{149,149,157,157,16,1,0})AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);for(const auto value:{21,33,0xfffc,0xfffd,0})AppendNumber(body,value,2);
    AppendNumber(body,0,2);body.insert(body.end(),9,0);return Frame(66,body);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool first,bool reloaded,std::uint32_t fresh){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(first?"tradeaccta":"tradeacctb",scripted?"fixturepass":"secret")),"log in owned trade participant"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve owned trade account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    Bytes request=Id(viewer.pid);AppendNumber(request,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,request)&&viewer.Read()==Inventory(first,reloaded,fresh)&&viewer.Read()==Snapshot(),"load exact owned trade inventory and neutral properties"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==viewer.x&&ReadNumber(position,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"load persisted trade map coordinates");
}
Bytes Scene(const MonsterViewer& viewer,std::uint32_t state){return PlayerScene(viewer.worldId,viewer.name,liveAppearance,viewer.x,0,state,false,1,0,viewer.y);}
bool Enter(MonsterViewer& viewer,MonsterViewer* peer){
    if(!CheckStep(viewer.Send(11,Bytes{1,0,0,0,0}),"enter ordinary trade participant")||
       !CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&liveAppearance,0,0,viewer.y))return false;
    if(peer&&!CheckStep(viewer.Read()==Scene(*peer,0x2000),"receive complete existing trade peer scene"))return false;
    return CheckStep(viewer.Read()==Frame(28,Bytes{0}),"complete trade world entry")&&(!peer||CheckStep(peer->Read()==Scene(viewer,0),"announce trade entrant before protection"));
}
bool Logout(MonsterViewer& viewer,SOCKET auth,MonsterViewer* peer=nullptr){
    if(!CheckStep(shutdown(viewer.client.value,SD_SEND)==0,"retire trade participant normally"))return false;
    if(peer&&!CheckStep(peer->Read()==Frame(55,Id(viewer.worldId)),"remove retired trade peer"))return false;
    return (auth==INVALID_SOCKET||CheckAuthLogout(auth,viewer.sessionId,"release trade account",viewer.uid))&&CheckStep(SocketEnded(viewer.client.value),"complete trade transport retirement");
}
Bytes Quantity(std::uint32_t iid,std::uint32_t value){Bytes body=Id(iid);AppendNumber(body,value);body.push_back(10);return Frame(9,body);}
bool Exchange(MonsterViewer& first,MonsterViewer& second,std::uint32_t& fresh){
    Bytes answer{1};AppendNumber(answer,first.worldId);Bytes openedFirst{1};AppendNumber(openedFirst,second.worldId);Bytes openedSecond{1};AppendNumber(openedSecond,first.worldId);
    if(!CheckStep(first.Send(34,Id(second.worldId))&&second.Read()==Frame(75,Id(first.worldId))&&second.Send(35,answer)&&
        first.Read()==Frame(77,openedFirst)&&second.Read()==Frame(77,openedSecond),"open ordinary requested two-player trade"))return false;
    Bytes firstOffer{2};AppendNumber(firstOffer,firstGeneral);AppendNumber(firstOffer,2);AppendNumber(firstOffer,firstWallet);AppendNumber(firstOffer,25);
    Bytes firstRows{2};const auto full=Item(firstGeneral,firstIndex,2),money=Item(firstWallet,31,25);firstRows.insert(firstRows.end(),full.begin(),full.end());firstRows.insert(firstRows.end(),money.begin(),money.end());
    Bytes secondOffer{1};AppendNumber(secondOffer,secondGeneral);AppendNumber(secondOffer,2);Bytes secondRows{1};const auto partial=Item(secondGeneral,secondIndex,2);secondRows.insert(secondRows.end(),partial.begin(),partial.end());
    Bytes removed=Id(firstGeneral);removed.push_back(10);
    if(!CheckStep(first.Send(28,firstOffer)&&second.Read()==Frame(79,firstRows)&&second.Send(28,secondOffer)&&first.Read()==Frame(79,secondRows),"stage exact counterpart-only General and Money rows")||
       !CheckStep(first.Send(62,{})&&second.Read()==Frame(67,Bytes{22}),"confirm first participant without early settlement")||
       !GroundViewerQuiet(first)||!GroundViewerQuiet(second)||
       !CheckStep(second.Send(62,{})&&first.Read()==Frame(67,Bytes{22})&&first.Read()==Frame(8,removed)&&
        second.Read()==Frame(7,full)&&first.Read()==Quantity(firstWallet,75)&&second.Read()==Quantity(secondWallet,65)&&second.Read()==Quantity(secondGeneral,3),"settle requester whole General and partial Money before answerer partial General"))return false;
    const auto inserted=first.Read();fresh=inserted.size()==18?ReadNumber(inserted,3):0;
    if(!CheckStep(fresh>5479&&inserted==Frame(7,Item(fresh,secondIndex,2)),"bind sole fresh split-General IID after retained whole IID transfer"))return false;
    return CheckStep(first.Read()==Frame(78,Bytes{1})&&second.Read()==Frame(78,Bytes{1}),"complete both trade participants after all inventory effects")&&GroundViewerQuiet(first)&&GroundViewerQuiet(second);
}
} // namespace player_trade_live

bool DriveLivePlayerTrade(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool(std::uint32_t)>& finishConnectedTrade,const std::function<bool()>& finishBeforeReload){
    MonsterViewer first{"TradeFixtureA","tradeaccta",player_trade_live::firstPid,player_trade_live::firstUid,false,2};first.x=player_trade_live::firstX;first.y=player_trade_live::y;first.z=0;
    MonsterViewer second{"TradeFixtureB","tradeacctb",player_trade_live::secondPid,player_trade_live::secondUid,false,2};second.x=player_trade_live::secondX;second.y=player_trade_live::y;second.z=0;
    std::uint32_t fresh=0;
    if(!player_trade_live::Load(port,auth,first,true,false,0)||!player_trade_live::Enter(first,nullptr)||
       !player_trade_live::Load(port,auth,second,false,false,0)||!player_trade_live::Enter(second,&first)||
       !player_trade_live::Exchange(first,second,fresh)||!finishConnectedTrade(fresh)||
       !player_trade_live::Logout(first,auth,&second)||!player_trade_live::Logout(second,auth)||!finishBeforeReload())return false;
    MonsterViewer reloadedFirst{"TradeFixtureA","tradeaccta",player_trade_live::firstPid,player_trade_live::firstUid,false,2};reloadedFirst.x=player_trade_live::firstX;reloadedFirst.y=player_trade_live::y;reloadedFirst.z=0;
    MonsterViewer reloadedSecond{"TradeFixtureB","tradeacctb",player_trade_live::secondPid,player_trade_live::secondUid,false,2};reloadedSecond.x=player_trade_live::secondX;reloadedSecond.y=player_trade_live::y;reloadedSecond.z=0;
    return player_trade_live::Load(port,auth,reloadedFirst,true,true,fresh)&&player_trade_live::Load(port,auth,reloadedSecond,false,true,fresh)&&
        player_trade_live::Logout(reloadedFirst,auth)&&player_trade_live::Logout(reloadedSecond,auth)&&CheckStep(listener.WorldPopulation()==0,"finish trade reload with no entered residents");
}
