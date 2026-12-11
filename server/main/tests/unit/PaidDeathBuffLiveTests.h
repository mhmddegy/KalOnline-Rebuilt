#pragma once

// Independent Data25 workers must be observed before retirement and again
// before reselecting; a Data1 queue fence alone cannot order those writes.
namespace paid_death_buff_live {
constexpr std::uint32_t uid=9480,pid=8645,foreignUid=9481,foreignPid=8646;
constexpr std::uint32_t wallet=981060,foreignItem=981061,x=19456,y=7168;
constexpr std::uint32_t ownReadback=0x7fff2d00u,otherReadback=0x7fff2d01u,fence=0x7fff2d02u;
using player_combat_live::Id;
Bytes Inventory(bool finished){Bytes body{1};AppendNumber(body,wallet);AppendNumber(body,31,2);body.push_back(0);
    AppendNumber(body,136);AppendNumber(body,finished?694:1000);return Frame(4,body);}
Bytes Snapshot(){Bytes body{0,0,0,0,0,60,1,1,1,5};for(const auto n:{219,219,189,189,16,1,0})AppendNumber(body,n,2);
    body.push_back(0);body.insert(body.end(),8,0);for(const auto n:{24,37,0xfffc,0xfffd,0,0})AppendNumber(body,n,2);body.insert(body.end(),9,0);return Frame(66,body);}
Bytes Effect(std::uint64_t mask,std::uint32_t remaining){Bytes body{74};AppendFixtureQword(body,mask);AppendNumber(body,remaining);return Frame(68,body);}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign){
    const auto& p=profile.properties;
    if(profile.name!=(foreign?"BuffForeign":"BuffFixture")||profile.characterClass||profile.face!=(foreign?6:4)||profile.hair!=(foreign?8:7)||
       profile.guildId||profile.guildAssociated||profile.guildTrailer.id||profile.guildTrailer.hasSnapshot||p.level!=(foreign?2:6)||p.specialty||
       p.contribution||p.combatRole!=(foreign?255:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||
       p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||p.currentHp!=(foreign?77u:219u)||p.currentMp!=(foreign?88u:189u)||
       p.propertyPoints||p.skillPoints!=(foreign?5:0)||p.killed||p.map||p.x!=(foreign?x+32:x)||p.y!=y||p.z||
       profile.inventory.size()!=1||!profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty())return false;
    const auto& item=profile.inventory.front();
    if(item.id!=(foreign?foreignItem:wallet)||item.index!=31||item.quantity!=(foreign?19u:694u)||
       item.info!=(foreign?200u:136u)||item.prefix!=(foreign?7:0)||!item.stackable)return false;
    if(foreign)return profile.stateMarkers.Empty();
    const auto* first=profile.stateMarkers.Find(mainsvrt::protocol::StateMarkerType::DeathExperienceProtection);
    const auto* second=profile.stateMarkers.Find(mainsvrt::protocol::StateMarkerType::DeathCountProtection);
    return first&&second&&profile.stateMarkers.Size()==2&&first->remainingSeconds>=3590&&first->remainingSeconds<=3600&&
        second->remainingSeconds>=3590&&second->remainingSeconds<=3600;
}
bool LoadedEffect(const Bytes& frame,std::uint32_t mask){return frame.size()==16&&frame[2]==68&&frame[3]==74&&
    ReadNumber(frame,4)==mask&&!ReadNumber(frame,8)&&ReadNumber(frame,12)>=3590&&ReadNumber(frame,12)<=3600;}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("respecacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve paid buff account"))return false;}
    auto roster=CharacterRecord(pid,"BuffFixture",0,6);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    if(finished){const auto a=viewer.Read(),b=viewer.Read();if(!CheckStep((LoadedEffect(a,0x80)&&LoadedEffect(b,0x100))||
        (LoadedEffect(a,0x100)&&LoadedEffect(b,0x80)),"both persisted paid buff states load"))return false;}
    if(!CheckStep(viewer.Read()==Inventory(finished)&&viewer.Read()==Snapshot(),"paid buff wallet and full property snapshot"))return false;
    const auto position=viewer.Read();return CheckStep(position.size()==13&&position[2]==27&&ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"paid buff saved position");
}
} // namespace paid_death_buff_live

bool DriveLivePaidDeathBuff(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& readback){
    namespace buff=paid_death_buff_live;fixtureWaitClock.Pause();
    MonsterViewer viewer{"BuffFixture","respecacct",buff::pid,buff::uid,false,6};viewer.x=buff::x;viewer.y=buff::y;viewer.z=0;
    if(!buff::LoadViewer(port,auth,viewer,false))return false;const SceneAppearance appearance{0,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,buff::y)||
       !CheckStep(viewer.Read()==Frame(28,Bytes{0}),"paid buff ordinary entry"))return false;
    for(const auto selection:{0u,1u}){
        const auto quantity=selection?694u:802u;auto debit=buff::Id(buff::wallet);AppendNumber(debit,quantity);debit.push_back(39);
        if(!CheckStep(viewer.Send(83,Bytes{static_cast<std::uint8_t>(selection),1})&&viewer.Read()==Frame(9,debit)&&
            viewer.Read()==buff::Effect(selection?0x100:0x80,3600),"paid buff reason39 debit and fresh state"))return false;
    }
    if(!readback()||!player_combat_live::Logout(viewer,auth)||!readback())return false;
    MonsterViewer reloaded{"BuffFixture","respecacct",buff::pid,buff::uid,false,6};reloaded.x=buff::x;reloaded.y=buff::y;reloaded.z=0;
    return buff::LoadViewer(port,auth,reloaded,true)&&player_combat_live::Logout(reloaded,auth)&&
        CheckStep(listener.WorldPopulation()==0,"paid buff persisted cold selection");
}
