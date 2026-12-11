#pragma once

// Source-only real-peer fixture, backed by the two Original loot profiles.
// Include after the common arena/ground, player-trade and gear-prefix helpers.
namespace generated_gear_loot_live {
constexpr std::uint32_t uid=9460,pid=8541,foreignUid=9461,foreignPid=8542;
constexpr std::uint32_t combatIid=950000,foreignIid=950039,x=96,y=128;
constexpr std::uint16_t combatIndex=60540,rewardIndex=60541,monsterIndex=60542;
constexpr std::uint32_t ownReadback=0x7fff1a00u,otherReadback=0x7fff1a01u,fence=0x7fff1a02u;
using item_operation57_session::Id;

enum class Item { Combat,Reward,Foreign };

Bytes Row(Item kind,std::uint32_t fresh=0,bool finished=false,bool database=false)
{
    const bool combat=kind==Item::Combat,foreign=kind==Item::Foreign;
    const auto iid=combat?combatIid:foreign?foreignIid:fresh;
    const auto index=combat||foreign?combatIndex:rewardIndex;
    Bytes row;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}
    else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(static_cast<std::uint8_t>(foreign?7:combat&&database?99:0));
    AppendNumber(row,foreign?200:combat&&!finished?1:0);AppendNumber(row,1);
    if(foreign)row.insert(row.end(),{13,12,222,1,2,3,4,1,6,7,8});
    else{const auto endurance=static_cast<std::uint8_t>(combat?100:12);row.insert(row.end(),{endurance,endurance,0});row.insert(row.end(),8,0);}
    return row;
}

WorldFixtureLoad Load(bool finished=false,std::uint32_t fresh=0)
{
    WorldFixtureLoad load;
    for(const auto kind:{Item::Combat,Item::Reward}){
        if(kind==Item::Reward&&!finished)continue;
        const auto database=Row(kind,fresh,finished,true),client=Row(kind,fresh,finished);
        load.databaseRows.insert(load.databaseRows.end(),database.begin(),database.end());++load.databaseRows.front();
        load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());++load.clientRows.front();
    }
    return load;
}

bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* step)
{
    const auto actual=viewer.Read();
    if(actual!=expected){
        std::fprintf(stderr,"Generated gear loot %s expected:",step);
        for(const auto value:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(value));
        std::fputs(" actual:",stderr);
        for(const auto value:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(value));
        std::fputc('\n',stderr);
    }
    return CheckStep(actual==expected,step);
}

Bytes Snapshot(bool finished)
{
    if(!finished)return gear_prefix_live::Literal("39004200000000003C01010105950095009D009D00F80301000000000000000000000000B500C100FCFFFDFF00000000000000000000000000");
    auto snapshot=player_trade_live::Snapshot();
    // The full Original logout has EXP6, HP149, MP157 and Rage0. No promotion.
    snapshot[28]=6;
    return snapshot;
}

bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool finished,std::uint32_t fresh)
{
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("gearlootacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve generated gear loot account"))return false;}
    auto roster=CharacterRecord(pid,"GearLootFixture",0,2);roster.resize(roster.size()-8);
    roster.insert(roster.end(),{60,1,1,1,5,4,7,static_cast<std::uint8_t>(finished?0:1)});
    if(!finished)AppendNumber(roster,combatIndex,2);
    auto selection=Id(pid);AppendNumber(selection,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !viewer.Send(10,selection))return false;
    if(!finished&&(!Expect(viewer,RecoveryNotice(9,1016),"combat rawprefix99 hit without registered0 effect")||
        !Expect(viewer,gear_prefix_live::Literal("0800451BB500C100"),"combat physical181/193")||
        !Expect(viewer,RecoveryNotice(17,1000),"combat attack speed1000")))return false;
    if(!Expect(viewer,Frame(4,Load(finished,fresh).clientRows),"full exact gear inventory rows")||
       !Expect(viewer,Snapshot(finished),"full Original properties and EXP6 reload"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"generated gear loot loaded map/calendar");
}

