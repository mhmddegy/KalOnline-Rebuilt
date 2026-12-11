#pragma once

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

// New-file SQL preparation only. Include after PlayerCombatLiveTests.h and
// PlayerTradeLiveTests.h/common MonsterViewer/WorldFixtureLoad helpers.
namespace item_enforce_mix_live {
constexpr std::uint32_t uid=9440,pid=8651,foreignUid=9442,foreignPid=8653;
constexpr std::uint32_t firstIid=850000,walletIid=850005,foreignIid=850039,x=18432,y=7168;
constexpr std::uint32_t ownReadback=0x7fff2900u,otherReadback=0x7fff2901u,fence=0x7fff2902u,ownAfter=0x7fff2903u,otherAfter=0x7fff2904u;
constexpr SceneAppearance appearance{0,4,7};
using player_trade_live::Id;
bool Success(const std::string& profile){return profile.find("-success")!=std::string::npos;}
unsigned Mode(const std::string& profile){return profile.find("mix-")==0?1u:profile.find("alternate-")==0?2u:0u;}
bool Valid(const std::string& profile){return profile=="enhancement"||profile=="enforce-success"||profile=="enforce-failure"||profile=="mix-success"||profile=="mix-failure"||profile=="alternate-success"||profile=="alternate-failure";}
struct Item {
    std::uint32_t iid;std::uint16_t index;std::uint32_t info,quantity;bool gear;
    std::array<std::uint8_t,11> details{};
};
std::vector<Item> Items(const std::string& profile,bool finished,std::uint32_t fresh,bool foreign=false){
    if(foreign){Item row{foreignIid,61040,200,19,true,{}};row.details={{13,12,222,1,2,3,4,1,6,7,8}};return {row};}
    if(profile=="enhancement"){
        std::vector<Item> rows{{firstIid,61040,0,1,true,{}},{firstIid+1,517,0,finished?1u:2u,false,{}},{walletIid,31,0,finished?3500u:5000u,false,{}}};
        rows[0].details[0]=rows[0].details[1]=100;rows[0].details[3]=1;
        if(finished)rows[0].details[9]=1;
        return rows;
    }
    const auto mode=Mode(profile);const bool success=Success(profile);
    std::vector<Item> rows{{firstIid,61040,mode==2?0x100000u:0u,1,true,{}},{firstIid+1,906,0,1000,false,{}},
        {firstIid+2,61041,0,1,true,{}},{firstIid+3,static_cast<std::uint16_t>(mode==2?904:895),0,2,false,{}}};
    rows[0].details[0]=rows[0].details[1]=rows[2].details[0]=rows[2].details[1]=100;
    if(mode)rows.push_back({firstIid+4,static_cast<std::uint16_t>(mode==2?895:896),0,2,false,{}});
    rows.push_back({walletIid,31,0,1000000,false,{}});
    if(finished){
        const auto find=[&](std::uint32_t iid)->Item&{return *std::find_if(rows.begin(),rows.end(),[&](const Item& item){return item.iid==iid;});};
        find(walletIid).quantity-=mode==1?70000:30000;find(firstIid+3).quantity=1;if(mode)find(firstIid+4).quantity=1;
        if(!success)find(firstIid).details[1]=95;
        else{
            find(firstIid+1).quantity=999;
            rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const Item& row){return row.iid==firstIid+2;}),rows.end());
            if(mode==1){
                rows.erase(std::remove_if(rows.begin(),rows.end(),[&](const Item& row){return row.iid==firstIid;}),rows.end());
                if(fresh){Item reward{fresh,769,0,1,true,{}};reward.details[0]=reward.details[1]=100;rows.push_back(reward);}
            }else find(firstIid).info=mode==2?0x120000u:0x80100u;
        }
    }
    std::sort(rows.begin(),rows.end(),[](const Item&a,const Item&b){return a.iid<b.iid;});return rows;
}
Bytes Row(const Item& item,bool database=false){
    Bytes bytes;
    if(database){AppendNumber(bytes,item.index,2);AppendNumber(bytes,item.iid);}else{AppendNumber(bytes,item.iid);AppendNumber(bytes,item.index,2);}
    bytes.push_back(0);AppendNumber(bytes,item.info);AppendNumber(bytes,item.quantity);
    if(database||item.gear)bytes.insert(bytes.end(),item.details.begin(),item.details.end());return bytes;
}
WorldFixtureLoad Load(const std::string& profile,bool finished=false,std::uint32_t fresh=0){
    WorldFixtureLoad load;const auto rows=Items(profile,finished,fresh);load.databaseRows={static_cast<std::uint8_t>(rows.size())};load.clientRows=load.databaseRows;
    for(const auto& item:rows){const auto db=Row(item,true),client=Row(item);load.databaseRows.insert(load.databaseRows.end(),db.begin(),db.end());load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());}return load;
}
Bytes Inventory(const std::string& profile,bool finished,std::uint32_t fresh){return Frame(4,Load(profile,finished,fresh).clientRows);}
const char* Definitions(const std::string& profile){
    if(profile=="enhancement")return "(item (name 2) (index 61040) (class weapon sword) (level 40) (limit knight 1) (range 1) (endurance 100) (specialty (hit 1000) (attack -1 -13) (magic 6 9) (aspeed 1000)) (country 1))\n"
        "(item (name 3) (index 517) (class general etc) (plural 1) (country 1))\n";
    // Append these to the existing catalog after removing any same-index test
    // definitions. Its existing Money31 remains unchanged. Prefix0 MUST be absent.
    return "(item (name 2) (index 61040) (class weapon sword) (level 40) (limit knight 1) (endurance 100) (country 1))\n"
        "(item (name 3) (index 61041) (class defense helmet) (level 42) (limit knight 1) (endurance 100) (country 1))\n"
        "(item (name 2) (index 906) (class general etc) (plural 1) (country 1))\n"
        "(item (name 2) (index 895) (class general etc) (plural 1) (country 1))\n"
        "(item (name 3) (index 896) (class general etc) (plural 1) (country 1))\n"
        "(item (name 2) (index 904) (class general etc) (plural 1) (country 1))\n"
        "(item (name 3) (index 905) (class general etc) (plural 1) (country 1))\n"
        "(item (name 2) (index 769) (class weapon sword) (level 40) (limit knight 1) (endurance 100) (country 1))\n";
}
void Capture(const char* stage,const Bytes& bytes){
    std::ofstream stream("item-enforce-mix-live-wire.txt",std::ios::app);stream<<stage<<' ';constexpr char hex[]="0123456789ABCDEF";
    for(const auto byte:bytes)stream<<hex[byte>>4]<<hex[byte&15];stream<<'\n';
}
bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* stage){
    const auto actual=viewer.Read();Capture(stage,actual);
    if(actual!=expected){std::fprintf(stderr,"Item recipe %s expected:",stage);for(auto byte:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(byte));std::fputs(" actual:",stderr);for(auto byte:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(byte));std::fputc('\n',stderr);}
    return CheckStep(actual==expected,stage);
}
bool Debit(MonsterViewer& viewer,std::uint32_t iid,std::uint32_t quantity){auto body=Id(iid);AppendNumber(body,quantity);body.push_back(9);return Expect(viewer,Frame(9,body),"reason9 exact quantity/deletion");}
bool MatchesProfile(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& mode,bool finished,std::uint32_t fresh){
    const auto& p=profile.properties;
    const auto fail=[&]{std::fprintf(stderr,"Item recipe readback %s foreign%d finished%d fresh%u rows%zu HP%u MP%u role%d currency%u\n",mode.c_str(),foreign,finished,fresh,profile.inventory.size(),p.currentHp,p.currentMp,p.combatRole,profile.currencyItemId);return false;};
    if(!Valid(mode)||profile.name!=(foreign?"RecipeForeign":"RecipeOwner")||profile.characterClass||profile.face!=(foreign?6:4)||profile.hair!=(foreign?8:7)||profile.revivalId||profile.guildId||profile.guildAssociated||profile.guildTrailer.id||profile.guildTrailer.hasSnapshot||profile.guild.guildId||
       p.level!=2||p.specialty||p.contribution||p.combatRole!=(foreign?255:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||p.currentHp!=(foreign?77u:149u)||p.currentMp!=(foreign?88u:157u)||p.propertyPoints||p.skillPoints!=(foreign?5:0)||p.killed||p.map||p.x!=(foreign?x+64:x)||p.y!=y||p.z)return fail();
    if(profile.GeneralState()||profile.transientState||profile.magicState||profile.extendedMagicState||profile.knockedOut||profile.revivalPending||profile.deleting||!profile.stateMarkers.Empty()||!profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.weapon.twoHandedItemId||profile.currencyItemId!=(foreign?0u:walletIid)||profile.pendingMentorMoney||profile.modifiersActive||profile.ornament.occupancy||!profile.armorModifierCorrections.empty()||!profile.statRespec.effects.empty()||profile.pairedPvp.identifier||profile.pairedPvp.partner||std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t value){return value!=0;}))return fail();
    const auto expected=Items(mode,finished,fresh,foreign);if(profile.inventory.size()!=expected.size())return fail();
    for(const auto& item:profile.inventory){
        const auto it=std::find_if(expected.begin(),expected.end(),[&](const Item& row){return row.iid==item.id;});if(it==expected.end())return fail();
        const bool armor=it->index==61041;
        if(item.index!=it->index||item.info!=it->info||item.quantity!=it->quantity||item.prefix||item.prefixResolved||item.version!=it->details[2]||item.stackable==it->gear||item.currency!=(it->index==31)||item.weapon.present!=(it->gear&&!armor)||item.armor.present!=armor||item.ornament||item.awaitingClaimReadback||item.invalidated)return fail();
    }
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);encoded.resize(mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size()));
    Bytes body{static_cast<std::uint8_t>(expected.size())};for(const auto& row:expected){const auto bytes=Row(row);body.insert(body.end(),bytes.begin(),bytes.end());}
    return encoded==Frame(4,body)||fail();
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& mode,std::uint32_t fresh){return MatchesProfile(profile,foreign,mode,true,fresh);}
bool MatchesSelection(const mainsvrt::CharacterProfile& profile,unsigned ordinal,const std::string& mode,std::uint32_t fresh){return ordinal<2&&MatchesProfile(profile,false,mode,ordinal==1,fresh);}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const std::string& profile,bool finished,std::uint32_t fresh){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("recipeacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve recipe account"))return false;}
    auto roster=CharacterRecord(pid,"RecipeOwner",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select)||!Expect(viewer,Inventory(profile,finished,fresh),"full actual inventory")||!Expect(viewer,player_trade_live::Snapshot(),"neutral complete57-byte properties"))return false;
    const auto position=viewer.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"actual recipe saved position/calendar/map");
}
} // namespace item_enforce_mix_live

