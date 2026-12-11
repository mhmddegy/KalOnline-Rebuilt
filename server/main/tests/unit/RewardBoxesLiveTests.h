#pragma once

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

// NEW-file preparation only. Include after common MonsterViewer/WorldFixtureLoad,
// PlayerCombatLiveTests.h and PlayerTradeLiveTests.h. No production classifier is
// used as an assertion oracle; literal tuples are independently PE/RNG-bound.
namespace reward_boxes_live {
constexpr std::uint32_t uid=9540,pid=8621,foreignUid=9541,foreignPid=8622;
constexpr std::uint32_t sourceIid=980000,mergeIid=980010,foreignIid=980099,x=19456,y=7168;
constexpr std::uint32_t ownReadback=0x7fff2a00u,otherReadback=0x7fff2a01u,fence=0x7fff2a02u,ownAfter=0x7fff2a03u,otherAfter=0x7fff2a04u;
constexpr SceneAppearance appearance{0,4,7};
using player_trade_live::Id;
struct Case {
    std::uint8_t opcode,selector;std::uint16_t source,reward;
    std::uint32_t sourceQuantity,amount,seed,raw,roll;bool fresh,money;
};
bool Valid(const std::string& profile){return profile=="small-regular"||profile=="small-alternate"||profile=="large-regular"||profile=="large-alternate";}
Case Expected(const std::string& profile){
    if(profile=="small-regular")return {76,0,663,517,2,1,12,4103119378u,19379,true,false};
    if(profile=="small-alternate")return {76,1,664,31,1,1000,2,2689855336u,55337,true,true};
    if(profile=="large-regular")return {77,0,689,31,2,20000,0,4125189446u,447,false,true};
    if(profile=="large-alternate")return {77,1,690,48,1,100,10,1243486192u,193,false,false};
    return {};
}
struct Item {
    std::uint32_t iid;std::uint16_t index;std::uint8_t prefix;
    std::uint32_t info,quantity;std::array<std::uint8_t,11> details{};
};
std::vector<Item> Items(const std::string& profile,bool finished,std::uint32_t fresh,bool foreign=false){
    if(foreign){Item row{foreignIid,638,7,200,19,{}};row.details={{13,12,222,1,2,3,4,1,6,7,8}};return {row};}
    const auto expected=Expected(profile);std::vector<Item> rows;
    if(!finished||expected.sourceQuantity>1){Item source{sourceIid,expected.source,0,136,finished?1u:expected.sourceQuantity,{}};source.details[2]=197;rows.push_back(source);}
    if(!expected.fresh){
        Item target{mergeIid,expected.reward,static_cast<std::uint8_t>(expected.money?0:7),expected.money?200u:0u,
            (expected.money?500u:7u)+(finished?expected.amount:0u),{}};
        target.details={{13,12,222,1,2,3,4,1,6,7,8}};rows.push_back(target);
    }else if(finished&&fresh)rows.push_back({fresh,expected.reward,0,0,expected.amount,{}});
    return rows;
}
Bytes Row(const Item& item,bool database=false){
    Bytes body;if(database){AppendNumber(body,item.index,2);AppendNumber(body,item.iid);}else{AppendNumber(body,item.iid);AppendNumber(body,item.index,2);}
    body.push_back(item.prefix);AppendNumber(body,item.info);AppendNumber(body,item.quantity);
    if(database)body.insert(body.end(),item.details.begin(),item.details.end());return body;
}
WorldFixtureLoad Load(const std::string& profile,bool finished=false,std::uint32_t fresh=0){
    WorldFixtureLoad load;const auto rows=Items(profile,finished,fresh);load.databaseRows={static_cast<std::uint8_t>(rows.size())};load.clientRows=load.databaseRows;
    for(const auto& item:rows){const auto db=Row(item,true),client=Row(item);load.databaseRows.insert(load.databaseRows.end(),db.begin(),db.end());load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());}return load;
}
Bytes Inventory(const std::string& profile,bool finished,std::uint32_t fresh){return Frame(4,Load(profile,finished,fresh).clientRows);}
std::string Definitions(){
    // Keep existing Money31; replace duplicate same-index fixture definitions
    // before appending. Prefix7 must resolve; prefix0 must remain unregistered.
    std::string text;
    for(const unsigned index:{48u,206u,207u,220u,221u,241u,327u,329u,331u,332u,447u,517u,523u,638u,663u,664u,689u,690u})
        text+="(item (name 2) (index "+std::to_string(index)+") (class general etc) (plural 1) (country 1))\n";
    return text;
}
Bytes Snapshot(){auto frame=player_trade_live::Snapshot();frame[44]=17;frame[46]=7;return frame;}
void Capture(const char* stage,const Bytes& bytes){
    std::ofstream stream("reward-boxes-live-wire.txt",std::ios::app);stream<<stage<<' ';constexpr char hex[]="0123456789ABCDEF";
    for(const auto value:bytes)stream<<hex[value>>4]<<hex[value&15];stream<<'\n';
}
bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* stage){
    const auto actual=viewer.Read();Capture(stage,actual);
    if(actual!=expected){std::fprintf(stderr,"Reward box %s expected:",stage);for(const auto value:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(value));std::fputs(" actual:",stderr);for(const auto value:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(value));std::fputc('\n',stderr);}
    return CheckStep(actual==expected,stage);
}
bool Quantity(MonsterViewer& viewer,std::uint32_t iid,std::uint32_t quantity,std::uint8_t reason,const char* stage){auto body=Id(iid);AppendNumber(body,quantity);body.push_back(reason);return Expect(viewer,Frame(9,body),stage);}
bool MatchesProfile(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& mode,bool finished,std::uint32_t fresh){
    const auto& p=profile.properties;const auto expected=Expected(mode);
    const auto fail=[&]{std::fprintf(stderr,"Reward box readback %s foreign%d finished%d fresh%u rows%zu HP%u MP%u PU%d SU%d currency%u\n",mode.c_str(),foreign,finished,fresh,profile.inventory.size(),p.currentHp,p.currentMp,p.propertyPoints,p.skillPoints,profile.currencyItemId);return false;};
    if(!Valid(mode)||profile.name!=(foreign?"RewardOther":"RewardBoxA")||profile.characterClass||profile.face!=(foreign?6:4)||profile.hair!=(foreign?8:7)||profile.revivalId||profile.guildId||profile.guildAssociated||profile.guildTrailer.id||profile.guildTrailer.hasSnapshot||profile.guild.guildId||p.level!=2||p.specialty||p.contribution||p.combatRole!=(foreign?255:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||p.currentHp!=(foreign?77u:149u)||p.currentMp!=(foreign?88u:157u)||p.propertyPoints!=(foreign?0:17)||p.skillPoints!=(foreign?5:7)||p.killed||p.map||p.x!=(foreign?x+32:x)||p.y!=y||p.z)return fail();
    const auto wallet=foreign||!expected.money?0u:expected.fresh?(finished?fresh:0u):mergeIid;
    if(profile.GeneralState()||profile.transientState||profile.magicState||profile.extendedMagicState||profile.knockedOut||profile.revivalPending||profile.deleting||!profile.stateMarkers.Empty()||!profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.weapon.twoHandedItemId||profile.currencyItemId!=wallet||profile.pendingMentorMoney||profile.modifiersActive||profile.ornament.occupancy||!profile.armorModifierCorrections.empty()||!profile.statRespec.effects.empty()||profile.pairedPvp.identifier||profile.pairedPvp.partner||std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t value){return value!=0;}))return fail();
    const auto rows=Items(mode,finished,fresh,foreign);if(profile.inventory.size()!=rows.size())return fail();
    for(const auto& item:profile.inventory){
        const auto found=std::find_if(rows.begin(),rows.end(),[&](const Item& row){return row.iid==item.id;});if(found==rows.end())return fail();
        if(item.index!=found->index||item.prefix!=found->prefix||item.prefixResolved!=(found->prefix==7)||item.info!=found->info||item.quantity!=found->quantity||item.version!=found->details[2]||!item.stackable||item.currency!=(found->index==31)||item.weapon.present||item.armor.present||item.ornament||item.awaitingClaimReadback||item.invalidated)return fail();
    }
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);encoded.resize(mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size()));Bytes body{static_cast<std::uint8_t>(rows.size())};
    for(const auto& row:rows){const auto bytes=Row(row);body.insert(body.end(),bytes.begin(),bytes.end());}return encoded==Frame(4,body)||fail();
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& mode,std::uint32_t fresh){return MatchesProfile(profile,foreign,mode,true,fresh);}
bool MatchesSelection(const mainsvrt::CharacterProfile& profile,unsigned ordinal,const std::string& mode,std::uint32_t fresh){return ordinal<2&&MatchesProfile(profile,false,mode,ordinal==1,fresh);}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const std::string& profile,bool finished,std::uint32_t fresh){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("rewardboxa",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve reward box account"))return false;}
    auto roster=CharacterRecord(pid,"RewardBoxA",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select)||!Expect(viewer,Inventory(profile,finished,fresh),"full box inventory")||!Expect(viewer,Snapshot(),"complete57-byte box properties"))return false;
    const auto position=viewer.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"actual box saved position/calendar/map");
}
bool Selector(MonsterViewer& viewer,std::uint8_t opcode,std::uint8_t selector,const char* stage){Capture(stage,Frame(opcode,Bytes{selector}));return viewer.Send(opcode,Bytes{selector});}
} // namespace reward_boxes_live

