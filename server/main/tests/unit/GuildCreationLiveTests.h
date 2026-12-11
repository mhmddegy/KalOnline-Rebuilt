#pragma once

namespace guild_creation_live {
using namespace party_exp_session;
constexpr std::uint32_t firstPid=8420,firstUid=9340,wallet=8501;
constexpr std::uint32_t readbackBase=0x7fff3400u;
constexpr SceneAppearance appearance{0,4,7};
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,unsigned index){
    if(index>=6||profile.name!=std::string("GuildTrial")+static_cast<char>('A'+index)||profile.guildId!=firstPid)return false;
    const auto& p=profile.properties;const unsigned level=index==5?2:30;
    if(p.level!=level||p.contribution!=10||p.x!=106560+32*index||p.y!=7168||p.currentHp!=MaximumHp(level)||p.currentMp!=MaximumMp(level))return false;
    if(index==0)return profile.inventory.size()==1&&profile.inventory[0].id==wallet&&profile.inventory[0].index==31&&profile.inventory[0].quantity==1&&
        profile.guildTrailer.hasSnapshot&&profile.guildTrailer.id==firstPid&&profile.guildTrailer.snapshot.members.size()==6;
    return profile.inventory.empty()&&!profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot;
}
Bytes Read(const MonsterViewer& v,const std::vector<MonsterViewer*>& members){
    for(;;){const auto f=v.Read();if(f.size()<3||f[2]!=83)return f;
        Bytes body{static_cast<std::uint8_t>(members.size())};for(const auto peer:members){AppendNumber(body,peer->worldId);AppendNumber(body,peer->x);AppendNumber(body,peer->y);}
        if(!CheckStep(f==Frame(83,body),"creation party periodic positions"))return {};
    }
}
bool Expect(const MonsterViewer& v,const Bytes& expected,const std::vector<MonsterViewer*>& members,const char* step){
    const auto actual=Read(v,members);if(actual!=expected){std::fprintf(stderr,"Guild creation %s %s actual:",v.name,step);for(auto b:actual)std::fprintf(stderr,"%02X",b);std::fprintf(stderr," expected:");for(auto b:expected)std::fprintf(stderr,"%02X",b);std::fputc('\n',stderr);}return CheckStep(actual==expected,step);
}
Bytes Roster(const std::vector<MonsterViewer*>& members){Bytes body{static_cast<std::uint8_t>(members.size())};for(const auto peer:members){auto row=party_exp_session::Row(*peer);body.insert(body.end(),row.begin(),row.end());}return Frame(84,body);}
Bytes Inventory(bool founder,bool reloaded){Bytes body{static_cast<std::uint8_t>(founder?1:0)};if(founder){AppendNumber(body,wallet);AppendNumber(body,31,2);body.push_back(0);AppendNumber(body,0);AppendNumber(body,reloaded?1:100001);}return Frame(4,body);}
Bytes Snapshot(unsigned level){Bytes body{0,0,0};AppendNumber(body,10,2);body.insert(body.end(),{60,1,1,1,5});const auto hp=MaximumHp(level),mp=MaximumMp(level);for(const auto n:{hp,hp,mp,mp,16u,1u,0u})AppendNumber(body,n,2);body.push_back(0);body.insert(body.end(),8,0);for(const auto n:{20u+7u*level/10u,31u+level,65532u,65533u,0u,0u})AppendNumber(body,n,2);body.insert(body.end(),9,0);return Frame(66,body);}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool founder,bool reloaded){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials(viewer.login,scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"creation Auth approval"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,viewer.level);roster.resize(roster.size()-14);roster.insert(roster.end(),{0,viewer.level});AppendNumber(roster,reloaded?firstPid:0);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(viewer.pid);AppendNumber(select,reloaded?firstPid:0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    // Cold guild snapshots are checked by the caller after Data load interception.
    if(reloaded){const auto info=viewer.Read(),status=viewer.Read();if(!CheckStep(info.size()>10&&info[2]==94&&info[3]==6&&ReadNumber(info,4)==firstPid&&status.size()==21&&status[2]==94&&status[3]==8,"cold created guild snapshot and status"))return false;}
    if(!CheckStep(viewer.Read()==Inventory(founder,reloaded)&&viewer.Read()==Snapshot(viewer.level),"creation exact wallet and properties"))return false;
    const auto pos=viewer.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==viewer.x&&ReadNumber(pos,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"creation profile position");
}
bool Enter(MonsterViewer& viewer,const std::vector<MonsterViewer*>& peers){
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,viewer.y))return false;
    std::vector<const MonsterViewer*> remaining(peers.begin(),peers.end());
    for(std::size_t i=0;i<peers.size();++i){const auto f=viewer.Read();auto it=std::find_if(remaining.begin(),remaining.end(),[&](const MonsterViewer* p){return f==PlayerScene(p->worldId,p->name,appearance,p->x,0,0x2000,false,1,0,p->y);});if(!CheckStep(it!=remaining.end(),"creation existing peer scene"))return false;remaining.erase(it);}
    if(!CheckStep(viewer.Read()==Frame(28,Bytes{0}),"creation world entered"))return false;
    for(auto peer:peers)if(!CheckStep(peer->Read()==PlayerScene(viewer.worldId,viewer.name,appearance,viewer.x,0,0,false,1,0,viewer.y),"creation peer entrant scene"))return false;
    return true;
}
bool Join(MonsterViewer& leader,MonsterViewer& member,const std::vector<MonsterViewer*>& previous){
    if(!leader.Send(44,Id(member.worldId))||!Expect(member,Frame(82,Id(leader.worldId)),{},"creation party invitation")||!Expect(leader,Name(28,member),previous,"creation invitation acknowledgment"))return false;
    auto all=previous;all.push_back(&member);Bytes answer{1};AppendNumber(answer,leader.worldId);
    if(!member.Send(45,answer))return false;
    if(previous.size()==1&&!Expect(leader,Roster(previous),all,"creation initial party roster"))return false;
    for(auto peer:previous)if(!Expect(*peer,Joined(member),all,"creation joined party member"))return false;
    return Expect(member,Frame(67,Bytes{29}),all,"creation party admission")&&Expect(member,Roster(all),all,"creation full party roster");
}
} // namespace guild_creation_live