bool DriveLiveItemEnforceMix(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool(std::uint32_t,bool)>& checkpoint,const std::string& profile){
    namespace recipe=item_enforce_mix_live;
    if(!CheckStep(recipe::Valid(profile),"select independent recipe SQL catalog"))return false;
    MonsterViewer viewer{"RecipeOwner","recipeacct",recipe::pid,recipe::uid,false,2};viewer.x=recipe::x;viewer.y=recipe::y;viewer.z=0;
    if(!recipe::LoadViewer(port,auth,viewer,profile,false,0)||!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&recipe::appearance,0,0,recipe::y)||!recipe::Expect(viewer,Frame(28,Bytes{0}),"normal recipe world entry")||!player_combat_live::Fence(viewer,1))return false;
    if(profile=="enhancement"){
        Bytes request{1};AppendNumber(request,recipe::firstIid);
        if(!viewer.Send(91,request))return false;
        auto debit=recipe::Id(recipe::firstIid+1);AppendNumber(debit,1);debit.push_back(46);
        auto afterMaterial=recipe::Items(profile,false,0)[0];afterMaterial.details[10]=1;
        if(!recipe::Expect(viewer,Frame(9,debit),"material debit reason46")||!recipe::Expect(viewer,Frame(92,recipe::Row(afterMaterial)),"enhancement rate1 full row"))return false;
        request[0]=2;
        if(!viewer.Send(91,request))return false;
        debit=recipe::Id(recipe::walletIid);AppendNumber(debit,3500);debit.push_back(47);
        if(!recipe::Expect(viewer,Frame(9,debit),"Money debit reason47")||!recipe::Expect(viewer,Frame(92,recipe::Row(recipe::Items(profile,true,0)[0])),"enhancement level1 rate0 full row"))return false;
        if(!player_combat_live::Fence(viewer,1)||!checkpoint(0,false)||!player_combat_live::Logout(viewer,auth)||!checkpoint(0,true))return false;
        MonsterViewer reloaded{"RecipeOwner","recipeacct",recipe::pid,recipe::uid,false,2};reloaded.x=recipe::x;reloaded.y=recipe::y;reloaded.z=0;
        return recipe::LoadViewer(port,auth,reloaded,profile,true,0)&&player_combat_live::Logout(reloaded,auth)&&CheckStep(listener.WorldPopulation()==0,"enhancement loaded-only cold reload");
    }
    const auto mode=recipe::Mode(profile);const bool success=recipe::Success(profile);
    // Existing shared RNG test hook: seed7 draws9<=10; seed9 draws95 then loss5.
    // No new RNG replacement or Original random-stream identity claim.
    listener.SeedHandshake(success?7u:9u);
    Bytes request{static_cast<std::uint8_t>(mode)};for(unsigned i=0;i<(mode?5u:4u);++i)AppendNumber(request,recipe::firstIid+i);
    recipe::Capture("C2S98",Frame(98,request));if(!viewer.Send(98,request))return false;
    std::uint32_t fresh=0;
    if(!success){
        if(!recipe::Debit(viewer,recipe::walletIid,mode==1?930000:970000)||!recipe::Debit(viewer,recipe::firstIid+3,1)||(mode&&!recipe::Debit(viewer,recipe::firstIid+4,1)))return false;
        if(mode!=1&&!recipe::Expect(viewer,Frame(68,Bytes{138,1}),"enforce failure before endurance"))return false;
        auto endurance=recipe::Id(recipe::firstIid);endurance.push_back(95);if(!recipe::Expect(viewer,Frame(91,endurance),"failure exact surviving endurance95"))return false;
        if(mode==1&&!recipe::Expect(viewer,Frame(68,Bytes{138,1}),"mix failure after endurance"))return false;
    }else{
        if(!recipe::Debit(viewer,recipe::firstIid+1,999)||!recipe::Debit(viewer,recipe::firstIid+2,0))return false;
        if(mode==1){
            if(!recipe::Debit(viewer,recipe::firstIid+3,1)||!recipe::Debit(viewer,recipe::firstIid+4,1)||!recipe::Debit(viewer,recipe::walletIid,930000))return false;
            const auto added=viewer.Read();recipe::Capture("mix full reward",added);fresh=added.size()==29?ReadNumber(added,3):0;
            auto expected=recipe::Items(profile,true,fresh);const auto reward=std::find_if(expected.begin(),expected.end(),[&](const recipe::Item& item){return item.iid==fresh;});
            if(!CheckStep(fresh>recipe::foreignIid&&reward!=expected.end()&&added==Frame(7,recipe::Row(*reward)),"bind actual full29-byte weapon769 reward")||!recipe::Debit(viewer,recipe::firstIid,0))return false;
        }else{
            if(!recipe::Debit(viewer,recipe::walletIid,970000)||!recipe::Debit(viewer,recipe::firstIid+3,1)||(mode&&!recipe::Debit(viewer,recipe::firstIid+4,1)))return false;
            const auto expected=recipe::Items(profile,true,0);if(!recipe::Expect(viewer,Frame(92,recipe::Row(expected[0])),"success full29-byte target92"))return false;
        }
    }
    if(!player_combat_live::Fence(viewer,1)||!checkpoint(fresh,false)||!player_combat_live::Logout(viewer,auth)||!checkpoint(fresh,true))return false;
    MonsterViewer reloaded{"RecipeOwner","recipeacct",recipe::pid,recipe::uid,false,2};reloaded.x=recipe::x;reloaded.y=recipe::y;reloaded.z=0;
    return recipe::LoadViewer(port,auth,reloaded,profile,true,fresh)&&player_combat_live::Logout(reloaded,auth)&&CheckStep(listener.WorldPopulation()==0,"recipe actual loaded-only reload: save1/Auth2, no extra save");
}
