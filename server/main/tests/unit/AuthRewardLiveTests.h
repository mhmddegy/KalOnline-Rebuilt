#pragma once

// A paid country-2 stack is seeded by the disposable SQL fixture. The relay
// sends Auth14 only after normal selection and checks the exact Auth15/17.
namespace auth_reward_live {
using namespace paid_death_buff_live;
constexpr std::uint32_t ownReadback=0x7fff6300u, otherReadback=0x7fff6301u, fence=0x7fff6302u;
Bytes Inventory(unsigned quantity) {
    Bytes body{1}; AppendNumber(body,wallet); AppendNumber(body,469,2); body.push_back(0);
    AppendNumber(body,128); AppendNumber(body,quantity); return Frame(4,body);
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign) {
    if(profile.name!=(foreign?"BuffForeign":"BuffFixture") || profile.inventory.size()!=1 || !profile.stateMarkers.Empty())return false;
    const auto& item=profile.inventory.front();
    return item.id==(foreign?foreignItem:wallet) && item.index==(foreign?31u:469u) &&
        item.quantity==(foreign?19u:3u) && item.info==(foreign?200u:128u) && item.version==(foreign?222u:197u);
}
bool Load(std::uint16_t port,MonsterViewer& viewer,unsigned quantity) {
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("respecacct","secret")))return false;
    auto roster=CharacterRecord(pid,"BuffFixture",0,6); roster.resize(roster.size()-8);
    roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(pid); AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,0) ||
       !viewer.Send(10,select) || !CheckStep(viewer.Read()==Inventory(quantity) && viewer.Read()==Snapshot(),"reward inventory and properties"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"reward saved position");
}
bool WaitCount(const std::function<std::size_t()>& count,std::size_t expected) {
    const auto deadline=GetTickCount64()+ioTimeout;
    do { if(count()==expected)return true; Sleep(10); } while(GetTickCount64()<deadline);
    return false;
}
bool Drive(std::uint16_t port,AuthRewardProxy& proxy,mainsvrt::CClientListener& listener,const std::function<bool()>& readback) {
    fixtureWaitClock.Pause(); MonsterViewer viewer{"BuffFixture","respecacct",pid,uid,false,6}; viewer.x=x;viewer.y=y;viewer.z=0;
    const SceneAppearance appearance{0,4,7};
    if(!Load(port,viewer,2)||!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,x,&appearance,0,0,y)||
       !CheckStep(viewer.Read()==Frame(28,Bytes{0}),"reward normal entry"))return false;
    Bytes query;AppendNumber(query,uid);AppendNumber(query,pid);
    const auto queryFrame=Frame(15,query);
    const auto countQuery=[&]{const auto frames=proxy.Queries();return static_cast<std::size_t>(std::count(frames.begin(),frames.end(),queryFrame));};
    if(!CheckStep(WaitCount(countQuery,1),"exact Auth15 reward query"))return false;
    Bytes delivery;AppendNumber(delivery,pid);AppendNumber(delivery,0);AppendNumber(delivery,5);AppendNumber(delivery,650);
    if(!CheckStep(proxy.Inject(Frame(14,delivery)),"inject scripted Auth14"))return false;
    auto quantity=Id(wallet);AppendNumber(quantity,3);quantity.push_back(3);
    const auto rewardFrame=viewer.Read();
    if(rewardFrame!=Frame(9,quantity)) {
        std::fprintf(stderr,"Auth14 reward frame (%zu bytes):",rewardFrame.size());
        for(const auto byte:rewardFrame)std::fprintf(stderr," %02x",static_cast<unsigned>(byte));
        std::fprintf(stderr,"\n");
        return CheckStep(false,"Auth14 reason3 paid stack merge");
    }
    Bytes acknowledgement;AppendNumber(acknowledgement,uid);AppendNumber(acknowledgement,4);AppendNumber(acknowledgement,650);AppendNumber(acknowledgement,469);
    const auto acknowledgementFrame=Frame(17,acknowledgement);
    const auto countAck=[&]{const auto frames=proxy.Acknowledgements();return static_cast<std::size_t>(std::count(frames.begin(),frames.end(),acknowledgementFrame));};
    if(!CheckStep(WaitCount(countAck,1),"exact Auth17 acknowledgement") || !readback() || !player_combat_live::Logout(viewer,INVALID_SOCKET) || !readback())return false;
    MonsterViewer cold{"BuffFixture","respecacct",pid,uid,false,6}; cold.x=x;cold.y=y;cold.z=0;
    return Load(port,cold,3)&&WaitCount(countQuery,2)&&countAck()==1&&!proxy.Failed()&&player_combat_live::Logout(cold,INVALID_SOCKET)&&
        CheckStep(listener.WorldPopulation()==0,"reward cold reload and logout");
}
}
