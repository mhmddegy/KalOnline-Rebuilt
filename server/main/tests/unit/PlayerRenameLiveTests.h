#pragma once
#include <ctime>

// Dedicated SQL-backed rename lane. The caller observes the actual Data1
// profile until Data25 and item depletion have committed before reselecting.
namespace player_rename_live {
constexpr std::uint32_t uid=9480,pid=8643,foreignUid=9481,foreignPid=8644;
constexpr std::uint32_t itemId=981050,foreignItemId=981051,x=19456,y=7168;
constexpr std::uint32_t ownReadback=0x7fff2c00u,otherReadback=0x7fff2c01u,fence=0x7fff2c02u;
using player_combat_live::Id;
Bytes Inventory(bool finished){
    Bytes row{1};AppendNumber(row,itemId);AppendNumber(row,639,2);row.push_back(0);
    AppendNumber(row,136);AppendNumber(row,finished?1:2);return Frame(4,row);
}
std::string Definitions(){return "(item (name 2) (index 639) (class general etc) (plural 1) (country 1))\n";}
bool Cooldown(const Bytes& packet){
    return packet.size()==16&&packet[2]==68&&packet[3]==74&&
        ReadNumber(packet,4)==0x800000u&&ReadNumber(packet,8)==0&&
        ReadNumber(packet,12)>=1814300u&&ReadNumber(packet,12)<=1814400u;
}
bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* stage){
    const auto actual=viewer.Read();
    if(actual!=expected){
        std::fprintf(stderr,"Rename %s expected:",stage);for(const auto b:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(b));
        std::fputs(" actual:",stderr);for(const auto b:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(b));std::fputc('\n',stderr);
    }
    return CheckStep(actual==expected,stage);
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign){
    const auto& p=profile.properties;
    if(profile.name!=(foreign?"RenameForeign":"RenameNew")||profile.characterClass||profile.face!=(foreign?6:4)||
       profile.hair!=(foreign?8:7)||profile.revivalId||profile.guildId||profile.guildAssociated||
       profile.guildTrailer.id||profile.guildTrailer.hasSnapshot||p.level!=2||p.specialty||p.contribution||
       p.combatRole!=(foreign?255:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||
       p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       p.currentHp!=(foreign?77u:149u)||p.currentMp!=(foreign?88u:157u)||p.propertyPoints||
       p.skillPoints!=(foreign?5:0)||p.killed||p.map||p.x!=(foreign?x+32:x)||p.y!=y||p.z||
       profile.inventory.size()!=1||!profile.skills.empty()||!profile.storage.empty()||
       !profile.questFlags.empty()||!profile.questProgress.empty())return false;
    const auto& item=profile.inventory.front();
    if(item.id!=(foreign?foreignItemId:itemId)||item.index!=639||item.quantity!=(foreign?19u:1u)||
       item.info!=(foreign?200u:136u)||item.prefix!=(foreign?7:0)||!item.stackable)return false;
    if(foreign)return profile.stateMarkers.Empty();
    const auto* marker=profile.stateMarkers.Find(mainsvrt::protocol::StateMarkerType::PlayerRenameCooldown);
    const auto now=static_cast<std::uint32_t>(_time32(nullptr));
    return marker&&profile.stateMarkers.Size()==1&&marker->EpochExpiry()>=now+1814300u&&marker->EpochExpiry()<=now+1814400u;
}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("respecacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve rename account"))return false;}
    auto roster=CharacterRecord(pid,finished?"RenameNew":"RenameOld",0,2);roster.resize(roster.size()-8);
    roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    if(finished&&!CheckStep(Cooldown(viewer.Read()),"loaded rename marker and bounded remaining epoch"))return false;
    if(!CheckStep(viewer.Read()==Inventory(finished)&&viewer.Read()==player_trade_live::Snapshot(),"rename scroll and neutral property snapshot"))return false;
    const auto position=viewer.Read();return CheckStep(position.size()==13&&position[2]==27&&ReadNumber(position,5)==x&&
        ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"rename persisted position");
}
} // namespace player_rename_live

bool DriveLivePlayerRename(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
                           const std::function<bool()>& finishBeforeReload){
    namespace rename=player_rename_live;
    MonsterViewer viewer{"RenameOld","respecacct",rename::pid,rename::uid,false,2};viewer.x=rename::x;viewer.y=rename::y;
    if(!rename::LoadViewer(port,auth,viewer,false))return false;
    const SceneAppearance appearance{0,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,rename::y)||
       !CheckStep(viewer.Read()==Frame(28,Bytes{0}),"rename ordinary world entry"))return false;
    Bytes name;AppendText(name,"RenameNew");
    if(!viewer.Send(96,name)||!CheckStep(rename::Cooldown(viewer.Read()),"fresh rename cooldown"))return false;
    auto quantity=rename::Id(rename::itemId);AppendNumber(quantity,1);quantity.push_back(9);
    Bytes notice{100,3};AppendText(notice,"RenameNew");
    if(!rename::Expect(viewer,Frame(9,quantity),"reason9 scroll debit")||
       !rename::Expect(viewer,Frame(68,notice),"rename success notice"))return false;
    viewer.name="RenameNew";
    if(!player_combat_live::Logout(viewer,auth)||!finishBeforeReload())return false;
    MonsterViewer reloaded{"RenameNew","respecacct",rename::pid,rename::uid,false,2};reloaded.x=rename::x;reloaded.y=rename::y;
    return rename::LoadViewer(port,auth,reloaded,true)&&player_combat_live::Logout(reloaded,auth)&&
        CheckStep(listener.WorldPopulation()==0,"rename cold selection and retirement");
}
