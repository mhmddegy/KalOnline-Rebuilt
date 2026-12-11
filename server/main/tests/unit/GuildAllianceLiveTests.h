#pragma once
#include <tuple>
namespace guild_alliance_live {
using party_exp_session::Id;
constexpr std::uint32_t expiry=2147483646u;
constexpr SceneAppearance appearance{0,4,7};
bool MatchesSelection(const mainsvrt::CharacterProfile& p,unsigned ordinal){
    if(ordinal>3)return false;const auto& t=p.guildTrailer;
    if(ordinal==0){const auto& g=t.snapshot;const auto& rows=g.alliance.guilds;return p.name=="OakOwner"&&p.guildId==8420&&t.id==8420&&t.hasSnapshot&&g.allianceId==8420&&g.alliance.expiration==static_cast<std::int32_t>(expiry)&&rows.size()==3&&
        rows[0].guildId==8420&&rows[0].guildName=="AllianceOak"&&rows[0].founderName=="OakOwner"&&rows[1].guildId==8421&&rows[1].guildName=="AllianceAsh"&&rows[1].founderName=="AshOwner"&&rows[2].guildId==8422&&rows[2].guildName=="AllianceElm"&&rows[2].founderName=="ElmOwner";}
    if(ordinal==1)return p.name=="AshOwner"&&p.guildId==8421&&t.id==8421&&t.hasSnapshot&&t.snapshot.allianceId==8420&&t.snapshot.alliance.guilds.empty();
    if(ordinal==2)return p.name=="OutsideOwner"&&!p.guildId&&!t.id&&!t.hasSnapshot;
    return p.name=="OakOwner"&&p.guildId==8420&&!t.id&&!t.hasSnapshot;
}
Bytes Info(const MonsterViewer& v,const char* guild){Bytes body{6};AppendNumber(body,v.pid);AppendText(body,guild);for(const auto title:{"Leader","Deputy","Cent","Ten","Member","Temp"})AppendText(body,title);body.push_back(1);AppendText(body,v.name);body.insert(body.end(),{1,v.level});return Frame(94,body);}
Bytes Alliance(){Bytes body{17};AppendNumber(body,expiry);body.push_back(3);
    for(const auto& row:{std::make_tuple(8420u,"AllianceOak","OakOwner"),std::make_tuple(8422u,"AllianceElm","ElmOwner"),std::make_tuple(8421u,"AllianceAsh","AshOwner")}){AppendNumber(body,std::get<0>(row));AppendText(body,std::get<1>(row));AppendText(body,std::get<2>(row));}return Frame(94,body);}
Bytes Chat(const char* name,const char* text){Bytes body;AppendText(body,name);AppendText(body,text);return Frame(60,body);}
bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* step){const auto actual=viewer.Read();if(actual!=expected){std::fprintf(stderr,"Alliance SQL %s %s actual:",viewer.name,step);for(auto b:actual)std::fprintf(stderr,"%02X",b);std::fprintf(stderr," expected:");for(auto b:expected)std::fprintf(stderr,"%02X",b);std::fputc('\n',stderr);}return CheckStep(actual==expected,step);}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& v,const char* guild){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(v.client,port,v.row))return false;v.requestRow=v.row;
    if(!v.Send(2,LoginCredentials(v.login,scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);v.sessionId=login.size()>=7?ReadNumber(login,3):0;if(!CheckStep(v.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(v.sessionId,1,v.uid)),"alliance Auth approval"))return false;}
    const auto gid=guild?v.pid:0u;auto roster=CharacterRecord(v.pid,v.name,0,2);roster.resize(roster.size()-14);roster.insert(roster.end(),{0,2});AppendNumber(roster,gid);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(v.pid);AppendNumber(select,gid);
    if(!CheckCharacterRoster(INVALID_SOCKET,v.client.value,v.row,v.sessionId,v.uid,roster,nullptr,scripted?expiration:0)||!v.Send(10,select))return false;
    if(guild&&(!Expect(v,Info(v,guild),"SQL guild info")||!Expect(v,guild_entry_live::Status(),"SQL guild status")||!Expect(v,Alliance(),"ordered SQL alliance descriptors")))return false;
    if(!CheckStep(v.Read()==Frame(4,Bytes{0})&&v.Read()==player_trade_live::Snapshot(),"alliance inventory and properties"))return false;
    const auto pos=v.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==v.x&&ReadNumber(pos,9)==v.y&&v.Read()==Frame(22,Bytes{0,0}),"alliance saved position");
}
bool Enter(MonsterViewer& v,bool guild){
    if(!v.Send(11,Bytes{1,0,0,0,0}))return false;const auto scene=v.Read();v.worldId=scene.size()>=7?ReadNumber(scene,3):0;
    auto expected=PlayerScene(v.worldId,v.name,appearance,v.x,0,0,true,1,0,v.y);
    if(guild){const auto offset=expected.size()-9;for(unsigned i=0;i<4;++i)expected[offset+i]=static_cast<std::uint8_t>(v.pid>>(8*i));expected[expected.size()-4]=123;}
    return CheckStep(v.worldId&&scene==expected&&v.Read()==Frame(28,Bytes{0}),"alliance exact world entry");
}
}
bool DriveLiveGuildAlliance(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& drained){
    namespace a=guild_alliance_live;fixtureWaitClock.Pause();MonsterViewer owner{"OakOwner","guildtrial0",8420,9340,false,2},ally{"AshOwner","guildtrial1",8421,9341,false,2},outside{"OutsideOwner","guildtrial3",8423,9343,false,2};
    owner.x=106560;ally.x=108576;outside.x=112672;for(auto v:{&owner,&ally,&outside}){v->y=7168;v->z=0;}
    if(!a::Load(port,auth,owner,"AllianceOak")||!a::Enter(owner,true)||!a::Load(port,auth,ally,"AllianceAsh")||!a::Load(port,auth,outside,nullptr)||!a::Enter(outside,false))return false;
    Bytes text;AppendText(text,"~hello alliance");if(!CheckStep(owner.Send(17,text)&&owner.Read()==a::Chat("OakOwner","~hello alliance")&&ally.Read()==a::Chat("OakOwner","~hello alliance")&&GroundViewerQuiet(outside),"allied chat reaches loaded-only member and excludes outside"))return false;
    if(!a::Enter(ally,true)||!player_trade_live::Logout(owner,auth))return false;
    MonsterViewer cached{"OakOwner","guildtrial0",8420,9340,false,2};cached.x=106560;cached.y=7168;cached.z=0;
    if(!a::Load(port,auth,cached,"AllianceOak")||!a::Enter(cached,true))return false;
    fixtureChatTick.fetch_add(1100);text.clear();AppendText(text,"~cached guild alliance");
    if(!CheckStep(cached.Send(17,text)&&cached.Read()==a::Chat("OakOwner","~cached guild alliance")&&ally.Read()==a::Chat("OakOwner","~cached guild alliance")&&GroundViewerQuiet(outside),"cached alliance chat reaches entered ally"))return false;
    return player_trade_live::Logout(cached,auth)&&player_trade_live::Logout(ally,auth)&&player_trade_live::Logout(outside,auth)&&drained()&&CheckStep(listener.WorldPopulation()==0,"alliance actors retired");
}
