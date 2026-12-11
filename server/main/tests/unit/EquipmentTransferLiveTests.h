#pragma once

namespace equipment_transfer_live {
using namespace equipment_transfer_session;

Bytes Inventory(bool owner,bool reload) {
    Bytes rows{static_cast<std::uint8_t>(owner?10:1)};
    if(owner)for(unsigned i=0;i<itemCount;++i){const auto row=Row(i);rows.insert(rows.end(),row.begin(),row.end());}
    auto money=Id(owner?5609:5610);AppendNumber(money,60099,2);money.push_back(0);AppendNumber(money,0);
    AppendNumber(money,owner?(reload?910:1000):100);rows.insert(rows.end(),money.begin(),money.end());
    return Frame(4,rows);
}

bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool owner,bool reload=false) {
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(owner?"equipown":"equipbuy",scripted?"fixturepass":"secret")),
        "log in the equipment-transfer account"))return false;
    if(scripted){
        const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),
            "authenticate the equipment-transfer account"))return false;
    }
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-8);
    roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    auto selected=Id(viewer.pid);AppendNumber(selected,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,selected)&&viewer.Read()==Inventory(owner,reload)&&viewer.Read()==player_trade_live::Snapshot(),
            "load complete weapon/armor/currency rows and neutral properties through Data selection"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==viewer.x&&
        ReadNumber(position,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"load the equipment arena and calendar position");
}

bool Enter(MonsterViewer& viewer,MonsterViewer* peer=nullptr) {
    return player_trade_live::Enter(viewer,peer);
}

bool Logout(MonsterViewer& viewer,SOCKET auth,MonsterViewer* peer=nullptr) {
    return player_trade_live::Logout(viewer,auth,peer);
}

} // namespace equipment_transfer_live

bool DriveLiveEquipmentTransfers(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishBeforeReload,const std::function<bool()>& finishFinalSaves) {
    namespace gear=equipment_transfer_live;
    fixtureWaitClock.Pause();
    MonsterViewer owner{"EquipOwner","equipown",8171,9090,false,2},buyer{"EquipBuyer","equipbuy",8172,9091,false,2};
    owner.x=31744;buyer.x=31776;owner.y=buyer.y=7168;owner.z=buyer.z=0;
    if(!gear::Load(port,auth,owner,true)||!gear::Enter(owner)||!gear::Load(port,auth,buyer,false)||!gear::Enter(buyer,&owner)||
       !player_trade_session::Started(owner,buyer)||!gear::Exchange(owner,buyer,INVALID_SOCKET)||
       !gear::Logout(owner,auth,&buyer)||!finishBeforeReload())return false;
    MonsterViewer returned{"EquipOwner","equipown",8171,9090,false,2};returned.x=owner.x;returned.y=owner.y;returned.z=0;
    return gear::Load(port,auth,returned,true,true)&&gear::Enter(returned,&buyer)&&
        CheckStep(returned.worldId!=owner.worldId,"select the actual persisted equipment after trade and purchase")&&
        gear::Use(returned,buyer,INVALID_SOCKET)&&gear::Logout(returned,auth,&buyer)&&gear::Logout(buyer,auth)&&
        CheckStep(listener.WorldPopulation()==0,"retire both equipment-transfer residents")&&finishFinalSaves();
}
