#pragma once
#include <ctime>
namespace appearance_event_live {
constexpr std::uint32_t uid=9480,pid=8651,foreignUid=9481,foreignPid=8652,x=19456,y=7168;
constexpr std::uint32_t ownReadback=0x7fff3100u,otherReadback=0x7fff3101u,fence=0x7fff3102u;
using player_combat_live::Id;
bool Cooldown(const Bytes& frame){return frame.size()==16&&frame[2]==68&&frame[3]==74&&ReadNumber(frame,4)==0x10000000u&&
    !ReadNumber(frame,8)&&ReadNumber(frame,12)>=1814300u&&ReadNumber(frame,12)<=1814400u;}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign){
    const auto& p=profile.properties;if(profile.name!=(foreign?"FaceForeign":"FaceFixture")||profile.characterClass||profile.face!=(foreign?8:6)||profile.hair!=(foreign?5:9)||
        profile.revivalId||profile.guildId||profile.guildAssociated||profile.guildTrailer.id||profile.guildTrailer.hasSnapshot||p.level!=2||p.specialty||p.contribution||
        p.combatRole!=(foreign?255:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
        p.currentHp!=(foreign?77u:149u)||p.currentMp!=(foreign?88u:157u)||p.propertyPoints||p.skillPoints!=(foreign?5:0)||p.killed||p.map||
        p.x!=(foreign?x+32:x)||p.y!=y||p.z||!profile.inventory.empty()||!profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty())return false;
    if(foreign)return profile.stateMarkers.Empty();
    const auto* marker=profile.stateMarkers.Find(mainsvrt::protocol::StateMarkerType::AppearanceCooldown);const auto now=static_cast<std::uint32_t>(_time32(nullptr));
    return marker&&profile.stateMarkers.Size()==1&&marker->EpochExpiry()>=now+1814300u&&marker->EpochExpiry()<=now+1814400u;
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("respecacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve appearance account"))return false;}
    auto roster=CharacterRecord(pid,"FaceFixture",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,static_cast<std::uint8_t>(finished?6:4),static_cast<std::uint8_t>(finished?9:7),0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    if(finished&&!CheckStep(Cooldown(viewer.Read()),"loaded appearance cooldown102"))return false;
    if(!CheckStep(viewer.Read()==Frame(4,Bytes{0})&&viewer.Read()==player_trade_live::Snapshot(),"appearance empty inventory and full properties"))return false;
    const auto pos=viewer.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==x&&ReadNumber(pos,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"appearance saved position");
}
} // namespace appearance_event_live
bool DriveLiveAppearanceEvent(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& readback){
    namespace appearance=appearance_event_live;fixtureWaitClock.Pause();MonsterViewer viewer{"FaceFixture","respecacct",appearance::pid,appearance::uid,false,2};viewer.x=appearance::x;viewer.y=appearance::y;viewer.z=0;
    if(!appearance::Load(port,auth,viewer,false))return false;const SceneAppearance initial{0,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&initial,0,0,appearance::y)||
       !CheckStep(viewer.Read()==Frame(28,Bytes{0}),"appearance ordinary entry")||!viewer.Send(68,Bytes{4,6,9})||!CheckStep(appearance::Cooldown(viewer.Read()),"fresh appearance cooldown"))return false;
    auto update=appearance::Id(viewer.worldId);update.insert(update.end(),{6,9});
    if(!CheckStep(viewer.Read()==Frame(23,update)&&viewer.Send(68,Bytes{4,1,2})&&viewer.Read()==Frame(67,Bytes{102}),"appearance sight change and cooldown denial")||
       !readback()||!player_combat_live::Logout(viewer,auth)||!readback())return false;
    MonsterViewer reload{"FaceFixture","respecacct",appearance::pid,appearance::uid,false,2};reload.x=appearance::x;reload.y=appearance::y;reload.z=0;
    return appearance::Load(port,auth,reload,true)&&player_combat_live::Logout(reload,auth)&&CheckStep(listener.WorldPopulation()==0,"appearance persisted cold selection");
}
