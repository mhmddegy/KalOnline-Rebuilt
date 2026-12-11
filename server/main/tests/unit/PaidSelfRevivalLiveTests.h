#pragma once
namespace paid_self_revival_live {
using namespace paid_death_buff_live;
constexpr std::uint32_t readback=0x7fff3500u,foreignReadback=0x7fff3501u;
Bytes Inventory(bool finished,unsigned percent){Bytes body{1};AppendNumber(body,wallet);AppendNumber(body,percent==80?483:482,2);body.push_back(0);AppendNumber(body,0);AppendNumber(body,finished?1:2);return Frame(4,body);}
Bytes Snapshot(bool finished,unsigned percent){auto frame=paid_death_buff_live::Snapshot();
    const auto put16=[&](std::size_t offset,unsigned n){frame[offset]=static_cast<std::uint8_t>(n);frame[offset+1]=static_cast<std::uint8_t>(n>>8);};
    put16(13,finished?65:0);put16(17,finished?56:10);const auto exp=finished&&percent==80?17u:19u;for(unsigned i=0;i<8;++i)frame[28+i]=static_cast<std::uint8_t>(i?0:exp);
    return frame;
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,unsigned percent){
    const auto& p=profile.properties;if(profile.name!=(foreign?"ReviveForeign":"ReviveFixture")||p.level!=(foreign?2:6))return false;
    if(profile.guildId||p.experience!=(foreign?17u:percent==80?17u:19u)||p.currentHp!=(foreign?77u:65u)||p.currentMp!=(foreign?88u:56u)||p.x!=(foreign?x+32:x)||p.y!=y||!profile.stateMarkers.Empty()||profile.inventory.size()!=1)return false;
    const auto& item=profile.inventory[0];return item.id==(foreign?foreignItem:wallet)&&item.index==(foreign?31:percent==80?483:482)&&item.quantity==(foreign?19u:1u);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool finished,unsigned percent){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("respecacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"paid revival Auth approval"))return false;}
    auto roster=CharacterRecord(pid,"ReviveFixture",0,6);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto selection=Id(pid);AppendNumber(selection,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,selection)||
       !CheckStep(viewer.Read()==Inventory(finished,percent)&&viewer.Read()==Snapshot(finished,percent),"paid revival loaded inventory and properties"))return false;
    const auto pos=viewer.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==x&&ReadNumber(pos,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"paid revival position");
}
}
bool DriveLivePaidSelfRevival(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,unsigned percent,const std::function<bool()>& readback){
    namespace fixture=paid_self_revival_live;fixtureWaitClock.Pause();MonsterViewer viewer{"ReviveFixture","respecacct",fixture::pid,fixture::uid,false,6};viewer.x=fixture::x;viewer.y=fixture::y;viewer.z=0;
    const SceneAppearance appearance{0,4,7};if(!fixture::Load(port,auth,viewer,false,percent)||!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,2,viewer.y)||!CheckStep(viewer.Read()==Frame(28,Bytes{0}),"paid revival KO world entry"))return false;
    if(!viewer.Send(33,fixture::Id(fixture::wallet)))return false;
    if(percent==80){Bytes loss{25};AppendFixtureQword(loss,17);AppendFixtureQword(loss,static_cast<std::uint64_t>(-2));if(!CheckStep(viewer.Read()==Frame(69,loss),"80 percent revival EXP loss"))return false;}
    Bytes cleared=fixture::Id(viewer.worldId);AppendNumber(cleared,0);Bytes quantity=fixture::Id(fixture::wallet);AppendNumber(quantity,1);quantity.push_back(43);Bytes effect=fixture::Id(viewer.worldId);effect.push_back(4);
    if(!CheckStep(viewer.Read()==Frame(69,Bytes{7,65,0})&&viewer.Read()==Frame(69,Bytes{8,56,0})&&viewer.Read()==Frame(46,cleared)&&viewer.Read()==Frame(9,quantity)&&viewer.Read()==Frame(73,effect),"paid revival vitals, KO clear, reason43 and effect"))return false;
    if(!player_combat_live::Logout(viewer,auth)||!readback())return false;
    MonsterViewer cold{"ReviveFixture","respecacct",fixture::pid,fixture::uid,false,6};cold.x=fixture::x;cold.y=fixture::y;cold.z=0;
    return fixture::Load(port,auth,cold,true,percent)&&player_combat_live::Logout(cold,auth)&&CheckStep(listener.WorldPopulation()==0,"paid revival cold selection");
}
