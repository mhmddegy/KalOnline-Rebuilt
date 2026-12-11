#pragma once

//Include after common world/player combat helpers. This SQL composition uses
//three accepted normal transitions; the repeated profile performs even then
//odd before one retirement, with independently observed persistence phases.
namespace specialty_change_live {
constexpr std::uint32_t uid=9490,pid=8571,foreignUid=9491,foreignPid=8572;
constexpr std::uint32_t itemId=970100,foreignItemId=970139,x=19456,y=7168;
constexpr std::uint32_t phase1Own=0x7fff1e00u,phase1Other=0x7fff1e01u;
constexpr std::uint32_t phase2Own=0x7fff1e02u,phase2Other=0x7fff1e03u;
constexpr std::uint32_t retiredOwn=0x7fff1e04u,retiredOther=0x7fff1e05u,fence=0x7fff1e06u;
using item_operation57_session::Id;
bool ValidProfile(const std::string& mode){return mode=="archer-even"||mode=="archer-odd"||mode=="archer-repeat";}
unsigned Operations(const std::string& mode){return mode=="archer-repeat"?2u:1u;}
std::uint8_t Selector(const std::string& mode,unsigned completed){return mode=="archer-odd"||(mode=="archer-repeat"&&completed==2)?3:2;}
std::uint8_t LiveSpecialty(const std::string& mode,unsigned completed){return completed&&Selector(mode,completed)==3?11:7;}
std::uint8_t SavedSpecialty(const std::string& mode,unsigned completed,bool retired){
    if(retired)return LiveSpecialty(mode,Operations(mode));
    std::uint8_t value=7;
    for(unsigned step=1;step<=completed;++step)value=static_cast<std::uint8_t>(value|(Selector(mode,step)==3?16:8));
    return value;
}
std::uint32_t ReadbackId(unsigned completed,bool retired,bool foreign){return retired?(foreign?retiredOther:retiredOwn):(phase1Own+2*(completed-1)+(foreign?1u:0u));}
std::string ReadbackFileName(unsigned completed,bool retired,bool foreign){return "specialty-change-readback-"+(retired?std::string("retired"):"phase"+std::to_string(completed))+(foreign?"-foreign-body.bin":"-owner-body.bin");}
Bytes Row(unsigned completed,bool foreign=false,bool database=false){
    const auto quantity=foreign?19u:2u-completed;if(!quantity)return {};
    Bytes row;
    if(database){AppendNumber(row,657,2);AppendNumber(row,foreign?foreignItemId:itemId);}else{AppendNumber(row,foreign?foreignItemId:itemId);AppendNumber(row,657,2);}
    row.push_back(foreign?7:0);AppendNumber(row,foreign?200:136);AppendNumber(row,quantity);
    if(database){if(foreign)row.insert(row.end(),{13,12,222,1,2,3,4,1,6,7,8});else{row.insert(row.end(),{0,0,197});row.insert(row.end(),8,0);}}
    return row;
}
WorldFixtureLoad Load(unsigned completed=0){
    WorldFixtureLoad load;const auto database=Row(completed,false,true),client=Row(completed);
    load.databaseRows={static_cast<std::uint8_t>(database.empty()?0:1)};load.databaseRows.insert(load.databaseRows.end(),database.begin(),database.end());
    load.clientRows={static_cast<std::uint8_t>(client.empty()?0:1)};load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());return load;
}
Bytes Snapshot(std::uint8_t specialty){
    //Accepted Original class2/LV50 complete57B snapshot. Skill30 Health1 adds0.
    Bytes body{specialty,0,0};AppendNumber(body,0,2);body.insert(body.end(),{60,1,1,1,5});
    for(const auto value:{149,981,157,541,16,1,0})AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);
    for(const auto value:{55,81,65532,65533,17,7})AppendNumber(body,value,2);
    body.insert(body.end(),9,0);return Frame(66,body);
}
bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* stage){
    const auto actual=viewer.Read();
    if(actual!=expected){std::fprintf(stderr,"Specialty SQL %s expected:",stage);for(auto b:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(b));
        std::fputs(" actual:",stderr);for(auto b:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(b));std::fputc('\n',stderr);}
    return CheckStep(actual==expected,stage);
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& mode,unsigned completed,bool retired){
    if(!ValidProfile(mode)||completed>Operations(mode))return false;
    const auto& p=profile.properties;const auto expectedGrade=foreign?11:SavedSpecialty(mode,completed,retired);
    const bool scalar=profile.name==(foreign?"OccupationOther":"OccupationA")&&profile.characterClass==2&&profile.face==(foreign?6:4)&&profile.hair==(foreign?8:7)&&!profile.revivalId&&
        !profile.guildId&&!profile.guildAssociated&&!profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot&&!profile.guild.guildId&&p.level==50&&p.specialty==expectedGrade&&!p.contribution&&
        p.combatRole==(foreign?255:0)&&p.experience==(foreign?17u:0u)&&p.rage==(foreign?9u:0u)&&p.strength==60&&p.health==1&&p.intelligence==1&&p.wisdom==1&&p.dexterity==5&&
        p.currentHp==(foreign?77u:149u)&&p.currentMp==(foreign?88u:157u)&&p.propertyPoints==(foreign?0:17)&&p.skillPoints==(foreign?5:7)&&!p.killed&&!p.map&&p.x==(foreign?x+32:x)&&p.y==y&&!p.z;
    if(!scalar){std::fprintf(stderr,"Specialty readback phase%u retired%d foreign%d grade%u expected%u HP%u MP%u PU%d SU%d role%d xyz%u/%u/%u name[%s]\n",completed,retired,foreign,
        static_cast<unsigned>(p.specialty),static_cast<unsigned>(expectedGrade),p.currentHp,p.currentMp,p.propertyPoints,p.skillPoints,p.combatRole,p.x,p.y,p.z,profile.name.c_str());return false;}
    if(profile.GeneralState()||profile.transientState||profile.magicState||profile.extendedMagicState||profile.knockedOut||profile.revivalPending||profile.deleting||!profile.stateMarkers.Empty()||
       !profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.weapon.twoHandedItemId||profile.currencyItemId||profile.pendingMentorMoney||
       profile.modifiersActive||profile.ornament.occupancy||!profile.armorModifierCorrections.empty()||!profile.statRespec.effects.empty()||profile.pairedPvp.identifier||profile.pairedPvp.partner||
       std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t id){return id!=0;}))return false;
    if(profile.skills.size()!=1||profile.skills[0].index!=30||profile.skills[0].level!=(foreign?2:1))return false;
    const auto quantity=foreign?19u:2u-completed;
    if(profile.inventory.size()!=(quantity?1u:0u))return false;if(!quantity)return true;
    const auto& item=profile.inventory.front();
    return item.id==(foreign?foreignItemId:itemId)&&item.index==657&&item.prefix==(foreign?7:0)&&item.prefixResolved==foreign&&item.info==(foreign?200u:136u)&&item.quantity==quantity&&item.version==(foreign?222:197)&&
        item.stackable&&!item.currency&&!item.weapon.present&&!item.armor.present&&!item.ornament&&!item.awaitingClaimReadback;
}
bool MatchesSelection(const mainsvrt::CharacterProfile& profile,unsigned ordinal,const std::string& mode){
    return ordinal<2&&MatchesReadback(profile,false,mode,ordinal?Operations(mode):0,ordinal!=0);
}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const std::string& mode,bool finished){
    const bool scripted=auth!=INVALID_SOCKET;const auto completed=finished?Operations(mode):0u;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("occupationa",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve specialty SQL actor"))return false;}
    auto roster=CharacterRecord(pid,"OccupationA",2,50);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    Bytes hp{5};AppendNumber(hp,149,2);AppendNumber(hp,981,2);const auto inventory=Load(completed);
    if(!Expect(viewer,Frame(69,hp),"loaded zero-add Vitality69 before16")||!Expect(viewer,Frame(16,Bytes{1,30,1}),"unchanged loaded skill30 rank1")||
       !Expect(viewer,Frame(4,inventory.clientRows),"complete owned657 inventory")||!Expect(viewer,Snapshot(LiveSpecialty(mode,completed)),"complete57B actual saved live-grade snapshot"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"specialty saved coordinates/calendar/map");
}
}

bool DriveLiveSpecialtyChange(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool(unsigned)>& immediatePhase,const std::function<bool()>& finishBeforeReload,const std::string& mode){
    namespace specialty=specialty_change_live;
    if(!CheckStep(specialty::ValidProfile(mode),"choose independently authored specialty SQL profile"))return false;
    MonsterViewer viewer{"OccupationA","occupationa",specialty::pid,specialty::uid,false,2};viewer.x=specialty::x;viewer.y=specialty::y;viewer.z=0;
    if(!specialty::LoadViewer(port,auth,viewer,mode,false))return false;
    const SceneAppearance appearance{2,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,specialty::y)||!specialty::Expect(viewer,Frame(28,Bytes{0}),"ordinary specialty entry"))return false;
    for(unsigned completed=1;completed<=specialty::Operations(mode);++completed){
        if(!viewer.Send(59,Bytes{specialty::Selector(mode,completed)}))return false;
        auto quantity=specialty::Id(specialty::itemId);AppendNumber(quantity,2-completed);quantity.push_back(9);
        auto action=specialty::Id(viewer.worldId);action.push_back(28);
        if(!specialty::Expect(viewer,Frame(9,quantity),"exact657 decrement/deletion reason9 first")||
           !specialty::Expect(viewer,Frame(68,Bytes{38,specialty::LiveSpecialty(mode,completed)}),"live grade7/11 differs from persisted ORphase")||
           !specialty::Expect(viewer,Frame(68,Bytes{106,0}),"private specialty success")||!specialty::Expect(viewer,Frame(73,action),"actual scene-bound action28"))return false;
        if(!player_combat_live::Fence(viewer,1))return false;
        std::fprintf(stderr,"Specialty SQL checkpoint phase%u live%u expectedSavedOR%u BEFORElogout\n",completed,
            static_cast<unsigned>(specialty::LiveSpecialty(mode,completed)),static_cast<unsigned>(specialty::SavedSpecialty(mode,completed,false)));
        if(!immediatePhase(completed))return false;
    }
    if(!player_combat_live::Logout(viewer,auth)||!finishBeforeReload())return false;
    MonsterViewer reload{"OccupationA","occupationa",specialty::pid,specialty::uid,false,2};reload.x=specialty::x;reload.y=specialty::y;reload.z=0;
    return specialty::LoadViewer(port,auth,reload,mode,true)&&player_combat_live::Logout(reload,auth)&&CheckStep(listener.WorldPopulation()==0,"loaded-only specialty reload gives Auth2 and no second entered save");
}
