#pragma once

#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

// SOURCE PREPARATION ONLY. Include after PlayerCombatLiveTests.h/common native
// helpers. Caller pauses fixtureWaitClock and supplies existing shared tickSource.
// No Original RNG/clock/process changes are part of this rebuilt SQL fixture.
namespace mora_live {
constexpr std::uint32_t uid=9560,pid=8641,foreignUid=9561,foreignPid=8642;
constexpr std::uint32_t walletIid=981000,foreignIid=981039,x=19456,y=7168;
constexpr std::uint32_t startTick=0x90000080u,finishTick=startTick+300u;
constexpr std::uint32_t ownBefore=0x7fff2b00u,otherBefore=0x7fff2b01u;
constexpr std::uint32_t ownAfter=0x7fff2b02u,otherAfter=0x7fff2b03u,fence=0x7fff2b04u;
using player_combat_live::Id;
struct Result {std::string profile;std::uint32_t freshIid=0,rawTick=0;unsigned liveStreak=0,rounds=0;};
struct Hooks {
    std::function<void(std::uint32_t)> setTick;
    // Before retirement: fence actual item queues, read full29/17 and assert
    // SQL Event absent. No Data2 is allowed to mask an immediate effect here.
    std::function<bool(const Result&)> beforeRetirement;
    // Mandatory: observe Event-specific committed mutation/audit (PS waiter),
    // then fence PID/item queues and read actual Data1 before selection reload.
    // A PID/Data1 or even256 sync fences ALONE do not complete commandData37.
    std::function<bool(const Result&)> finishBeforeReload;
};
// Test-only parent SQL observer handshake. All files are inside the harness
// working directory and bound by a fresh32-hex token supplied by the runner.
// The ACK attests actual assertions/commit observation, never a guessed delay.
bool AwaitSqlPhase(const Result& result,bool retired){
    char token[40]{};const auto count=GetEnvironmentVariableA("MAINSVRT_TEST_SQL_MORA_GATE",token,sizeof token);
    if(!CheckStep(count==32&&std::all_of(token,token+count,[](char c){return(c>='0'&&c<='9')||(c>='a'&&c<='f');}),"Mora SQL phase token"))return false;
    const auto stem=std::string("mora-sql-")+token+(retired?"-after":"-before");
    const auto row=result.profile+"|"+std::to_string(result.rawTick)+"|"+std::to_string(result.freshIid);
    const auto temporary=stem+".request.tmp",request=stem+".request",ack=stem+".ack";
    const auto handle=CreateFileA(temporary.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(!CheckStep(handle!=INVALID_HANDLE_VALUE,"Mora create own phase request"))return false;
    DWORD written=0;const bool okay=WriteFile(handle,row.data(),static_cast<DWORD>(row.size()),&written,nullptr)!=FALSE;
    const bool closed=CloseHandle(handle)!=FALSE;
    if(!CheckStep(okay&&closed&&written==row.size()&&MoveFileExA(temporary.c_str(),request.c_str(),MOVEFILE_WRITE_THROUGH),"Mora atomically publish full phase request"))return false;
    const auto start=GetTickCount64();
    do{
        std::ifstream input(ack,std::ios::binary);
        if(input){const std::string actual{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
            return CheckStep(actual==row+"|PASS",retired?"Mora Event commit/after SQL ACK":"Mora immediate-before-save SQL ACK");}
        Sleep(10); // File synchronization polling only; production clocks stay frozen.
    }while(GetTickCount64()-start<20000);
    return CheckStep(false,"Mora parent SQL observer did not acknowledge phase");
}
bool Valid(const std::string& p){return p=="query-created"||p=="lowlevel-query"||p=="play-invalid"||p=="win-loss"||p=="five-wins";}
std::uint8_t Level(const std::string& p){return p=="lowlevel-query"?2:5;}
bool HasEvent(const std::string& p){return p!="lowlevel-query";}
std::uint32_t RawTick(const std::string& p){return p=="win-loss"||p=="five-wins"?finishTick:startTick-3600000u;}
std::uint32_t Money(const std::string& p,bool finished){return 100u+(finished?(p=="win-loss"?200u:p=="five-wins"?5000u:0u):0u);}
void Capture(const char* stage,const Bytes& bytes){
    std::ofstream out("mora-live-wire.txt",std::ios::app);out<<stage<<' ';constexpr char hex[]="0123456789ABCDEF";
    for(const auto b:bytes)out<<hex[b>>4]<<hex[b&15];out<<'\n';
}
bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* stage){
    const auto actual=viewer.Read();Capture(stage,actual);
    if(actual!=expected){std::fprintf(stderr,"Mora %s expected:",stage);for(auto b:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(b));
        std::fputs(" actual:",stderr);for(auto b:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(b));std::fputc('\n',stderr);}
    return CheckStep(actual==expected,stage);
}
Bytes Item(std::uint32_t iid,std::uint16_t index,std::uint32_t info,std::uint32_t count,bool database=false,bool foreign=false){
    Bytes row;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(foreign?7:0);AppendNumber(row,info);AppendNumber(row,count);
    if(database){
        if(foreign)row.insert(row.end(),{13,12,222,1,2,3,4,1,6,7,8});
        else{row.insert(row.end(),{0,0,static_cast<std::uint8_t>(iid==walletIid?197:0)});row.insert(row.end(),8,0);}
    }return row;
}
Bytes Inventory(const std::string& profile,bool finished,std::uint32_t fresh){
    const bool reward=finished&&profile=="five-wins";
    Bytes body{static_cast<std::uint8_t>(reward?2:1)};
    const auto wallet=Item(walletIid,31,136,Money(profile,finished));body.insert(body.end(),wallet.begin(),wallet.end());
    if(reward){const auto item=Item(fresh,274,0,1);body.insert(body.end(),item.begin(),item.end());}
    return Frame(4,body);
}
Bytes Snapshot(const std::string& profile){
    const bool low=Level(profile)==2;const auto hp=low?149:201,mp=low?157:181;
    Bytes body{0,0,0,0,0,60,1,1,1,5};
    for(const auto v:{hp,hp,mp,mp,16,1,0})AppendNumber(body,v,2);
    body.push_back(0);body.insert(body.end(),8,0);
    for(const auto v:{low?21:23,low?33:36,0xfffc,0xfffd,17,7})AppendNumber(body,v,2);
    body.insert(body.end(),9,0);return Frame(66,body);
}
std::string Definitions(){
    // Preserve existing Money31, normal global symbols, and baseline NPCs.
    return "(item (name 2) (index 273) (class general etc) (plural 1) (country 1))\n"
        "(item (name 2) (index 274) (class general etc) (plural 1) (country 1))\n";
}
bool MatchesProfile(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& mode,
    bool rewardsFinished,bool eventSaved,std::uint32_t fresh){
    if(!Valid(mode))return false;
    const auto& p=profile.properties;const bool low=!foreign&&Level(mode)==2;
    if(profile.name!=(foreign?"MoraForeign":"MoraFixture")||profile.characterClass||profile.face!=(foreign?6:4)||profile.hair!=(foreign?8:7)||profile.revivalId||profile.guildId||
       profile.guildAssociated||profile.guildTrailer.id||profile.guildTrailer.hasSnapshot||profile.guild.guildId||p.level!=(foreign?2:Level(mode))||p.specialty||p.contribution||
       p.combatRole!=(foreign?255:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       p.currentHp!=(foreign?77u:low?149u:201u)||p.currentMp!=(foreign?88u:low?157u:181u)||p.propertyPoints!=(foreign?0:17)||p.skillPoints!=(foreign?5:7)||p.killed||p.map||
       p.x!=(foreign?x+32:x)||p.y!=y||p.z)return false;
    if(profile.GeneralState()||profile.transientState||profile.magicState||profile.extendedMagicState||profile.knockedOut||profile.revivalPending||profile.deleting||!profile.stateMarkers.Empty()||
       !profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.weapon.twoHandedItemId||profile.pendingMentorMoney||
       profile.modifiersActive||profile.ornament.occupancy||!profile.armorModifierCorrections.empty()||!profile.statRespec.effects.empty()||profile.pairedPvp.identifier||profile.pairedPvp.partner||
       std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t v){return v!=0;}))return false;
    if(foreign){
        std::vector<std::pair<std::uint32_t,std::int32_t>> skills;
        for(const auto& skill:profile.skills)skills.emplace_back(skill.index,skill.level);
        std::sort(skills.begin(),skills.end());
        if(skills!=std::vector<std::pair<std::uint32_t,std::int32_t>>{{17,4},{62,7}})return false;
    }else if(!profile.skills.empty())return false;
    std::vector<std::pair<std::uint32_t,std::uint32_t>> actualEvents;
    for(const auto& event:profile.playerEvents){if(event.packedState)return false;actualEvents.emplace_back(event.type,event.tick);}
    std::sort(actualEvents.begin(),actualEvents.end());
    const std::vector<std::pair<std::uint32_t,std::uint32_t>> expectedEvents=foreign?
        std::vector<std::pair<std::uint32_t,std::uint32_t>>{{0,0xffffffffu},{7,0x80000000u}}:
        eventSaved&&HasEvent(mode)?std::vector<std::pair<std::uint32_t,std::uint32_t>>{{0,RawTick(mode)}}:
        std::vector<std::pair<std::uint32_t,std::uint32_t>>{};
    if(actualEvents!=expectedEvents)return false; // SQL Event order is not guaranteed.
    const bool reward=!foreign&&rewardsFinished&&mode=="five-wins";
    if(profile.inventory.size()!=(reward?2u:1u)||profile.currencyItemId!=(foreign?0u:walletIid))return false;
    for(const auto& item:profile.inventory){
        const bool extra=!foreign&&item.id==fresh&&reward;
        if(item.id!=(foreign?foreignIid:extra?fresh:walletIid)||item.index!=(foreign?273:extra?274:31)||
           item.info!=(foreign?200u:extra?0u:136u)||item.quantity!=(foreign?19u:extra?1u:Money(mode,rewardsFinished))||
           item.prefix!=(foreign?7:0)||item.prefixResolved!=foreign||item.version!=(foreign?222:extra?0:197)||!item.stackable||item.currency!=( !foreign&&!extra)||
           item.weapon.present||item.armor.present||item.ornament||item.awaitingClaimReadback||item.invalidated)return false;
    }return true;
}
bool MatchesSelection(const mainsvrt::CharacterProfile& profile,unsigned ordinal,const std::string& mode,std::uint32_t fresh){
    return ordinal<2&&MatchesProfile(profile,false,mode,ordinal==1,ordinal==1,fresh);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const Result& result,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("moraacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve Mora fixture account"))return false;}
    auto roster=CharacterRecord(pid,"MoraFixture",0,Level(result.profile));roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select)||
       !Expect(viewer,Inventory(result.profile,finished,result.freshIid),"Mora full owned inventory")||!Expect(viewer,Snapshot(result.profile),"Mora full57B unchanged properties"))return false;
    const auto position=viewer.Read();Capture("loaded position/calendar",position);
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&
        viewer.Read()==Frame(22,Bytes{0,0}),"Mora actual saved position and bounded calendar/map");
}
bool Query(MonsterViewer& viewer,std::uint8_t expected){
    Capture("C2S query",Frame(72,Bytes{3}));
    return viewer.Send(72,Bytes{3})&&Expect(viewer,Frame(14,Bytes{expected}),"Mora exact query result");
}
bool Round(MonsterViewer& viewer,mainsvrt::CClientListener& listener,std::uint8_t hand,std::uint8_t streak){
    listener.SeedHandshake(4); // Existing rebuilt fixture API; first4AC6798A %3 ==0.
    const Bytes body{4,hand};Capture("C2S play",Frame(72,body));
    return viewer.Send(72,body)&&Expect(viewer,Frame(14,Bytes{7,hand,0,streak}),"Mora seeded rebuilt round, exact hand/draw/streak");
}
} // namespace mora_live