bool Enter(MonsterViewer& owner,ArenaMonster& monster)
{
    const SceneAppearance appearance{0,4,7};
    if(!owner.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,x,
        &appearance,combatIndex,0,y))return false;
    // The combined SQL harness retains six placed generic service NPCs; five
    // are visible at x96. Preserve every exact shared helper check and a known optional
    // monster at tile4 immediately after the first tile3 actor.
    const auto firstActor=owner.Read(),following=owner.Read();
    const bool hasMonster=following.size()>=3&&following[2]==51;
    if(hasMonster&&!CheckStep(CheckArenaMonsterCreate(following,monster),"bind full133HP loot target after first static actor"))return false;
    std::size_t buffered=0;
    const auto read=[&]{
        if(buffered==0){++buffered;return firstActor;}
        if(buffered==1){++buffered;return following;}
        return owner.Read();
    };
    std::uint32_t storageActor=0;
    if(!CheckStaticActorAnnouncements(owner.client.value,owner.row,storageActor,false,nullptr,hasMonster?&following:nullptr,read))return false;
    return CheckStep(owner.Read()==Frame(28,Bytes{0}),"normal generated gear loot entry after exact visible baseline actors");
}

bool Wear(MonsterViewer& owner,std::uint32_t fresh,const std::string& profile)
{
    const auto equipment=[&](std::uint32_t iid,std::uint16_t index){auto body=Id(owner.worldId);AppendNumber(body,iid);AppendNumber(body,index,2);return body;};
    if(!owner.Send(66,Id(combatIid)))return false;
    for(const auto literal:{"060045091000","0800451B15002100","06004511FFFF"})
        if(!Expect(owner,gear_prefix_live::Literal(literal),"initial combat weapon removal"))return false;
    if(!Expect(owner,Frame(6,equipment(combatIid,combatIndex)),"vacate initial combat slot")||!GroundViewerQuiet(owner))return false;
    for(const bool wear:{true,false}){
        if(!owner.Send(wear?65:66,Id(fresh)))return false;
        std::vector<const char*> notices;
        if(wear)notices={"060045091300","0800451B1C002C00","0800451CFEFF0100","06004511F401"};
        else if(profile=="zero")notices={"060045091200","0800451B17002400","0800451CFCFFFDFF","06004511FFFF"};
        else notices={"060045091000","0800451B15002100","0800451CFCFFFDFF","06004511FFFF"};
        if(profile=="zero")notices.push_back(wear?"0B0045004115001E002F00":"0B0045003C100015002100");
        for(const auto literal:notices)if(!Expect(owner,gear_prefix_live::Literal(literal),"exact Original generated gear definition/prefix notices"))return false;
        if(!Expect(owner,Frame(wear?5:6,equipment(fresh,rewardIndex)),"generated equipment owner notice")||!GroundViewerQuiet(owner))return false;
    }
    return true;
}

bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,std::uint32_t fresh)
{
    const auto& p=profile.properties;
    if(profile.name!=(foreign?"GearLootForeign":"GearLootFixture")||profile.characterClass||profile.face!=4||profile.hair!=7||
       profile.revivalId||profile.guildId||profile.guildAssociated||profile.guildTrailer.id||
       p.level!=2||p.specialty||p.combatRole!=(foreign?255:0)||p.contribution||p.experience!=(foreign?17u:6u)||
       p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||p.currentHp!=(foreign?77u:149u)||
       p.currentMp!=(foreign?88u:157u)||p.propertyPoints||p.skillPoints!=(foreign?5:0)||p.killed||p.map||
       p.x!=(foreign?160u:x)||p.y!=y||p.z||p.rage!=(foreign?9u:0u)||profile.GeneralState()||profile.transientState||
       !profile.stateMarkers.Empty()||profile.magicState||profile.extendedMagicState||profile.knockedOut||profile.revivalPending||
       profile.deleting||!profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||
       profile.blocking||profile.weapon.itemId||profile.weapon.twoHandedItemId||profile.currencyItemId||profile.pendingMentorMoney||
       profile.modifiersActive||profile.ornament.occupancy||!profile.armorModifierCorrections.empty()||
       profile.inventory.size()!=(foreign?1u:2u)||std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return iid!=0;}))return false;
    Bytes expected{1};
    if(foreign){const auto row=Row(Item::Foreign);expected.insert(expected.end(),row.begin(),row.end());}
    else expected=Load(true,fresh).clientRows;
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);
    encoded.resize(mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size()));
    if(encoded!=Frame(4,expected))return false;
    for(const auto& item:profile.inventory){
        const bool combat=!foreign&&item.id==combatIid;
        if(item.id!=(foreign?foreignIid:combat?combatIid:fresh)||item.index!=(foreign||combat?combatIndex:rewardIndex)||
           item.prefix!=(foreign?7:0)||item.prefixResolved==combat||item.info!=(foreign?200u:0u)||item.quantity!=1||
           item.version!=(foreign?222:0)||item.currency||item.ornament||item.stackable||item.awaitingClaimReadback||!item.weapon.present||item.armor.present)return false;
        // A missing live prefix serializes0. On readback both source profiles
        // resolve the stored0 to registry0; only the unpersisted live control is null.
        const auto& w=item.weapon;
        if(w.maximumEndurance!=(foreign?13:combat?100:12)||w.currentEndurance!=(foreign?12:combat?100:12)||
           w.extraAttack!=(foreign?1:0)||w.extraMagic!=(foreign?2:0)||w.extraDefense!=(foreign?3:0)||
           w.extraHit!=(foreign?4:0)||w.extraDodge!=(foreign?1:0)||w.protection!=(foreign?6:0)||
           w.upgradeLevel!=(foreign?7:0)||w.upgradeRate!=(foreign?8:0))return false;
    }
    return true;
}
} // namespace generated_gear_loot_live

