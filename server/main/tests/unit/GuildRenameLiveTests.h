#pragma once
#include <ctime>

namespace guild_rename_live {
constexpr std::uint32_t itemId=981070,ownReadback=0x7fff2e00u,otherReadback=0x7fff2e01u,fence=0x7fff2e02u;
using namespace guild_entry_live;
Bytes Inventory(bool finished){Bytes body{1};AppendNumber(body,itemId);AppendNumber(body,640,2);body.push_back(0);
    AppendNumber(body,136);AppendNumber(body,finished?1:2);return Frame(4,body);}
Bytes GuildInfo(bool finished){Bytes body{6};AppendNumber(body,pid);AppendText(body,finished?"GuildRenamed":"FixtureGuild");
    for(const auto title:{"Leader","Deputy","Cent","Ten","Member","Temp"})AppendText(body,title);
    body.push_back(1);AppendText(body,"GuildEntryA");body.insert(body.end(),{1,2});return Frame(94,body);}
bool Cooldown(const Bytes& packet){return packet.size()==16&&packet[2]==68&&packet[3]==74&&
    ReadNumber(packet,4)==0x01000000u&&!ReadNumber(packet,8)&&ReadNumber(packet,12)>=1814300u&&ReadNumber(packet,12)<=1814400u;}
bool MatchesProfile(const mainsvrt::CharacterProfile& profile,bool finished,bool snapshot){
    auto base=profile;base.guildTrailer={};base.inventory.clear();
    const auto* marker=profile.stateMarkers.Find(mainsvrt::protocol::StateMarkerType::GuildRenameCooldown);
    const auto now=static_cast<std::uint32_t>(_time32(nullptr));
    if(finished){if(!marker||profile.stateMarkers.Size()!=1||marker->EpochExpiry()<now+1814300u||marker->EpochExpiry()>now+1814400u)return false;
        base.stateMarkers.Remove(mainsvrt::protocol::StateMarkerType::GuildRenameCooldown);}
    else if(!profile.stateMarkers.Empty())return false;
    if(!MatchesReadback(base,false)||profile.inventory.size()!=1)return false;
    const auto& item=profile.inventory.front();if(item.id!=itemId||item.index!=640||item.quantity!=(finished?1u:2u)||
        item.info!=136||item.prefix||!item.stackable)return false;
    if(!snapshot)return !profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot;
    const auto& trailer=profile.guildTrailer;const auto& g=trailer.snapshot;
    return trailer.id==pid&&trailer.hasSnapshot&&g.id==pid&&g.name==(finished?"GuildRenamed":"FixtureGuild")&&g.date==123&&!g.experience&&
        g.todayMessage.empty()&&!g.allianceId&&g.permissions==initialPermissions&&g.members.size()==1&&
        g.titles==std::array<std::string,6>{{"Leader","Deputy","Cent","Ten","Member","Temp"}}&&g.members[0].playerId==pid&&g.members[0].name=="GuildEntryA";
}
bool Expect(MonsterViewer& owner,const Bytes& expected,const char* stage){const auto actual=owner.Read();
    if(actual!=expected){std::fprintf(stderr,"Guild rename %s expected:",stage);for(auto b:expected)std::fprintf(stderr,"%02X",unsigned(b));
        std::fputs(" actual:",stderr);for(auto b:actual)std::fprintf(stderr,"%02X",unsigned(b));std::fputc('\n',stderr);}
    return CheckStep(actual==expected,stage);}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& owner,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(owner.client,port,owner.row))return false;owner.requestRow=owner.row;
    if(!owner.Send(2,LoginCredentials("guildentrya",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(owner.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)),"approve guild rename owner"))return false;}
    auto roster=CharacterRecord(pid,"GuildEntryA",0,2);roster.resize(roster.size()-14);roster.insert(roster.end(),{0,2});AppendNumber(roster,pid);
    roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto selection=Id(pid);AppendNumber(selection,pid);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scripted?expiration:0)||!owner.Send(10,selection))return false;
    if(finished&&!CheckStep(Cooldown(owner.Read()),"loaded guild rename cooldown98"))return false;
    if(!Expect(owner,GuildInfo(finished),"guild info")||!Expect(owner,Status(),"guild status")||
       !Expect(owner,Inventory(finished),"rename scroll inventory")||!Expect(owner,player_trade_live::Snapshot(),"neutral properties"))return false;
    const auto position=owner.Read();return CheckStep(position.size()==13&&position[2]==27&&ReadNumber(position,5)==x&&
        ReadNumber(position,9)==y&&owner.Read()==Frame(22,Bytes{0,0}),"guild rename location");
}
} // namespace guild_rename_live

bool DriveLiveGuildRename(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& finishBeforeReload){
    namespace gr=guild_rename_live;fixtureWaitClock.Pause();
    MonsterViewer owner{"GuildEntryA","guildentrya",gr::pid,gr::uid,false,2};owner.x=gr::x;owner.y=gr::y;owner.z=0;
    if(!gr::Load(port,auth,owner,false)||!gr::Enter(owner))return false;
    Bytes requested;AppendText(requested,"GuildRenamed");
    if(!owner.Send(95,requested)||!CheckStep(gr::Cooldown(owner.Read()),"fresh guild rename cooldown98"))return false;
    auto quantity=gr::Id(gr::itemId);AppendNumber(quantity,1);quantity.push_back(9);
    Bytes changed{100,8};AppendText(changed,"GuildRenamed");Bytes success{100,7};AppendText(success,"GuildRenamed");
    if(!gr::Expect(owner,Frame(9,quantity),"reason9 item debit")||!gr::Expect(owner,Frame(68,changed),"guild cache change")||
       !gr::Expect(owner,Frame(68,success),"private success"))return false;
    if(!player_trade_live::Logout(owner,auth)||!finishBeforeReload())return false;
    MonsterViewer reloaded{"GuildEntryA","guildentrya",gr::pid,gr::uid,false,2};reloaded.x=gr::x;reloaded.y=gr::y;reloaded.z=0;
    return gr::Load(port,auth,reloaded,true)&&player_trade_live::Logout(reloaded,auth)&&
        CheckStep(listener.WorldPopulation()==0,"guild rename persisted cold selection");
}
