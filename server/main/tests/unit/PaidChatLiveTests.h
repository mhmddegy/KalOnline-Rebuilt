#pragma once
#include <tuple>
namespace paid_chat_live {
using namespace party_exp_session;
constexpr std::uint32_t readbackBase=0x7fff3600u,firstPid=8420,firstUid=9340,areaIid=981080,globalIid=981081;
constexpr SceneAppearance appearance{0,4,7};
Bytes Inventory(bool owner,bool finished){Bytes body{static_cast<std::uint8_t>(owner&&!finished?2:0)};if(owner&&!finished)for(const auto row:{std::make_pair(areaIid,513u),std::make_pair(globalIid,515u)}){AppendNumber(body,row.first);AppendNumber(body,row.second,2);body.push_back(0);AppendNumber(body,0);AppendNumber(body,2);}return Frame(4,body);}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,unsigned index){
    constexpr const char* names[]={"ChatSender","ChatEdge","ChatOutside","ChatLoaded"};constexpr std::uint32_t positions[]={106560,108160,104928,106560};
    const auto& p=profile.properties;return index<4&&profile.name==names[index]&&!profile.guildId&&p.level==2&&!p.experience&&p.currentHp==149&&p.currentMp==157&&p.x==positions[index]&&p.y==7168&&profile.inventory.empty()&&profile.stateMarkers.Empty();
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool owner,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials(viewer.login,scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"paid chat Auth approval"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(viewer.pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    const auto inventory=viewer.Read(),expectedInventory=Inventory(owner,finished);
    if(inventory!=expectedInventory){std::fprintf(stderr,"Paid chat %s inventory actual:",viewer.name);for(auto b:inventory)std::fprintf(stderr,"%02X",b);std::fprintf(stderr," expected:");for(auto b:expectedInventory)std::fprintf(stderr,"%02X",b);std::fputc('\n',stderr);return CheckStep(false,"paid chat exact loaded inventory");}
    const auto snapshot=viewer.Read(),expectedSnapshot=player_trade_live::Snapshot();
    if(snapshot!=expectedSnapshot){std::fprintf(stderr,"Paid chat %s snapshot actual:",viewer.name);for(auto b:snapshot)std::fprintf(stderr,"%02X",b);std::fprintf(stderr," expected:");for(auto b:expectedSnapshot)std::fprintf(stderr,"%02X",b);std::fputc('\n',stderr);return CheckStep(false,"paid chat exact loaded properties");}
    const auto pos=viewer.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==viewer.x&&ReadNumber(pos,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"paid chat profile position");
}
bool Enter(MonsterViewer& viewer){return viewer.Send(11,Bytes{1,0,0,0,0})&&CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,viewer.y)&&CheckStep(viewer.Read()==Frame(28,Bytes{0}),"paid chat world entry");}
Bytes Chat(const char* text){Bytes body;AppendText(body,"ChatSender");AppendText(body,text);return Frame(60,body);}
Bytes Debit(std::uint32_t iid,std::uint32_t remain){auto body=Id(iid);AppendNumber(body,remain);body.push_back(9);return Frame(9,body);}
}
bool DriveLivePaidChat(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& readback){
    namespace f=paid_chat_live;fixtureWaitClock.Pause();MonsterViewer sender{"ChatSender","guildtrial0",8420,9340,false,2},edge{"ChatEdge","guildtrial1",8421,9341,false,2},outside{"ChatOutside","guildtrial2",8422,9342,false,2},loaded{"ChatLoaded","guildtrial3",8423,9343,false,2};
    sender.x=106560;edge.x=108160;outside.x=104928;loaded.x=106560;for(auto v:{&sender,&edge,&outside,&loaded}){v->y=7168;v->z=0;}
    if(!f::Load(port,auth,sender,true,false)||!f::Enter(sender)||!f::Load(port,auth,edge,false,false)||!f::Enter(edge)||!f::Load(port,auth,outside,false,false)||!f::Enter(outside)||!f::Load(port,auth,loaded,false,false))return false;
    for(const auto& step:{std::make_tuple("/y first",f::areaIid,1u,false),std::make_tuple("/y final",f::areaIid,0u,false),std::make_tuple("/s first",f::globalIid,1u,true),std::make_tuple("/s final",f::globalIid,0u,true)}){
        fixtureChatTick.fetch_add(1100);const auto* text=std::get<0>(step);Bytes payload;AppendText(payload,text);
        if(!CheckStep(sender.Send(17,payload)&&sender.Read()==f::Debit(std::get<1>(step),std::get<2>(step))&&sender.Read()==f::Chat(text)&&edge.Read()==f::Chat(text),"paid chat debit and nearby delivery"))return false;
        if(std::get<3>(step)){if(!CheckStep(outside.Read()==f::Chat(text)&&loaded.Read()==f::Chat(text),"global chat reaches distant and loaded-only audiences"))return false;}
        else if(!GroundViewerQuiet(outside)||!CheckStep(SocketsQuiet(loaded.client.value,INVALID_SOCKET,100000),"area chat excludes loaded-only observer"))return false;
    }
    if(!player_combat_live::Logout(loaded,auth)||!player_combat_live::Logout(outside,auth)||!player_combat_live::Logout(edge,auth)||!player_combat_live::Logout(sender,auth)||!readback())return false;
    MonsterViewer cold{"ChatSender","guildtrial0",8420,9340,false,2};cold.x=106560;cold.y=7168;cold.z=0;
    return f::Load(port,auth,cold,true,true)&&player_combat_live::Logout(cold,auth)&&CheckStep(listener.WorldPopulation()==0,"paid chat cold inventory selection");
}
