#pragma once

// Include after PlayerCombatLiveTests.h/common world, ground and item helpers.
// SQL adds diagnostic reads before retirement; the three Original wire cases
// remain separately image-bound in stat-respec-original-runtime.json.
namespace stat_respec_live {
constexpr std::uint32_t uid=9480,pid=8561,foreignUid=9481,foreignPid=8562;
constexpr std::uint32_t itemId=960100,foreignItemId=960139,x=19456,y=7168;
constexpr std::uint32_t ownReadback=0x7fff1d00u,otherReadback=0x7fff1d01u,fence=0x7fff1d02u;
using item_operation57_session::Id;
bool Resets(const std::string& profile){return profile!="none";}
std::uint16_t Index(const std::string& profile){return profile=="501"?501:361;}
std::uint32_t Quantity(const std::string& profile,bool finished){return profile=="none"||(finished&&profile=="501")?0u:profile=="361"?(finished?1u:2u):1u;}
Bytes Row(const std::string& profile,bool finished,bool foreign=false,bool database=false){
    const auto iid=foreign?foreignItemId:itemId;const auto index=foreign?361:Index(profile);const auto quantity=foreign?19u:Quantity(profile,finished);
    Bytes row;if(!quantity)return row;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(foreign?7:0);AppendNumber(row,foreign?200:136);AppendNumber(row,quantity);
    if(database){
        if(foreign)row.insert(row.end(),{13,12,222,1,2,3,4,1,6,7,8});
        else{row.insert(row.end(),{0,0,197});row.insert(row.end(),8,0);}
    }
    return row;
}
WorldFixtureLoad Load(const std::string& profile,bool finished=false){
    WorldFixtureLoad load;
    const auto database=Row(profile,finished,false,true),client=Row(profile,finished);
    load.databaseRows={static_cast<std::uint8_t>(database.empty()?0:1)};load.databaseRows.insert(load.databaseRows.end(),database.begin(),database.end());
    load.clientRows={static_cast<std::uint8_t>(client.empty()?0:1)};load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());return load;
}
Bytes Snapshot(const std::string& profile,bool finished){
    if(!finished||!Resets(profile)){auto packet=player_combat_live::Snapshot(false,false);packet[44]=17;packet[46]=7;return packet;}
    // Accepted Original full57B66 after reset; all fields are significant.
    Bytes body{0,0,0};AppendNumber(body,0,2);body.insert(body.end(),{18,16,8,8,10});
    for(const auto value:{200,200,173,173,6,3,0})AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);
    for(const auto value:{5,11,1,3,10,7})AppendNumber(body,value,2);
    body.insert(body.end(),{0,0,0,0,1});AppendNumber(body,0);return Frame(66,body);
}
bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* stage){
    const auto actual=viewer.Read();
    if(actual!=expected){std::fprintf(stderr,"Stat respec %s expected:",stage);for(auto value:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(value));
        std::fputs(" actual:",stderr);for(auto value:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(value));std::fputc('\n',stderr);}
    return CheckStep(actual==expected,stage);
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& mode,bool finished=true){
    const bool reset=!foreign&&finished&&Resets(mode);const auto& p=profile.properties;
    const bool scalar=profile.name==(foreign?"RespecForeign":"RespecFixture")&&!profile.characterClass&&profile.face==(foreign?6:4)&&profile.hair==(foreign?8:7)&&!profile.revivalId&&
        !profile.guildId&&!profile.guildAssociated&&!profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot&&!profile.guild.guildId&&p.level==2&&!p.specialty&&!p.contribution&&
        p.combatRole==(foreign?255:0)&&p.experience==(foreign?17u:0u)&&p.rage==(foreign?9u:0u)&&p.strength==(reset?18:60)&&p.health==(reset?16:1)&&
        p.intelligence==(reset?8:1)&&p.wisdom==(reset?8:1)&&p.dexterity==(reset?10:5)&&p.currentHp==(foreign?77u:reset?200u:149u)&&p.currentMp==(foreign?88u:reset?173u:157u)&&
        p.propertyPoints==(foreign?0:reset?10:17)&&p.skillPoints==(foreign?5:7)&&!p.killed&&!p.map&&p.x==(foreign?x+32:x)&&p.y==y&&!p.z;
    if(!scalar){std::fprintf(stderr,"Stat respec readback mode%s foreign%d HP%u MP%u PU%d SU%d attrs%u/%u/%u/%u/%u role%d pos%u/%u/%u\n",mode.c_str(),foreign,p.currentHp,p.currentMp,p.propertyPoints,p.skillPoints,
        static_cast<unsigned>(p.strength),static_cast<unsigned>(p.health),static_cast<unsigned>(p.intelligence),static_cast<unsigned>(p.wisdom),static_cast<unsigned>(p.dexterity),p.combatRole,p.x,p.y,p.z);return false;}
    if(profile.GeneralState()||profile.transientState||profile.magicState||profile.extendedMagicState||profile.knockedOut||profile.revivalPending||profile.deleting||!profile.stateMarkers.Empty()||
       !profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.weapon.twoHandedItemId||profile.currencyItemId||profile.pendingMentorMoney||
       profile.modifiersActive||profile.ornament.occupancy||!profile.armorModifierCorrections.empty()||!profile.statRespec.effects.empty()||profile.pairedPvp.identifier||profile.pairedPvp.partner||
       std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return iid!=0;}))return false;
    const auto quantity=foreign?19u:Quantity(mode,finished);
    if(profile.inventory.size()!=(quantity?1u:0u))return false;
    if(!quantity)return true;
    const auto& item=profile.inventory.front();
    // General skips rich extension fields on load; SQL compares their complete
    // persistent17-field row. Do not invent weapon/armor state for that sentinel.
    return item.id==(foreign?foreignItemId:itemId)&&item.index==(foreign?361:Index(mode))&&item.prefix==(foreign?7:0)&&item.prefixResolved==foreign&&
        item.info==(foreign?200u:136u)&&item.quantity==quantity&&item.version==(foreign?222:197)&&item.stackable&&!item.currency&&!item.weapon.present&&!item.armor.present&&!item.ornament&&!item.awaitingClaimReadback;
}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const std::string& profile,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("respecacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve stat respec account"))return false;}
    auto roster=CharacterRecord(pid,"RespecFixture",0,2);roster.resize(roster.size()-8);
    if(finished&&Resets(profile))roster.insert(roster.end(),{18,16,8,8,10,4,7,0});else roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    const auto inventory=Load(profile,finished);
    if(!Expect(viewer,Frame(4,inventory.clientRows),"full scroll inventory and remaining quantity")||!Expect(viewer,Snapshot(profile,finished),"full57B properties, raw stats and PU/SU"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"stat respec actual saved position/calendar/map");
}
}