bool DriveLiveGuildCreation(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& persisted){
    namespace f=guild_creation_live;
    fixtureWaitClock.Pause();
    MonsterViewer a{"GuildTrialA","guildtrial0",8420,9340,false,30},b{"GuildTrialB","guildtrial1",8421,9341,false,30},
        c{"GuildTrialC","guildtrial2",8422,9342,false,30},d{"GuildTrialD","guildtrial3",8423,9343,false,30},
        e{"GuildTrialE","guildtrial4",8424,9344,false,30},g{"GuildTrialF","guildtrial5",8425,9345,false,2};
    std::vector<MonsterViewer*> all{&a,&b,&c,&d,&e,&g},entered;
    for(std::size_t i=0;i<all.size();++i){auto& v=*all[i];v.x=106560+static_cast<std::uint32_t>(32*i);v.y=7168;v.z=0;
        if(!f::Load(port,auth,v,i==0,false)||!f::Enter(v,entered))return false;entered.push_back(&v);}
    std::vector<MonsterViewer*> party{&a};for(std::size_t i=1;i<all.size();++i){if(!f::Join(a,*all[i],party))return false;party.push_back(all[i]);}
    if(!a.Send(46,Bytes{1})||!f::Expect(a,Frame(94,Bytes{0,14}),party,"creation cooldown admitted"))return false;
    for(std::size_t i=1;i<all.size();++i)if(!f::Expect(*all[i],Frame(94,Bytes{2}),party,"creation participant consent prompt"))return false;
    for(std::size_t i=1;i<all.size();++i){Bytes consent{0,17};AppendText(consent,all[i]->name);consent.push_back(1);
        if(!all[i]->Send(46,Bytes{3,1}))return false;for(auto v:all)if(!f::Expect(*v,Frame(94,consent),party,"creation consent broadcast"))return false;}
    if(!f::Expect(a,Frame(94,Bytes{4}),party,"creation name prompt"))return false;
    Bytes name{5};AppendText(name,"FixtureGuild");if(!a.Send(46,name))return false;
    Bytes quantity=f::Id(f::wallet);AppendNumber(quantity,1);quantity.push_back(31);
    if(!f::Expect(a,Frame(9,quantity),party,"creation fee wallet debit"))return false;
    Bytes notice{0,21};AppendText(notice,"FixtureGuild");
    Bytes info{6};AppendNumber(info,f::firstPid);AppendText(info,"FixtureGuild");for(unsigned i=0;i<6;++i)AppendText(info,"Guild default");
    info.push_back(6);for(std::size_t i=0;i<all.size();++i){AppendText(info,all[i]->name);info.push_back(i?6:1);info.push_back(all[i]->level);}
    Bytes status{8,1};AppendNumber(status,100000);status.insert(status.end(),12,0);
    for(auto v:all)if(!f::Expect(*v,Frame(94,notice),party,"creation private success")||!f::Expect(*v,Frame(94,info),party,"creation six-member guild info")||!f::Expect(*v,Frame(94,status),party,"creation initial guild status"))return false;
    if(!persisted())return false;
    // Leave the party first, preserving each normal ordered peer notification.
    for(std::size_t i=all.size()-1;i>0;--i){auto* departing=all[i];auto remaining=party;remaining.pop_back();if(!departing->Send(47,{}))return false;
        if(!f::Expect(*departing,Frame(67,Bytes{32}),{},"creation party leave"))return false;
        for(auto peer:remaining){if(!f::Expect(*peer,f::Left(*departing),remaining,"creation party departed")||(remaining.size()==1&&!f::Expect(*peer,Frame(67,Bytes{36}),{},"creation party dissolved")))return false;}
        party=std::move(remaining);}
    for(std::size_t count=all.size();count>0;--count){auto* leaving=all[count-1];if(!CheckStep(shutdown(leaving->client.value,SD_SEND)==0,"creation normal retirement"))return false;
        Bytes guildLeft{0,3};AppendText(guildLeft,leaving->name);
        for(std::size_t i=0;i+1<count;++i)if(!f::Expect(*all[i],Frame(94,guildLeft),{},"creation guild member offline")||!f::Expect(*all[i],f::Removed(*leaving),{},"creation actor removed"))return false;
        if((auth!=INVALID_SOCKET&&!CheckAuthLogout(auth,leaving->sessionId,"release creation account",leaving->uid))||!SocketEnded(leaving->client.value))return false;
    }
    if(!persisted())return false;
    MonsterViewer cold{"GuildTrialA","guildtrial0",8420,9340,false,30};cold.x=106560;cold.y=7168;cold.z=0;
    return f::Load(port,auth,cold,true,true)&&player_trade_live::Logout(cold,auth)&&CheckStep(listener.WorldPopulation()==0,"creation cold guild reload and retirement");
}