bool DriveLiveRewardBoxes(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool(std::uint32_t,bool)>& checkpoint,const std::string& profile){
    namespace box=reward_boxes_live;
    if(!CheckStep(box::Valid(profile),"select independent reward box SQL profile"))return false;const auto expected=box::Expected(profile);
    MonsterViewer viewer{"RewardBoxA","rewardboxa",box::pid,box::uid,false,2};viewer.x=box::x;viewer.y=box::y;viewer.z=0;
    if(!box::LoadViewer(port,auth,viewer,profile,false,0)||!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&box::appearance,0,0,box::y)||!box::Expect(viewer,Frame(28,Bytes{0}),"normal box world entry"))return false;
    if(!box::Selector(viewer,expected.opcode,expected.selector,"unarmed request")||!player_combat_live::Fence(viewer,1)||!box::Selector(viewer,expected.opcode,2,"arm only")||!player_combat_live::Fence(viewer,1))return false;
    // Existing test hook only, one recipe RNG word, literal band from PE.
    listener.SeedHandshake(expected.seed);
    if(!box::Selector(viewer,expected.opcode,expected.selector,"armed opening")||!box::Quantity(viewer,box::sourceIid,expected.sourceQuantity-1,9,"source reason9 precedes reward"))return false;
    std::uint32_t fresh=0;
    if(expected.fresh){
        const auto frame=viewer.Read();box::Capture("fresh full reward",frame);fresh=frame.size()==18?ReadNumber(frame,3):0;
        const auto rows=box::Items(profile,true,fresh);const auto reward=std::find_if(rows.begin(),rows.end(),[&](const box::Item& item){return item.iid==fresh;});
        if(!CheckStep(fresh>box::foreignIid&&reward!=rows.end()&&frame==Frame(7,box::Row(*reward)),"bind exact PE-band fresh General/Money row, prefix0/Version0"))return false;
    }else if(!box::Quantity(viewer,box::mergeIid,(expected.money?500u:7u)+expected.amount,2,"reason2 merge into existing prefix/version/info sentinel"))return false;
    if(!player_combat_live::Fence(viewer,1)||!box::Selector(viewer,expected.opcode,expected.selector,"authorization cleared repeat")||!player_combat_live::Fence(viewer,1)||!checkpoint(fresh,false)||!player_combat_live::Logout(viewer,auth)||!checkpoint(fresh,true))return false;
    MonsterViewer reloaded{"RewardBoxA","rewardboxa",box::pid,box::uid,false,2};reloaded.x=box::x;reloaded.y=box::y;reloaded.z=0;
    return box::LoadViewer(port,auth,reloaded,profile,true,fresh)&&player_combat_live::Logout(reloaded,auth)&&CheckStep(listener.WorldPopulation()==0,"box real loaded-only reload save1/Auth2 and no extra save");
}
