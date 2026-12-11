#pragma once

namespace batch_storage_live {
using namespace batch_storage_session;
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& v,const WorldFixtureLoad& expected){
    if(!NegotiateClient(v.client,port,v.row))return false;
    v.requestRow=v.row;
    if(!CheckStep(v.Send(2,LoginCredentials(v.login,auth!=INVALID_SOCKET?"fixturepass":"secret")),"log in normal batch-storage account"))return false;
    if(auth!=INVALID_SOCKET){const auto login=ReadFrame(auth);v.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(v.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(v.sessionId,1,v.uid)),"authenticate exact batch-storage owner"))return false;}
    auto roster=CharacterRecord(v.pid,v.name,0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    auto selected=Id(v.pid);AppendNumber(selected,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,v.client.value,v.row,v.sessionId,v.uid,roster,nullptr,auth!=INVALID_SOCKET?expiration:0)||
       !CheckStep(v.Send(10,selected)&&v.Read()==Frame(4,expected.clientRows)&&v.Read()==player_trade_live::Snapshot(),"load exact stored-transfer inventory and full neutral properties"))return false;
    const auto position=v.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==v.x&&ReadNumber(position,9)==v.y&&v.Read()==Frame(22,Bytes{0,0}),"load exact map and bounded calendar before storage entry");
}
} // namespace batch_storage_live

bool DriveLiveBatchStorage(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishGearStored,const std::function<bool()>& finishGearReturned,
    const std::function<bool(std::uint32_t)>& finishMoney,
    const std::function<bool(std::uint32_t,std::uint32_t)>& finishQuantity,const std::function<bool()>& finishQuantityReload,const std::function<bool()>& finishFlags){
    using namespace batch_storage_session;
    fixtureWaitClock.Pause();std::array<unsigned,3> actors{};DynamicIds ids;
    MonsterViewer a{"BatchStoreA","bstoreaccta",8241,9160,false,2};a.x=57344;a.y=7168;a.z=0;
    if(!batch_storage_live::Load(port,auth,a,Load(0))||!Enter(INVALID_SOCKET,a,actors)||!GearIn(a,INVALID_SOCKET,actors[0])||!End(auth,INVALID_SOCKET,a)||!finishGearStored())return false;
    MonsterViewer returned{"BatchStoreA","bstoreaccta",8241,9160,false,2};returned.x=a.x;returned.y=a.y;returned.z=0;
    if(!batch_storage_live::Load(port,auth,returned,Load(0,1))||!Enter(INVALID_SOCKET,returned,actors)||!GearOut(returned,INVALID_SOCKET,actors[0])||!End(auth,INVALID_SOCKET,returned)||!finishGearReturned())return false;
    MonsterViewer money{"BatchMoney","bstoremoney",8243,9162,false,2};money.x=a.x;money.y=a.y;money.z=0;
    if(!batch_storage_live::Load(port,auth,money,Load(1))||!Enter(INVALID_SOCKET,money,actors)||!Money(money,INVALID_SOCKET,actors[0],ids)||!End(auth,INVALID_SOCKET,money)||!finishMoney(ids.money))return false;
    MonsterViewer quantity{"BatchStack","bstorestack",8244,9163,false,2};quantity.x=a.x;quantity.y=a.y;quantity.z=0;
    if(!batch_storage_live::Load(port,auth,quantity,Load(2))||!Enter(INVALID_SOCKET,quantity,actors)||!QuantityFlow(quantity,INVALID_SOCKET,actors[0],ids)||!End(auth,INVALID_SOCKET,quantity)||!finishQuantity(ids.stored,ids.carried))return false;
    MonsterViewer loaded{"BatchStack","bstorestack",8244,9163,false,2};loaded.x=a.x;loaded.y=a.y;loaded.z=0;
    if(!batch_storage_live::Load(port,auth,loaded,Load(2,1,ids))||!End(auth,INVALID_SOCKET,loaded,true)||!finishQuantityReload())return false;
    MonsterViewer flags{"BatchFlags","bstoreflags",8245,9164,false,2};flags.x=a.x;flags.y=a.y;flags.z=0;
    return batch_storage_live::Load(port,auth,flags,Load(4))&&Enter(INVALID_SOCKET,flags,actors)&&Flags(flags,INVALID_SOCKET,actors[0])&&End(auth,INVALID_SOCKET,flags)&&finishFlags()&&CheckStep(listener.WorldPopulation()==0,"leave no batch-storage actors registered after final flags case");
}
