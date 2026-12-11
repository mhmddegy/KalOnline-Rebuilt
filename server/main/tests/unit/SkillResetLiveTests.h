#pragma once

#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

// Include after PlayerCombatLiveTests.h. These four independent SQL catalogs
// retain the accepted Original gameplay inputs; backend reads are additional
// observations, never substitutes for the normal client selection/reload.
namespace skill_reset_live {
constexpr std::uint32_t uid=9500,pid=8581,foreignUid=9501,foreignPid=8582;
constexpr std::uint32_t itemId=970200,foreignItemId=970239,x=19456,y=7168;
constexpr std::uint32_t ownBefore=0x7fff2700u,otherBefore=0x7fff2701u;
constexpr std::uint32_t ownAfter=0x7fff2702u,otherAfter=0x7fff2703u,fence=0x7fff2704u;
using player_combat_live::Id;
struct Skill { std::uint8_t index,rank; };
bool ValidProfile(const std::string& profile){return profile=="bulk"||profile=="fallback"||profile=="cascade"||profile=="baseline4";}
std::uint16_t Index(const std::string& profile){return profile=="bulk"?661:profile=="fallback"?502:362;}
std::uint32_t Quantity(const std::string& profile,bool finished){return (profile=="fallback"?1u:2u)-(finished?1u:0u);}
std::uint16_t Points(const std::string& profile,bool finished){return !finished?5:profile=="cascade"?14:profile=="baseline4"?7:8;}
std::vector<Skill> Skills(const std::string& profile,bool finished,bool foreign=false){
    if(foreign)return {{17,4},{62,7}};
    if(profile=="cascade")return finished?std::vector<Skill>{}:std::vector<Skill>{{3,2},{7,3},{13,4}};
    if(profile=="baseline4")return {{4,static_cast<std::uint8_t>(finished?1:3)}};
    return finished?std::vector<Skill>{{1,2}}:std::vector<Skill>{{0,3},{1,2}};
}
Bytes Item(const std::string& profile,bool finished,bool foreign=false,bool database=false){
    const auto quantity=foreign?19u:Quantity(profile,finished);if(!quantity)return {};
    Bytes row;const auto iid=foreign?foreignItemId:itemId;const auto index=foreign?362:Index(profile);
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(foreign?7:0);AppendNumber(row,foreign?200:136);AppendNumber(row,quantity);
    if(database){if(foreign)row.insert(row.end(),{13,12,222,1,2,3,4,1,6,7,8});else{row.insert(row.end(),{0,0,197});row.insert(row.end(),8,0);}}
    return row;
}
Bytes Inventory(const std::string& profile,bool finished){
    auto row=Item(profile,finished);Bytes body{static_cast<std::uint8_t>(row.empty()?0:1)};body.insert(body.end(),row.begin(),row.end());return Frame(4,body);
}
Bytes Snapshot(const std::string& profile,bool finished){
    // Literal full57B accepted Original property66, including signed magic words.
    Bytes packet{57,0,66,0,0,0,0,0,60,1,1,1,5,149,0,149,0,157,0,157,0,16,0,1,0,0,0,0,0,0,0,0,0,0,0,0,21,0,33,0,252,255,253,255,17,0,5,0,0,0,0,0,0,0,0,0,0};
    const auto points=Points(profile,finished);packet[46]=static_cast<std::uint8_t>(points);packet[47]=static_cast<std::uint8_t>(points>>8);return packet;
}
void Capture(const char* direction,const char* stage,const Bytes& bytes){
    std::ofstream file("skill-reset-live-wire.txt",std::ios::app);file<<GetTickCount64()<<' '<<direction<<' '<<stage<<' ';
    constexpr char hex[]="0123456789ABCDEF";for(auto b:bytes)file<<hex[b>>4]<<hex[b&15];file<<'\n';
}
bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* stage){
    const auto actual=viewer.Read();Capture("S2C",stage,actual);
    if(actual!=expected){std::fprintf(stderr,"Skill reset %s expected:",stage);for(auto b:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(b));
        std::fputs(" actual:",stderr);for(auto b:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(b));std::fputc('\n',stderr);}
    return CheckStep(actual==expected,stage);
}
bool MatchSkills(const std::vector<mainsvrt::protocol::PersistedSkill>& actual,const std::string& profile,bool finished,bool foreign=false){
    const auto expected=Skills(profile,finished,foreign);if(actual.size()!=expected.size())return false;
    for(const auto& value:expected)if(std::count_if(actual.begin(),actual.end(),[&](const mainsvrt::protocol::PersistedSkill& row){return row.index==value.index&&row.level==value.rank;})!=1)return false;
    return true; // F5 SELECT TOP84 has no ORDER BY; identity/rank/count are exact.
}
bool SkillSnapshot(MonsterViewer& viewer,const std::string& profile,bool finished){
    const auto expected=Skills(profile,finished);if(expected.empty())return true; // Original omits empty16.
    const auto frame=viewer.Read();Capture("S2C","unordered exact persisted16",frame);
    if(frame.size()!=4+2*expected.size()||frame[2]!=16||static_cast<std::size_t>(frame[0]|(static_cast<unsigned>(frame[1])<<8))!=frame.size()||static_cast<std::size_t>(frame[3])!=expected.size())return CheckStep(false,"exact skill16 shape/count");
    std::vector<mainsvrt::protocol::PersistedSkill> decoded;
    for(std::size_t at=4;at<frame.size();at+=2)decoded.push_back({frame[at],frame[at+1]});
    return CheckStep(MatchSkills(decoded,profile,finished),"exact persisted skill indices/ranks without unordered SQL row-order assumption");
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& mode,bool finished=true){
    if(!ValidProfile(mode))return false;const auto& p=profile.properties;
    const bool scalar=profile.name==(foreign?"SkillForeign":"SkillResetA")&&!profile.characterClass&&profile.face==(foreign?6:4)&&profile.hair==(foreign?8:7)&&!profile.revivalId&&
        !profile.guildId&&!profile.guildAssociated&&!profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot&&!profile.guild.guildId&&p.level==2&&!p.specialty&&!p.contribution&&
        p.combatRole==(foreign?255:0)&&p.experience==(foreign?17u:0u)&&p.rage==(foreign?9u:0u)&&p.strength==60&&p.health==1&&p.intelligence==1&&p.wisdom==1&&p.dexterity==5&&
        p.currentHp==(foreign?77u:149u)&&p.currentMp==(foreign?88u:157u)&&p.propertyPoints==(foreign?0:17)&&p.skillPoints==(foreign?5:Points(mode,finished))&&
        !p.killed&&!p.map&&p.x==(foreign?x+32:x)&&p.y==y&&!p.z;
    if(!scalar||!MatchSkills(profile.skills,mode,finished,foreign))return false;
    if(profile.GeneralState()||profile.transientState||profile.magicState||profile.extendedMagicState||profile.knockedOut||profile.revivalPending||profile.deleting||!profile.stateMarkers.Empty()||
       !profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.weapon.twoHandedItemId||profile.currencyItemId||profile.pendingMentorMoney||
       profile.modifiersActive||profile.ornament.occupancy||!profile.armorModifierCorrections.empty()||!profile.statRespec.effects.empty()||profile.pairedPvp.identifier||profile.pairedPvp.partner||
       std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return iid!=0;}))return false;
    const auto quantity=foreign?19u:Quantity(mode,finished);if(profile.inventory.size()!=(quantity?1u:0u))return false;if(!quantity)return true;
    const auto& item=profile.inventory.front();return item.id==(foreign?foreignItemId:itemId)&&item.index==(foreign?362:Index(mode))&&item.prefix==(foreign?7:0)&&item.prefixResolved==foreign&&
        item.info==(foreign?200u:136u)&&item.quantity==quantity&&item.version==(foreign?222:197)&&item.stackable&&!item.currency&&!item.weapon.present&&!item.armor.present&&!item.ornament&&!item.awaitingClaimReadback;
}
bool MatchesSelection(const mainsvrt::CharacterProfile& profile,unsigned ordinal,const std::string& mode){
    return ordinal<2&&MatchesReadback(profile,false,mode,ordinal==1);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const std::string& profile,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("skillreset",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve skill reset account"))return false;}
    auto roster=CharacterRecord(pid,"SkillResetA",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select)||
       !SkillSnapshot(viewer,profile,finished)||!Expect(viewer,Inventory(profile,finished),"complete scroll inventory")||!Expect(viewer,Snapshot(profile,finished),"full57B66 raw attributes, PU17 and exact SU"))return false;
    const auto position=viewer.Read();Capture("S2C","saved position/calendar",position);
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"actual saved position and bounded calendar/map");
}
// Configuration producer for the new catalog; keep normal global symbol/prefix
// definitions and baseline service NPCs intact. No62: Country1 -> s_nEvent1.
std::string Definitions(const std::string& profile){
    if(!ValidProfile(profile))return {};
    std::string result;
    for(const auto index:{661,362,502})result+="(item (name 2) (index "+std::to_string(index)+") (class general etc) (plural 1) (country 1))\n";
    return result;
}
std::string SkillDefinitions(const std::string& profile){
    if(!ValidProfile(profile))return {};
    std::string result;for(const auto& value:Skills(profile,false)){
        const auto flag=profile=="baseline4"?0:profile=="cascade"?(value.index==3?1:0):(value.index==0?1:0);
        const auto mp=value.index==1?10:0;
        result+="(skill (class 0) (index "+std::to_string(value.index)+") (limit 0 0 0 0) (maxlevel 10) (mp "+std::to_string(mp)+") (redistribute "+std::to_string(flag)+"))\n";
    }return result;
}
} // namespace skill_reset_live

