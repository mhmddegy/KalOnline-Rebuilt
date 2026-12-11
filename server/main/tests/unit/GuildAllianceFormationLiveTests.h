#pragma once
#include <ctime>
namespace guild_alliance_formation_live {
using party_exp_session::Id;
constexpr SceneAppearance appearance{0,4,7};
constexpr std::uint32_t persistedDetail=0x7fff3700u;
bool MatchesPersistedDetail(const mainsvrt::CharacterProfile& p){
    const auto& t=p.guildTrailer;const auto& g=t.snapshot;const auto& rows=g.alliance.guilds;
    return p.name=="ValeLeader"&&p.guildId==8420&&t.id==8420&&t.hasSnapshot&&g.allianceId==8420&&
        g.alliance.expiration>static_cast<std::int32_t>(std::time(nullptr))&&rows.size()==3&&rows[0].guildId==8420&&rows[1].guildId==8421&&rows[2].guildId==8422;
}
bool MatchesSelection(const mainsvrt::CharacterProfile& p,unsigned ordinal){
    constexpr const char* names[]={"ValeLeader","HoltLeader","RidgeLeader","ValeLeader"};constexpr std::uint32_t ids[]={8420,8421,8422,8420};
    if(ordinal>=4||p.name!=names[ordinal]||p.guildId!=ids[ordinal]||p.guildTrailer.id!=ids[ordinal]||!p.guildTrailer.hasSnapshot)return false;
    const auto& g=p.guildTrailer.snapshot;if(ordinal<3)return !g.allianceId&&g.alliance.guilds.empty();
    // A cold guild reload still suppresses alliance detail when its descriptor
    // remains in the separate process-wide alliance cache (D7 495DF0).
    return g.allianceId==8420&&g.alliance.guilds.empty();
}
bool Expect(MonsterViewer& v,const Bytes& expected,const char* step){const auto actual=v.Read();if(actual!=expected){std::fprintf(stderr,"Alliance formation %s %s actual:",v.name,step);for(auto b:actual)std::fprintf(stderr,"%02X",b);std::fprintf(stderr," expected:");for(auto b:expected)std::fprintf(stderr,"%02X",b);std::fputc('\n',stderr);}return CheckStep(actual==expected,step);}
Bytes Info(const MonsterViewer& v,const char* guild,bool head){Bytes b{6};AppendNumber(b,v.pid);AppendText(b,guild);for(const auto title:{"Leader","Deputy","Cent","Ten","Member","Temp"})AppendText(b,title);b.push_back(head?3:1);AppendText(b,v.name);b.insert(b.end(),{1,2});if(head){AppendText(b,"ValeOne");b.insert(b.end(),{6,0});AppendText(b,"ValeTwo");b.insert(b.end(),{6,0});}return Frame(94,b);}
Bytes Status(bool head){Bytes b{8,static_cast<std::uint8_t>(head?4:1)};for(const auto n:{head?4000000u:0u,head?16000000u:0u,0u,123u})AppendNumber(b,n);return Frame(94,b);}
Bytes Roster(std::uint32_t date,unsigned count){Bytes b{17};AppendNumber(b,date);b.push_back(static_cast<std::uint8_t>(count));
    AppendNumber(b,8420);AppendText(b,"GuildVale");AppendText(b,"ValeLeader");if(count==3){AppendNumber(b,8422);AppendText(b,"GuildRidge");AppendText(b,"RidgeLeader");}if(count>=2){AppendNumber(b,8421);AppendText(b,"GuildHolt");AppendText(b,"HoltLeader");}return Frame(94,b);}
Bytes Joined(std::uint32_t date,const char* guild,std::uint32_t pid,const char* name){Bytes b{0,65};AppendText(b,"GuildVale");AppendNumber(b,pid);AppendText(b,guild);AppendText(b,name);AppendNumber(b,date);return Frame(94,b);}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& v,const char* guild,bool head,bool formed,std::uint32_t date){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(v.client,port,v.row))return false;v.requestRow=v.row;
    if(!v.Send(2,LoginCredentials(v.login,scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);v.sessionId=login.size()>=7?ReadNumber(login,3):0;if(!CheckStep(v.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(v.sessionId,1,v.uid)),"formation Auth approval"))return false;}
    auto roster=CharacterRecord(v.pid,v.name,0,2);roster.resize(roster.size()-14);roster.insert(roster.end(),{0,2});AppendNumber(roster,v.pid);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(v.pid);AppendNumber(select,v.pid);
    if(!CheckCharacterRoster(INVALID_SOCKET,v.client.value,v.row,v.sessionId,v.uid,roster,nullptr,scripted?expiration:0)||!v.Send(10,select)||!Expect(v,Info(v,guild,head),"guild members")||!Expect(v,Status(head),"guild status"))return false;
    if(formed&&!Expect(v,Roster(date,3),"SQL cold reloaded alliance"))return false;
    auto snapshot=player_trade_live::Snapshot();if(head){snapshot[6]=0x90;snapshot[7]=1;}
    if(!Expect(v,Frame(4,Bytes{0}),"empty inventory")||!Expect(v,snapshot,"full player properties"))return false;
    const auto pos=v.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==v.x&&ReadNumber(pos,9)==v.y&&v.Read()==Frame(22,Bytes{0,0}),"formation saved position");
}
bool Enter(MonsterViewer& v,const char* guild,bool head){
    if(!v.Send(11,Bytes{1,0,0,0,0}))return false;const auto scene=v.Read();v.worldId=scene.size()>=7?ReadNumber(scene,3):0;
    auto expected=PlayerScene(v.worldId,v.name,appearance,v.x,0,0,true,1,0,v.y);
    if(head){const auto offset=expected.size()-11;Bytes names;AppendText(names,"Leader");AppendText(names,guild);expected.erase(expected.begin()+offset,expected.begin()+offset+2);expected.insert(expected.begin()+offset,names.begin(),names.end());mainsvrt::protocol::WriteU16(expected.data(),static_cast<std::uint16_t>(expected.size()));}
    const auto offset=expected.size()-9;for(unsigned i=0;i<4;++i)expected[offset+i]=static_cast<std::uint8_t>(v.pid>>(8*i));expected[expected.size()-4]=123;
    return CheckStep(v.worldId&&scene==expected&&v.Read()==Frame(28,Bytes{0}),"formation exact actor scene");
}
bool Proposal(MonsterViewer& source,MonsterViewer& target,const char* targetGuild,const char* command,std::uint32_t& date,bool first){
    const auto before=static_cast<std::uint32_t>(std::time(nullptr));Bytes payload;AppendText(payload,command);if(!source.Send(17,payload))return false;
    const auto offer=target.Read();if(offer.size()<4)return false;const auto actual=ReadNumber(offer,offer.size()-4);const auto after=static_cast<std::uint32_t>(std::time(nullptr));
    if(first){if(actual<before+86400||actual>after+86400)return CheckStep(false,"formation one-day expiry");date=actual;std::ofstream file("alliance-formation-date-bounds.txt",std::ios::trunc);file<<before<<'|'<<after<<'|'<<date<<'\n';file.close();if(!file)return false;}
    else if(actual!=date)return CheckStep(false,"formation append reuses expiry");
    Bytes expected{0,62};AppendNumber(expected,source.pid);AppendText(expected,"GuildVale");AppendNumber(expected,date);
    Bytes ack{0,63};AppendText(ack,targetGuild);return CheckStep(offer==Frame(94,expected)&&source.Read()==Frame(94,ack),"formation exact offer and acknowledgment");
}
}
bool DriveLiveGuildAllianceFormation(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& persistedAndExpire){
    namespace f=guild_alliance_formation_live;fixtureWaitClock.Pause();MonsterViewer first{"ValeLeader","guildtrial0",8420,9340,false,2},second{"HoltLeader","guildtrial1",8421,9341,false,2},third{"RidgeLeader","guildtrial2",8422,9342,false,2};
    first.x=106560;second.x=108576;third.x=110624;for(auto v:{&first,&second,&third}){v->y=7168;v->z=0;}
    if(!f::Load(port,auth,first,"GuildVale",true,false,0)||!f::Enter(first,"GuildVale",true)||!f::Load(port,auth,second,"GuildHolt",false,false,0)||!f::Enter(second,"GuildHolt",false)||!f::Load(port,auth,third,"GuildRidge",false,false,0)||!f::Enter(third,"GuildRidge",false))return false;
    std::uint32_t date=0;if(!f::Proposal(first,second,"GuildHolt","/allyfx GuildHolt 1",date,true))return false;
    Bytes answer{18};AppendNumber(answer,first.pid);AppendNumber(answer,date);answer.push_back(1);
    if(!second.Send(46,answer)||!f::Expect(first,f::Roster(date,1),"founding head roster")||!f::Expect(second,f::Roster(date,2),"founding target roster")||!f::Expect(first,f::Joined(date,"GuildHolt",second.pid,second.name),"founding join notice")||!f::Expect(second,f::Joined(date,"GuildHolt",second.pid,second.name),"target join notice"))return false;
    fixtureChatTick.fetch_add(1100);if(!f::Proposal(first,third,"GuildRidge","/allyfx GuildRidge 99",date,false)||!third.Send(46,answer)||!f::Expect(third,f::Roster(date,3),"expanded roster"))return false;
    for(auto v:{&first,&third,&second})if(!f::Expect(*v,f::Joined(date,"GuildRidge",third.pid,third.name),"expanded join notice"))return false;
    Bytes chat;AppendText(chat,"~new alliance");if(!third.Send(17,chat))return false;const auto message=guild_alliance_live::Chat("RidgeLeader","~new alliance");
    for(auto v:{&first,&second,&third})if(!f::Expect(*v,message,"formed alliance chat"))return false;
    if(!player_trade_live::Logout(third,auth)||!player_trade_live::Logout(second,auth)||!player_trade_live::Logout(first,auth)||!persistedAndExpire())return false;
    MonsterViewer cold{"ValeLeader","guildtrial0",8420,9340,false,2};cold.x=106560;cold.y=7168;cold.z=0;
    return f::Load(port,auth,cold,"GuildVale",true,true,date)&&player_trade_live::Logout(cold,auth)&&CheckStep(listener.WorldPopulation()==0,"alliance formation SQL cold reload");
}
