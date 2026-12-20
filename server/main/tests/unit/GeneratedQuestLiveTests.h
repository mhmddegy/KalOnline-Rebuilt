#pragma once

namespace generated_quest_live {
constexpr std::uint32_t uid=9310,pid=8391,foreignUid=9311,foreignPid=8392,sourceIid=900300,foreignIid=900339;
constexpr std::uint32_t ownReadback=0x7fff1800u,otherReadback=0x7fff1801u,fence=0x7fff1802u,origin=7168;
std::atomic<std::uint32_t> chainFirstIid{0},chainFinalIid{0};
using item_operation57_session::Id;
bool Gear(const std::string& family){return family=="weapon"||family=="armor";}
bool Money(const std::string& family){return family=="money-new"||family=="money-merge";}
bool QuestCommon(const std::string& family){return family=="questcommon"||family==paidCountryTwoQuestProfile;}
std::uint8_t RewardVersion(const std::string& family){return family==paidCountryTwoQuestProfile?paidCountryTwoQuestVersion:0;}
Bytes ChainRow(std::uint32_t iid,std::uint16_t index,bool database=false){
    Bytes row;if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(0);AppendNumber(row,0);AppendNumber(row,1);if(database)row.insert(row.end(),11,0);return row;
}
Bytes Row(std::uint32_t iid,const std::string& family,bool source=false,bool foreign=false,bool database=false,unsigned quantity=0){
    const bool gear=Gear(family)&&!source&&!foreign;
    const std::uint16_t index=source||foreign?60020:Money(family)?31:60021;
    Bytes row;if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(0);AppendNumber(row,foreign?136:0);AppendNumber(row,quantity?quantity:source?2:foreign?7:gear?1:family=="money-merge"?8:3);
    if(database||gear){
        if(foreign)row.insert(row.end(),{41,37,222,5,6,7,8,9,10,11,12});
        else{row.insert(row.end(),{static_cast<std::uint8_t>(gear?13:0),static_cast<std::uint8_t>(gear?13:0),source?std::uint8_t{0}:RewardVersion(family)});row.insert(row.end(),8,0);}
    }
    return row;
}
WorldFixtureLoad Load(const std::string& family,bool finished=false,std::uint32_t fresh=0){
    WorldFixtureLoad load;
    const auto client=Row(finished?fresh:sourceIid,family,!finished);
    const auto database=Row(finished?fresh:sourceIid,family,!finished,false,true);
    load.clientRows={1};load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());
    load.databaseRows={1};load.databaseRows.insert(load.databaseRows.end(),database.begin(),database.end());
    if(!finished&&family=="money-merge"){
        load.clientRows[0]=2;load.databaseRows[0]=2;
        const auto existing=Row(900301,family,false,false,false,5);
        const auto existingDb=Row(900301,family,false,false,true,5);
        load.clientRows.insert(load.clientRows.end(),existing.begin(),existing.end());
        load.databaseRows.insert(load.databaseRows.end(),existingDb.begin(),existingDb.end());
    }
    if(finished&&family=="nonplural-chain"){
        load.clientRows[0]=2;load.databaseRows[0]=2;
        const auto item=ChainRow(chainFinalIid.load(),142),dbItem=ChainRow(chainFinalIid.load(),142,true);
        load.clientRows.insert(load.clientRows.end(),item.begin(),item.end());
        load.databaseRows.insert(load.databaseRows.end(),dbItem.begin(),dbItem.end());
    }
    return load;
}
void DiagnoseReadback(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& family,std::uint32_t fresh){
    const auto& p=profile.properties;const bool gear=!foreign&&Gear(family);
    std::fprintf(stderr,"Generated quest full readback diagnostic family%s foreign%d fresh%u name actual[%s] expected[%s]\n",
        family.c_str(),foreign,fresh,profile.name.c_str(),foreign?"GenQuestForeign":"GenQuestFixture");
    const auto field=[](const char* name,std::int64_t actual,std::int64_t expected){
        std::fprintf(stderr,"  %s %s actual=%lld expected=%lld\n",actual==expected?"SAME":"DIFF",name,
            static_cast<long long>(actual),static_cast<long long>(expected));
    };
    field("class",profile.characterClass,0);field("face",profile.face,0);field("hair",profile.hair,0);field("revivalId",profile.revivalId,0);
    field("guildId",profile.guildId,0);field("guildAssociated",profile.guildAssociated,0);field("guildTrailerId",profile.guildTrailer.id,0);
    field("level",p.level,2);field("specialty",p.specialty,0);field("combatRole",p.combatRole,foreign?255:0);
    field("contribution",p.contribution,0);field("experience",static_cast<std::int64_t>(p.experience),foreign?17:0);
    field("strength",p.strength,60);field("health",p.health,1);field("intelligence",p.intelligence,1);field("wisdom",p.wisdom,1);field("dexterity",p.dexterity,5);
    field("hp",p.currentHp,foreign?77:149);field("mp",p.currentMp,foreign?88:157);field("propertyPoints",p.propertyPoints,0);field("skillPoints",p.skillPoints,foreign?5:0);
    field("killed",p.killed,0);field("map",p.map,0);field("x",p.x,foreign?origin+64:origin);field("y",p.y,origin);field("z",p.z,0);field("rage",p.rage,foreign?9:0);
    field("generalState",profile.GeneralState(),0);field("transientState",profile.transientState,0);field("stateMarkersPresent",!profile.stateMarkers.Empty(),0);
    field("magicState",static_cast<std::int64_t>(profile.magicState),0);field("extendedMagicState",static_cast<std::int64_t>(profile.extendedMagicState),0);
    field("knockedOut",profile.knockedOut,0);field("revivalPending",profile.revivalPending,0);field("deleting",profile.deleting,0);
    field("skills",profile.skills.size(),0);field("storage",profile.storage.size(),0);field("questFlags",profile.questFlags.size(),foreign?0:1);field("questProgress",profile.questProgress.size(),foreign?0:1);
    field("inventory",profile.inventory.size(),1);field("blocking",profile.blocking,0);field("weaponId",profile.weapon.itemId,0);field("currencyId",profile.currencyItemId,0);
    field("modifiersActive",profile.modifiersActive,0);field("ornamentOccupancy",profile.ornament.occupancy,0);
    field("armorModifierCorrections",profile.armorModifierCorrections.size(),0);field("pendingMentorMoney",profile.pendingMentorMoney,0);
    for(std::size_t slot=0;slot<profile.armor.itemIds.size();++slot)field(("armorSlot"+std::to_string(slot)).c_str(),profile.armor.itemIds[slot],0);
    for(const auto& quest:profile.questFlags){field("quest.id",quest.questId,15020);field("quest.flag",quest.flag,3);field("quest.clear",quest.cleared,1);}
    for(const auto& item:profile.inventory){
        field("item.id",item.id,foreign?foreignIid:fresh);field("item.index",item.index,foreign?60020:60021);
        field("item.prefix",item.prefix,0);field("item.prefixResolved",item.prefixResolved,1);field("item.info",item.info,foreign?136:0);
        field("item.quantity",item.quantity,foreign?7:gear?1:3);field("item.version",item.version,foreign?222:RewardVersion(family));field("item.stackable",item.stackable,!gear);
        field("item.currency",item.currency,0);field("item.ornament",item.ornament,0);field("item.awaitingClaimReadback",item.awaitingClaimReadback,0);
        field("item.weapon.present",item.weapon.present,gear&&family=="weapon");field("item.armor.present",item.armor.present,gear&&family=="armor");
    }
    Bytes actual(mainsvrt::protocol::maxInventoryPacketSize);
    actual.resize(mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,actual.data(),actual.size()));
    Bytes rows{1};const auto row=Row(foreign?foreignIid:fresh,family,false,foreign);rows.insert(rows.end(),row.begin(),row.end());
    const auto dump=[](const char* label,const Bytes& bytes){std::fprintf(stderr,"  %s:",label);for(const auto byte:bytes)std::fprintf(stderr,"%02X",static_cast<unsigned>(byte));std::fputc('\n',stderr);};
    dump("inventory.actual",actual);dump("inventory.expected",Frame(4,rows));
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,const std::string& family,std::uint32_t fresh){
    if(!foreign&&family=="nonplural-chain"){
        const auto found=std::find_if(profile.inventory.begin(),profile.inventory.end(),[](const mainsvrt::protocol::InventoryItem& item){return item.id==chainFinalIid.load();});
        if(found==profile.inventory.end()||found->index!=142||found->quantity!=1||!found->questCommon||found->stackable||profile.questItemCount!=1)return false;
        auto filtered=profile;
        filtered.inventory.erase(std::remove_if(filtered.inventory.begin(),filtered.inventory.end(),[](const mainsvrt::protocol::InventoryItem& item){return item.id==chainFinalIid.load();}),filtered.inventory.end());
        filtered.questItemCount=0;
        return MatchesReadback(filtered,false,"general",fresh);
    }
    const auto mismatch=[&]{DiagnoseReadback(profile,foreign,family,fresh);return false;};
    const auto& p=profile.properties;
    if(profile.name!=(foreign?"GenQuestForeign":"GenQuestFixture")||profile.characterClass||profile.face||profile.hair||profile.guildId||
       p.level!=2||p.specialty||p.combatRole!=(foreign?255:0)||p.currentHp!=(foreign?77u:149u)||p.currentMp!=(foreign?88u:157u)||
       p.propertyPoints||p.skillPoints!=(foreign?5:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||p.contribution||p.killed||p.map||
       p.x!=(foreign?origin+64:origin)||p.y!=origin||p.z||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       profile.GeneralState()||profile.transientState||!profile.stateMarkers.Empty()||!profile.storage.empty()||!profile.skills.empty()||
       profile.blocking||profile.weapon.itemId||profile.currencyItemId!=(foreign||!Money(family)?0:fresh)||profile.modifiersActive||profile.ornament.occupancy||
       profile.inventory.size()!=1||profile.questFlags.size()!=(foreign?0u:1u)||profile.questProgress.size()!=(foreign?0u:1u))return mismatch();
    if(!foreign&&(profile.questFlags.front().questId!=15020||profile.questFlags.front().flag!=3||profile.questFlags.front().cleared!=1))return mismatch();
    const auto& item=profile.inventory.front();
    const bool questCommon=!foreign&&QuestCommon(family);
    if (item.questCommon!=questCommon || profile.questItemCount!=(questCommon?1:0)) return mismatch();
    const bool gear=!foreign&&Gear(family);
    if(item.id!=(foreign?foreignIid:fresh)||item.index!=(foreign?60020:Money(family)?31:60021)||item.prefix||item.info!=(foreign?136u:0u)||
       item.quantity!=(foreign?7u:gear?1u:family=="money-merge"?8u:3u)||item.version!=(foreign?222:RewardVersion(family))||item.currency!=(!foreign&&Money(family))||item.ornament||item.awaitingClaimReadback||
       // Main426810 loaded-General +50 resolves registered0 too. Factory+4C
       // null-General identity is checked before persistence in separate tests.
       item.stackable!=!gear||!item.prefixResolved||item.weapon.present!=(gear&&family=="weapon")||item.armor.present!=(gear&&family=="armor"))return mismatch();
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);
    const auto size=mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size());encoded.resize(size);
    Bytes rows{1};const auto expected=Row(foreign?foreignIid:fresh,family,false,foreign);rows.insert(rows.end(),expected.begin(),expected.end());
    if(encoded!=Frame(4,rows)||!std::all_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return !iid;}))return mismatch();
    return true;
}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const std::string& family,bool finished,std::uint32_t fresh){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials("genquestacct",scripted?"fixturepass":"secret")),"log in generated quest owner"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve generated quest owner"))return false;}
    auto roster=CharacterRecord(pid,"GenQuestFixture",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    auto selection=Id(pid);AppendNumber(selection,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,selection))return false;
    if(finished){Bytes quests{1};AppendNumber(quests,15020,2);quests.insert(quests.end(),{3,1});
        if(!CheckStep(viewer.Read()==Frame(87,quests),"reload durable completed quest before generated reward inventory"))return false;}
    if(!CheckStep(viewer.Read()==Frame(4,Load(family,finished,fresh).clientRows)&&viewer.Read()==player_trade_live::Snapshot(),
        "generated quest exact family row and full neutral properties"))return false;
    const auto position=viewer.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==origin&&ReadNumber(position,9)==origin&&viewer.Read()==Frame(22,Bytes{0,0}),"generated quest map and calendar");
}
bool Operate(MonsterViewer& owner,const std::string& family,std::uint32_t actor,std::uint32_t& fresh){
    if(!owner.Send(51,QuestRequest(2))||!QuestPage(owner,74569)||!owner.Send(22,MerchantActorRequest(actor))||
       !QuestFlag(owner,INVALID_SOCKET,15020,1,0,true)||!QuestPage(owner,74566)||!owner.Send(51,QuestRequest(1))||!QuestPage(owner,74567)||
       !owner.Send(51,QuestRequest(2)))return false;
    auto debit=Id(sourceIid);AppendNumber(debit,0);debit.push_back(16);
    if(!CheckStep(owner.Read()==Frame(9,debit),"consume entire generated quest source with reason16")||
       !QuestFlag(owner,INVALID_SOCKET,15020,2,0)||!QuestPage(owner,74568)||!owner.Send(51,QuestRequest(2))||!QuestPage(owner,74569)||
       !owner.Send(51,QuestRequest(3)))return false;
    const auto reward=owner.Read();fresh=reward.size()>=7?ReadNumber(reward,3):0;
    {std::ofstream capture("generated-quest-grant.bin",std::ios::binary);capture.write(reinterpret_cast<const char*>(reward.data()),static_cast<std::streamsize>(reward.size()));if(!capture)return false;}
    const bool rewardMatches=family=="money-merge"?fresh==900301&&reward==Frame(9,[&]{auto b=Id(fresh);AppendNumber(b,8);b.push_back(16);return b;}()):
        fresh>foreignIid&&reward==Frame(7,Row(fresh,family));
    if(!CheckStep(rewardMatches,"bind generated or merged reward and complete client frame")||
       !QuestFlag(owner,INVALID_SOCKET,15020,3,1)||!QuestPage(owner,74570)||!owner.Send(51,QuestRequest(3))||!QuestPage(owner,74571))return false;
    if(family=="nonplural-chain"){
        if(!owner.Send(51,QuestRequest(7)))return false;
        const auto first=owner.Read();const auto firstId=first.size()>=7?ReadNumber(first,3):0;
        if(!CheckStep(firstId>fresh&&first==Frame(7,ChainRow(firstId,132)),"create nonplural quest132")||!owner.Send(51,QuestRequest(8)))return false;
        auto chainDebit=Id(firstId);AppendNumber(chainDebit,0);chainDebit.push_back(16);
        if(!CheckStep(owner.Read()==Frame(9,chainDebit),"consume owned nonplural quest132"))return false;
        const auto second=owner.Read();const auto secondId=second.size()>=7?ReadNumber(second,3):0;
        if(!CheckStep(secondId>firstId&&second==Frame(7,ChainRow(secondId,142)),"create next nonplural quest142"))return false;
        chainFirstIid.store(firstId);chainFinalIid.store(secondId);
    }
    std::printf("TEST generated quest reward IID%u family%s\n",fresh,family.c_str());
    if(!Gear(family))return owner.Send(65,Id(fresh))&&GroundViewerQuiet(owner);
    const auto literals=[&](bool wear){
        if(family=="weapon")return wear?std::vector<const char*>{"060045091300","0800451B1C002C00","0800451CFEFF0100","06004511F401","0B0045004115001E002F00"}:
            std::vector<const char*>{"060045091200","0800451B17002400","0800451CFCFFFDFF","06004511FFFF","0B0045003C100015002100"};
        return wear?std::vector<const char*>{"0600450A0300","0600450F0300","060045100100","0B00450041120017002400"}:
            std::vector<const char*>{"0600450A0100","0600450F0000","060045100000","0B0045003C100015002100"};
    };
    auto equipment=Id(owner.worldId);AppendNumber(equipment,fresh);AppendNumber(equipment,60021,2);
    for(const bool wear:{true,false}){
        if(!owner.Send(wear?65:66,Id(fresh)))return false;
        for(const auto text:literals(wear))if(!CheckStep(owner.Read()==gear_prefix_live::Literal(text),"generated prefix0 exact definition/prefix notices without X fields"))return false;
        if(!CheckStep(owner.Read()==Frame(wear?5:6,equipment),"generated equipment owner notice")||!GroundViewerQuiet(owner))return false;
    }return true;
}
} // namespace generated_quest_live