bool DriveLiveSkillReset(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool(bool)>& checkpoint,const std::string& profile){
    namespace reset=skill_reset_live;if(!CheckStep(reset::ValidProfile(profile),"four independent skill reset SQL profiles"))return false;
    MonsterViewer viewer{"SkillResetA","skillreset",reset::pid,reset::uid,false,2};viewer.x=reset::x;viewer.y=reset::y;viewer.z=0;
    if(!reset::Load(port,auth,viewer,profile,false))return false;const SceneAppearance appearance{0,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,reset::y)||!reset::Expect(viewer,Frame(28,Bytes{0}),"ordinary skill reset entry"))return false;
    const bool bulk=profile=="bulk";const auto index=static_cast<std::uint8_t>(profile=="cascade"?3:profile=="baseline4"?4:0);
    const Bytes payload=bulk?Bytes{}:Bytes{index};const auto opcode=static_cast<std::uint8_t>(bulk?60:75);const auto logical=Frame(opcode,payload);
    const Bytes literal=bulk?Bytes{3,0,60}:Bytes{4,0,75,index};if(!CheckStep(logical==literal,"literal complete3-byte60 or4-byte75 before send"))return false;
    reset::Capture("C2S","reset request",logical);if(!viewer.Send(opcode,payload))return false;
    auto quantity=reset::Id(reset::itemId);AppendNumber(quantity,reset::Quantity(profile,true));quantity.push_back(9);
    if(!reset::Expect(viewer,Frame(9,quantity),"source debit reason9 first"))return false;
    const auto targets=profile=="cascade"?std::vector<unsigned>{13,7,3}:std::vector<unsigned>{index};
    auto points=5u;for(const auto target:targets){
        const auto old=reset::Skills(profile,false);const auto found=std::find_if(old.begin(),old.end(),[&](const reset::Skill& skill){return skill.index==target;});
        if(found==old.end())return false;points+=found->rank-(target==4?1u:0u);Bytes value{24};AppendNumber(value,points,2);
        if(!reset::Expect(viewer,Frame(69,value),"exact ordered SU69 before reset11")||!reset::Expect(viewer,Frame(11,Bytes{static_cast<std::uint8_t>(target),0}),"reset11mode0 distinct from persisted rank"))return false;
    }
    if(bulk){auto action=reset::Id(viewer.worldId);action.push_back(29);
        if(!reset::Expect(viewer,Frame(68,Bytes{110,0}),"bulk110/0 after resets")||!reset::Expect(viewer,Frame(73,action),"literal boundactor bulk29"))return false;}
    if(!player_combat_live::Fence(viewer,1))return false;
    std::fputs("Skill reset checkpoint BEFORE retirement: actual Data1 Skill/SU/Item, no Data2 can mask22\n",stderr);
    if(!checkpoint(false)||!player_combat_live::Logout(viewer,auth))return false;
    std::fputs("Skill reset checkpoint AFTER one retirement save and before actual loaded-only reload\n",stderr);
    if(!checkpoint(true))return false;
    MonsterViewer reload{"SkillResetA","skillreset",reset::pid,reset::uid,false,2};reload.x=reset::x;reload.y=reset::y;reload.z=0;
    return reset::Load(port,auth,reload,profile,true)&&player_combat_live::Logout(reload,auth)&&CheckStep(listener.WorldPopulation()==0,"skill reset Auth2, one entered save, actual loaded-only reload");
}
