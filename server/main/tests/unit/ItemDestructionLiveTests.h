#pragma once

namespace item_destruction_live {
using namespace item_destruction_session;
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool peer=false,bool reload=false) {
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(peer?"trashpeer":"trashown",scripted?"fixturepass":"secret")),"log in owned destruction account"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve owned destruction account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    auto selected=Id(viewer.pid);AppendNumber(selected,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,selected)&&viewer.Read()==Frame(4,item_destruction_session::Load(peer,reload).clientRows)&&
                  viewer.Read()==player_trade_live::Snapshot(),"load exact owned destruction rows and neutral properties through Data"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==viewer.x&&
        ReadNumber(position,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"load bounded calendar and distant destruction arena");
}
} // namespace item_destruction_live

bool DriveLiveItemDestruction(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishBeforeReload,const std::function<bool()>& finishFinalSaves) {
    namespace trash=item_destruction_live;
    fixtureWaitClock.Pause();const auto before=listener.CurrencyChange();
    MonsterViewer a{"TrashOwner","trashown",8201,9120,false,2},b{"TrashPeer","trashpeer",8202,9121,false,2};
    a.x=40960;b.x=40992;a.y=b.y=7168;a.z=b.z=0;
    if(!trash::Load(port,auth,a)||!a.Send(63,trash::Id(5800))||!player_trade_live::Enter(a,nullptr)||
       !trash::Load(port,auth,b,true)||!player_trade_live::Enter(b,&a)||!trash::Begin(a,b,INVALID_SOCKET)||
       !player_trade_live::Logout(a,auth,&b)||!finishBeforeReload())return false;
    MonsterViewer returned{"TrashOwner","trashown",8201,9120,false,2};returned.x=a.x;returned.y=a.y;returned.z=0;
    return trash::Load(port,auth,returned,false,true)&&player_trade_live::Enter(returned,&b)&&
        CheckStep(returned.worldId!=a.worldId,"ordinary Auth selection reload restores surviving wallet ownership")&&
        trash::Finish(returned,b,INVALID_SOCKET)&&
        CheckStep(listener.CurrencyChange()==static_cast<std::int32_t>(static_cast<std::uint32_t>(before)-1000u),"owned Money deletion changes process currency by exactly minus1000")&&
        player_trade_live::Logout(returned,auth,&b)&&player_trade_live::Logout(b,auth)&&
        CheckStep(listener.WorldPopulation()==0,"retire both destruction residents without extra mutations")&&finishFinalSaves();
}