bool DriveLiveGeneratedGearLoot(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,const std::function<bool(std::uint32_t)>& finishBeforeReload,const std::string& profile)
{
    namespace loot=generated_gear_loot_live;
    if(!CheckStep(profile=="zero"||profile=="missing","select Original-backed generated gear loot profile"))return false;
    fixtureWaitClock.Pause();
    MonsterViewer owner{"GearLootFixture","gearlootacct",loot::pid,loot::uid,true,2,loot::combatIndex};owner.x=loot::x;owner.y=loot::y;owner.z=0;
    ArenaMonster monster{loot::monsterIndex,128,128,133};
    if(!loot::LoadViewer(port,auth,owner,false,0)||!loot::Enter(owner,monster))return false;
    const bool generated=monster.id!=0;
    const auto origin=fixtureWaitClock.Read();const DWORD before=fixtureChatTick.load();
    const auto attackStart=(std::max)(before+1000,monsterExperienceStartTick);
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,before)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,attackStart))return false;
    if(!generated&&!CheckStep(CheckArenaMonsterCreate(owner.Read(),monster),"full generated133HP loot target before normal kill"))return false;
    GroundFixtureDrop drop{loot::rewardIndex,1};
    if(!KillGroundMonster(owner,nullptr,listener,monster,attackStart+1,6,drop)||!GroundViewerQuiet(owner)||
       !owner.Send(32,GroundFixturePickup(drop)))return false;
    const auto grant=owner.Read();const auto fresh=grant.size()>=7?ReadNumber(grant,3):0;
    {std::ofstream capture("generated-gear-loot-grant.bin",std::ios::binary);capture.write(reinterpret_cast<const char*>(grant.data()),static_cast<std::streamsize>(grant.size()));if(!capture)return false;}
    if(!CheckStep(fresh>loot::foreignIid&&fresh!=drop.id&&grant==Frame(7,loot::Row(loot::Item::Reward,fresh)),
        "full29-byte new gear pickup with allocated IID and exact Original defaults")||
       !loot::Expect(owner,FixtureSceneRemoval(59,drop.id),"pickup removes transient ground after inventory")||
       !owner.Send(32,GroundFixturePickup(drop))||!GroundViewerQuiet(owner)||!loot::Wear(owner,fresh,profile))return false;
    std::printf("TEST generated gear loot IID%u profile%s\n",fresh,profile.c_str());
    if(!player_trade_live::Logout(owner,auth)||!finishBeforeReload(fresh))return false;
    MonsterViewer reload{"GearLootFixture","gearlootacct",loot::pid,loot::uid,false,2,loot::combatIndex};reload.x=loot::x;reload.y=loot::y;reload.z=0;
    return loot::LoadViewer(port,auth,reload,true,fresh)&&player_trade_live::Logout(reload,auth)&&
        CheckStep(listener.WorldPopulation()==0,"generated gear loaded-only selection reload adds no second save");
}