bool DriveLiveGeneratedQuest(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool(std::uint32_t)>& finishBeforeReload,const std::string& family){
    namespace generated=generated_quest_live;fixtureWaitClock.Pause();
    if(!CheckStep(family=="weapon"||family=="armor"||family=="general"||generated::QuestCommon(family)||family=="money-new"||family=="money-merge"||family=="nonplural-chain","select authored generated quest family"))return false;
    MonsterViewer owner{"GenQuestFixture","genquestacct",generated::pid,generated::uid,false,2};owner.x=owner.y=generated::origin;owner.z=0;
    if(!generated::LoadViewer(port,auth,owner,family,false,0)||!owner.Send(11,Bytes{1,0,0,0,0})||
       !CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,owner.x,&liveAppearance,0,0,owner.y))return false;
    const auto npc=owner.Read();const auto actor=npc.size()>=7?ReadNumber(npc,3):0;
    if(!CheckStep(actor&&actor!=owner.worldId&&npc==StaticActorAnnouncement(actor,206,0,generated::origin+64,generated::origin+64,0,0xffff)&&
        owner.Read()==Frame(28,Bytes{0}),"enter normal kind3 generated quest NPC scene"))return false;
    std::uint32_t fresh=0;
    if(!generated::Operate(owner,family,actor,fresh)||!player_trade_live::Logout(owner,auth)||!finishBeforeReload(fresh))return false;
    MonsterViewer reload{"GenQuestFixture","genquestacct",generated::pid,generated::uid,false,2};reload.x=reload.y=generated::origin;reload.z=0;
    // CharacterLoaded has no C2S27 reply. As in the existing quest reload,
    // ordered Send51 -> FIN/SocketEnded checks silence without an entered fence.
    return generated::LoadViewer(port,auth,reload,family,true,fresh)&&reload.Send(51,QuestRequest(3))&&player_trade_live::Logout(reload,auth)&&
        CheckStep(listener.WorldPopulation()==0,"generated quest loaded-only reload adds no second save");
}
