#pragma once

// Disposable live-shaped country2 path for one configured paid epoch potion.
// Data25 is asynchronous; the caller must fence and re-read both owners before
// requesting the cold client selection.
namespace paid_epoch_potion_live {
using namespace paid_death_buff_live;
constexpr std::uint32_t readback=0x7fff6100u,foreignReadback=0x7fff6101u,fence=0x7fff6102u;
unsigned Index(unsigned type){return type==30?469u:type==31?473u:477u;}
unsigned Effect(unsigned type){return type==30?19u:type==31?20u:18u;}
std::uint32_t EpochNow(){FILETIME ft{};GetSystemTimeAsFileTime(&ft);ULARGE_INTEGER value{};value.LowPart=ft.dwLowDateTime;value.HighPart=ft.dwHighDateTime;
    return static_cast<std::uint32_t>((value.QuadPart-116444736000000000ULL)/10000000ULL);}
Bytes Inventory(bool finished,unsigned type){Bytes body{1};AppendNumber(body,wallet);AppendNumber(body,Index(type),2);body.push_back(0);AppendNumber(body,136);AppendNumber(body,finished?1:2);return Frame(4,body);}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,unsigned type){
    const auto& p=profile.properties;if(profile.name!=(foreign?"BuffForeign":"BuffFixture")||p.level!=(foreign?2:6)||profile.guildId||profile.inventory.size()!=1)return false;
    const auto& item=profile.inventory.front();if(item.id!=(foreign?foreignItem:wallet)||item.index!=(foreign?31u:Index(type))||item.quantity!=(foreign?19u:1u)||item.info!=(foreign?200u:136u))return false;
    if(foreign)return profile.stateMarkers.Empty();
    const auto* marker=profile.stateMarkers.Find(static_cast<mainsvrt::protocol::StateMarkerType>(type));const auto now=EpochNow();
    return marker&&profile.stateMarkers.Size()==1&&marker->EpochExpiry()>=now+86380u&&marker->EpochExpiry()<=now+86401u;
}
bool LoadedEffect(const Bytes& frame,unsigned type){const auto mask=1u<<(type-29);return frame.size()==16&&frame[2]==68&&frame[3]==74&&
    ReadNumber(frame,4)==mask&&!ReadNumber(frame,8)&&ReadNumber(frame,12)>=86380&&ReadNumber(frame,12)<=86400;}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool finished,unsigned type){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("respecacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve paid epoch account"))return false;}
    auto roster=CharacterRecord(pid,"BuffFixture",0,6);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    if(finished&&!CheckStep(LoadedEffect(viewer.Read(),type),"persisted paid epoch state loads with bounded remaining"))return false;
    if(!CheckStep(viewer.Read()==Inventory(finished,type)&&viewer.Read()==Snapshot(),"paid epoch inventory and full property snapshot"))return false;
    const auto pos=viewer.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==x&&ReadNumber(pos,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"paid epoch saved position");
}
}

bool DriveLivePaidEpochPotion(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,unsigned type,const std::function<bool()>& readback){
    namespace fixture=paid_epoch_potion_live;fixtureWaitClock.Pause();MonsterViewer viewer{"BuffFixture","respecacct",fixture::pid,fixture::uid,false,6};viewer.x=fixture::x;viewer.y=fixture::y;viewer.z=0;
    const SceneAppearance appearance{0,4,7};
    if(!fixture::Load(port,auth,viewer,false,type)||!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,viewer.y)||!CheckStep(viewer.Read()==Frame(28,Bytes{0}),"paid epoch normal world entry"))return false;
    if(!viewer.Send(33,fixture::Id(fixture::wallet))||!CheckStep(fixture::LoadedEffect(viewer.Read(),type),"fresh paid epoch notice and duration"))return false;
    auto quantity=fixture::Id(fixture::wallet);AppendNumber(quantity,1);quantity.push_back(43);auto effect=fixture::Id(viewer.worldId);effect.push_back(static_cast<std::uint8_t>(fixture::Effect(type)));
    if(!CheckStep(viewer.Read()==Frame(9,quantity)&&viewer.Read()==Frame(73,effect),"paid epoch reason43 debit and configured effect")||!readback()||!player_combat_live::Logout(viewer,auth)||!readback())return false;
    MonsterViewer cold{"BuffFixture","respecacct",fixture::pid,fixture::uid,false,6};cold.x=fixture::x;cold.y=fixture::y;cold.z=0;
    return fixture::Load(port,auth,cold,true,type)&&player_combat_live::Logout(cold,auth)&&CheckStep(listener.WorldPopulation()==0,"paid epoch persisted cold selection");
}
