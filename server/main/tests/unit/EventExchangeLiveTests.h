#pragma once

namespace event_exchange_live {
constexpr std::uint32_t uid=9480,pid=8647,foreignUid=9481,foreignPid=8648,x=19456,y=7168;
constexpr std::uint32_t firstIid=981080,foreignIid=981089,ownReadback=0x7fff2f00u,otherReadback=0x7fff2f01u,fence=0x7fff2f02u;
constexpr std::array<std::uint16_t,5> indices{{653,31,654,655,656}};
using player_combat_live::Id;
struct Result{std::array<std::uint32_t,5> amounts{{30,100,1,1,1}};unsigned attempts=0;bool protection=false,item=false,money=false;};
Bytes Inventory(const Result& result){Bytes body{5};for(std::size_t i=0;i<indices.size();++i){AppendNumber(body,firstIid+static_cast<std::uint32_t>(i));AppendNumber(body,indices[i],2);body.push_back(0);AppendNumber(body,0);AppendNumber(body,result.amounts[i]);}return Frame(4,body);}
Bytes Effect(){Bytes body{74};AppendFixtureQword(body,0x100);AppendNumber(body,3600);return Frame(68,body);}
bool LoadedEffect(const Bytes& frame){return frame.size()==16&&frame[2]==68&&frame[3]==74&&ReadNumber(frame,4)==0x100&&!ReadNumber(frame,8)&&ReadNumber(frame,12)>=3590&&ReadNumber(frame,12)<=3600;}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,const Result& result){
    const auto& p=profile.properties;if(profile.name!=(foreign?"EventForeign":"EventFixture")||profile.characterClass||profile.face!=(foreign?6:4)||profile.hair!=(foreign?8:7)||
        profile.guildId||profile.guildAssociated||profile.guildTrailer.id||profile.guildTrailer.hasSnapshot||p.level!=2||p.specialty||p.contribution||
        p.combatRole!=(foreign?255:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||p.strength!=60||p.health!=1||p.intelligence!=1||
        p.wisdom!=1||p.dexterity!=5||p.currentHp!=(foreign?77u:149u)||p.currentMp!=(foreign?88u:157u)||p.propertyPoints||p.skillPoints!=(foreign?5:0)||
        p.killed||p.map||p.x!=(foreign?x+32:x)||p.y!=y||p.z||!profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty())return false;
    if(foreign){if(profile.inventory.size()!=1||!profile.stateMarkers.Empty())return false;const auto& item=profile.inventory.front();
        return item.id==foreignIid&&item.index==653&&item.quantity==19&&item.info==200&&item.prefix==7;}
    if(profile.inventory.size()!=indices.size())return false;
    for(std::size_t i=0;i<indices.size();++i){const auto it=std::find_if(profile.inventory.begin(),profile.inventory.end(),[&](const mainsvrt::protocol::InventoryItem& item){return item.id==firstIid+i;});
        if(it==profile.inventory.end()||it->index!=indices[i]||it->quantity!=result.amounts[i]||it->info||it->prefix||!it->stackable)return false;}
    const auto* marker=profile.stateMarkers.Find(mainsvrt::protocol::StateMarkerType::DeathCountProtection);
    return result.protection&&profile.stateMarkers.Size()==1&&marker&&marker->remainingSeconds>=3590&&marker->remainingSeconds<=3600;
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const Result& result,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("respecacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve event exchange account"))return false;}
    auto roster=CharacterRecord(pid,"EventFixture",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    if(finished&&!CheckStep(LoadedEffect(viewer.Read()),"loaded event type17 countdown"))return false;
    if(!CheckStep(viewer.Read()==Inventory(result)&&viewer.Read()==player_trade_live::Snapshot(),"event exchange stacks and full properties"))return false;
    const auto pos=viewer.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==x&&ReadNumber(pos,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"event exchange position");
}
bool SaveResult(const Result& result){std::ofstream out("event-exchange-sql-result.txt",std::ios::trunc);out<<result.attempts;for(const auto amount:result.amounts)out<<'|'<<amount;out<<'\n';return static_cast<bool>(out);}
} // namespace event_exchange_live

bool DriveLiveEventExchange(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,event_exchange_live::Result& result,const std::function<bool()>& readback){
    namespace event=event_exchange_live;fixtureWaitClock.Pause();MonsterViewer viewer{"EventFixture","respecacct",event::pid,event::uid,false,2};viewer.x=event::x;viewer.y=event::y;viewer.z=0;
    if(!event::Load(port,auth,viewer,result,false))return false;const SceneAppearance appearance{0,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,event::y)||
        !CheckStep(viewer.Read()==Frame(28,Bytes{0}),"event exchange ordinary entry"))return false;
    unsigned protectedDraws=0;const auto deadline=GetTickCount64()+16000;
    for(unsigned attempt=0;attempt<23&&GetTickCount64()<deadline;++attempt){
        if(result.protection)++protectedDraws;if(!viewer.Send(68,Bytes{7}))return false;
        const auto reward=viewer.Read();
        if(reward==event::Effect()){if(!CheckStep(!result.protection,"only one event type17 reward"))return false;result.protection=true;}
        else {if(!CheckStep(reward.size()==12&&reward[2]==9&&reward[11]==24,"bounded event reward credit frame"))return false;
            const auto iid=ReadNumber(reward,3);if(!CheckStep(iid>=event::firstIid+1&&iid<=event::firstIid+4,"reward merges a seeded stack"))return false;
            const auto slot=static_cast<std::size_t>(iid-event::firstIid);result.amounts[slot]+=slot==1?500u:1u;
            if(!CheckStep(ReadNumber(reward,7)==result.amounts[slot],"exact event reward quantity"))return false;
            if(slot==1)result.money=true;else result.item=true;}
        --result.amounts[0];++result.attempts;auto token=event::Id(event::firstIid);AppendNumber(token,result.amounts[0]);token.push_back(24);
        if(!CheckStep(viewer.Read()==Frame(9,token),"event token reason24 follows reward"))return false;
        if(result.protection&&result.item&&result.money&&protectedDraws>=3)break;
    }
    if(!CheckStep(result.protection&&result.item&&result.money&&protectedDraws>=3,"bounded stream observed all reward families")||!event::SaveResult(result)||!readback()||
       !player_combat_live::Logout(viewer,auth)||!readback())return false;
    MonsterViewer reloaded{"EventFixture","respecacct",event::pid,event::uid,false,2};reloaded.x=event::x;reloaded.y=event::y;reloaded.z=0;
    return event::Load(port,auth,reloaded,result,true)&&player_combat_live::Logout(reloaded,auth)&&CheckStep(listener.WorldPopulation()==0,"event exchange cold selection");
}