bool DriveLiveMora(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const mora_live::Hooks& hooks,const std::string& profile){
    namespace mora=mora_live;
    if(!CheckStep(mora::Valid(profile)&&hooks.setTick&&hooks.beforeRetirement&&hooks.finishBeforeReload,"Mora profile and explicit clock/command-completion hooks"))return false;
    hooks.setTick(mora::startTick);
    mora::Result result;result.profile=profile;result.rawTick=mora::HasEvent(profile)?mora::RawTick(profile):0;
    MonsterViewer viewer{"MoraFixture","moraacct",mora::pid,mora::uid,false,mora::Level(profile)};viewer.x=mora::x;viewer.y=mora::y;viewer.z=0;
    if(!mora::Load(port,auth,viewer,result,false))return false;const SceneAppearance appearance{0,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,mora::y)||
       !mora::Expect(viewer,Frame(28,Bytes{0}),"Mora ordinary entered lifecycle"))return false;
    if(profile=="query-created"||profile=="lowlevel-query"){
        const auto value=static_cast<std::uint8_t>(profile=="lowlevel-query"?8:5);
        if(!mora::Query(viewer,value)||!mora::Query(viewer,value))return false;
    }else if(profile=="play-invalid"){
        // No query prerequisite. Tie replies0 but does not clear stored1;
        // invalid255 exposes the retained streak both before and after tie.
        if(!mora::Round(viewer,listener,1,1)||!mora::Round(viewer,listener,255,1)||
           !mora::Round(viewer,listener,0,0)||!mora::Round(viewer,listener,255,1)||!mora::Query(viewer,5))return false;
        result.liveStreak=1;result.rounds=4;
    }else{
        const unsigned wins=profile=="five-wins"?5:1;
        for(unsigned win=1;win<wins;++win){if(!mora::Round(viewer,listener,1,static_cast<std::uint8_t>(win)))return false;++result.rounds;}
        if(profile=="win-loss"){if(!mora::Round(viewer,listener,1,1))return false;++result.rounds;}
        hooks.setTick(mora::finishTick);listener.SeedHandshake(4);
        const auto hand=static_cast<std::uint8_t>(profile=="five-wins"?1:2);
        if(!viewer.Send(72,Bytes{4,hand}))return false;
        auto wallet=mora::Id(mora::walletIid);AppendNumber(wallet,mora::Money(profile,true));wallet.push_back(24);
        if(!mora::Expect(viewer,Frame(9,wallet),"Mora money reward first, reason24 exact wallet"))return false;
        if(profile=="five-wins"){
            const auto item=viewer.Read();mora::Capture("fresh reward274",item);
            if(!CheckStep(item.size()==18&&item[2]==7,"Mora complete18B fresh General reward"))return false;
            result.freshIid=ReadNumber(item,3);
            if(!CheckStep(result.freshIid&&result.freshIid!=mora::walletIid&&result.freshIid!=mora::foreignIid&&
                item==Frame(7,mora::Item(result.freshIid,274,0,1)),"Mora bind actual IID and all reward274 fields"))return false;
        }
        if(!mora::Expect(viewer,Frame(14,Bytes{7,hand,0,static_cast<std::uint8_t>(wins)}),"Mora round notice after all rewards")||!mora::Query(viewer,6))return false;
        ++result.rounds;
        if(!viewer.Send(72,Bytes{4,1})||!player_combat_live::Fence(viewer,1))return false; // Cooldown play quiet.
    }
    std::printf("MORA_RESULT profile=%s rawTick=%u freshIid=%u rounds=%u liveStreak=%u\n",profile.c_str(),result.rawTick,result.freshIid,result.rounds,result.liveStreak);std::fflush(stdout);
    if(!player_combat_live::Fence(viewer,1)||!hooks.beforeRetirement(result)||!player_combat_live::Logout(viewer,auth))return false;
    if(!hooks.finishBeforeReload(result))return false; // Must observe commandData37 explicitly.
    MonsterViewer reload{"MoraFixture","moraacct",mora::pid,mora::uid,false,mora::Level(profile)};reload.x=mora::x;reload.y=mora::y;reload.z=0;
    return mora::Load(port,auth,reload,result,true)&&player_combat_live::Logout(reload,auth)&&
        CheckStep(listener.WorldPopulation()==0,"Mora one fullsave, Auth2 and actual loaded-only selection reload");
}