bool DriveLiveStatRespec(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& finishBeforeReload,const std::string& profile){
    namespace reset=stat_respec_live;
    if(!CheckStep(profile=="361"||profile=="501"||profile=="none","choose independent stat respec profile"))return false;
    MonsterViewer viewer{"RespecFixture","respecacct",reset::pid,reset::uid,false,2};viewer.x=reset::x;viewer.y=reset::y;viewer.z=0;
    if(!reset::LoadViewer(port,auth,viewer,profile,false))return false;
    const SceneAppearance appearance{0,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,reset::y)||!reset::Expect(viewer,Frame(28,Bytes{0}),"ordinary stat respec world entry")||!viewer.Send(78,{}))return false;
    if(reset::Resets(profile)){
        auto quantity=reset::Id(reset::itemId);AppendNumber(quantity,reset::Quantity(profile,true));quantity.push_back(16);
        if(!reset::Expect(viewer,Frame(9,quantity),"reason16 quantity/deletion first")||!reset::Expect(viewer,Frame(69,Bytes{23,10,0}),"exact5*level points before snapshot")||
           !reset::Expect(viewer,reset::Snapshot(profile,true),"accepted Original complete reset snapshot")||!reset::Expect(viewer,Frame(67,Bytes{59}),"completion59 before immediate persisted readback"))return false;
    }
    if(!player_combat_live::Fence(viewer,1))return false;
    std::fputs("Stat respec checkpoint immediate-save/quiet-control readback before retirement\n",stderr);
    if(!finishBeforeReload()||!player_combat_live::Logout(viewer,auth))return false;
    std::fputs("Stat respec checkpoint retirement save readback before actual loaded-only reload\n",stderr);
    if(!finishBeforeReload())return false;
    MonsterViewer reloaded{"RespecFixture","respecacct",reset::pid,reset::uid,false,2};reloaded.x=reset::x;reloaded.y=reset::y;reloaded.z=0;
    return reset::LoadViewer(port,auth,reloaded,profile,true)&&player_combat_live::Logout(reloaded,auth)&&
        CheckStep(listener.WorldPopulation()==0,"stat respec actual loaded-only reload adds Auth2 and no third save");
}
