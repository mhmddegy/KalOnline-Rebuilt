#pragma once

namespace guild_entry_live {
constexpr std::uint32_t uid=9290,pid=8371,foreignUid=9291,foreignPid=8372,x=106496,y=7168;
constexpr std::uint32_t ownReadback=0x7fff1600u,otherReadback=0x7fff1601u,fence=0x7fff1602u;
constexpr std::uint32_t permissionReadback = 0x7fff1603u;
constexpr std::array<std::int32_t,5> initialPermissions{{1, 2, 4, 8, 16}};
constexpr std::array<std::int32_t,5> updatedPermissions{{0x01020304, (-2147483647 - 1), -2, 4, 0}};
using item_operation57_session::Id;
Bytes Info(){
    Bytes body{6};AppendNumber(body,pid);AppendText(body,"FixtureGuild");
    for(const auto title:{"Leader","Deputy","Cent","Ten","Member","Temp"})AppendText(body,title);
    body.push_back(1);AppendText(body,"GuildEntryA");body.insert(body.end(),{1,2});return Frame(94,body);
}
Bytes Status(std::uint32_t experience=0){Bytes body{8,1};for(const auto value:{0u,experience,0u,123u})AppendNumber(body,value);return Frame(94,body);}
Bytes PermissionFields(std::uint8_t mode, const std::array<std::int32_t,5>& permissions){
    Bytes body{mode};
    for (const auto value : permissions) AppendNumber(body, static_cast<std::uint32_t>(value));
    return body;
}
Bytes Permissions(){return Frame(94, PermissionFields(7, initialPermissions));}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,std::uint64_t experience=0){
    const auto& p=profile.properties;
    return profile.name==(foreign?"GuildForeign":"GuildEntryA")&&!profile.characterClass&&
        profile.face==(foreign?6:4)&&profile.hair==(foreign?8:7)&&!profile.revivalId&&
        profile.guildId==(foreign?0u:pid)&&!profile.guildAssociated&&!profile.guild.guildId&&
        !profile.guildTrailer.hasSnapshot&&!profile.guildTrailer.id&&p.level==2&&!p.specialty&&
        p.combatRole==(foreign?255:0)&&p.currentHp==(foreign?77u:149u)&&p.currentMp==(foreign?88u:157u)&&
        !p.propertyPoints&&p.skillPoints==(foreign?5:0)&&p.experience==(foreign?17u:experience)&&p.rage==(foreign?9u:0u)&&
        !p.contribution&&!p.killed&&!p.map&&p.x==(foreign?x+64:x)&&p.y==y&&!p.z&&
        p.strength==60&&p.health==1&&p.intelligence==1&&p.wisdom==1&&p.dexterity==5&&
        !profile.GeneralState()&&!profile.magicState&&!profile.extendedMagicState&&!profile.transientState&&
        profile.stateMarkers.Empty()&&profile.storage.empty()&&profile.skills.empty()&&profile.questFlags.empty()&&
        profile.questProgress.empty()&&profile.inventory.empty()&&!profile.blocking&&!profile.weapon.itemId&&
        !profile.currencyItemId&&!profile.modifiersActive&&!profile.ornament.occupancy&&
        std::all_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return !iid;});
}
bool MatchesSelection(const mainsvrt::CharacterProfile& profile,bool cached,
                      const std::array<std::int32_t,5>& permissions = initialPermissions,
                      std::uint64_t playerExperience=0,std::int32_t guildExperience=0){
    auto base=profile;base.guildTrailer={};
    if(!MatchesReadback(base,false,playerExperience))return false;
    const auto& trailer=profile.guildTrailer;
    if(cached)return !trailer.id&&!trailer.hasSnapshot;
    const auto& g=trailer.snapshot;
    if(trailer.id!=pid||!trailer.hasSnapshot||g.id!=pid||g.name!="FixtureGuild"||g.date!=123||g.experience!=guildExperience||
       !g.todayMessage.empty()||g.allianceId||g.members.size()!=1||
       g.titles!=std::array<std::string,6>{{"Leader","Deputy","Cent","Ten","Member","Temp"}}||
       g.permissions!=permissions)return false;
    const auto& m=g.members.front();return m.playerId==pid&&m.name=="GuildEntryA"&&!m.contribution&&m.rank==1&&m.connectTell==1&&!m.date;
}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,std::uint8_t playerExperience=0,std::uint32_t guildExperience=0){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials("guildentrya",scripted?"fixturepass":"secret")),"log in guild leader"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve guild leader"))return false;}
    auto roster=CharacterRecord(pid,"GuildEntryA",0,2);roster.resize(roster.size()-14);
    roster.insert(roster.end(),{0,2});AppendNumber(roster,pid);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto selection=Id(pid);AppendNumber(selection,pid);
    auto snapshot=player_trade_live::Snapshot();snapshot[28]=playerExperience;
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !viewer.Send(10,selection)||!CheckStep(viewer.Read()==Info()&&viewer.Read()==Status(guildExperience),"guild94 info/status precede inventory" )||
       !CheckStep(viewer.Read()==Frame(4,Bytes{0})&&viewer.Read()==snapshot,"guild empty inventory and full57-byte neutral properties"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&
        ReadNumber(position,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"guild saved map and calendar");
}
bool Enter(MonsterViewer& viewer, const std::array<std::int32_t,5>& permissions = initialPermissions,std::uint32_t guildExperience=0){
    if(!viewer.Send(11,Bytes{1,0,0,0,0}))return false;
    const auto scene=viewer.Read();viewer.worldId=scene.size()>=7?ReadNumber(scene,3):0;
    auto expected=PlayerScene(viewer.worldId,"GuildEntryA",SceneAppearance{0,4,7},x,0,0,true,1,0,y);
    if(expected.size()<9)return false;
    const auto gidOffset=expected.size()-9;
    for(unsigned byte=0;byte<4;++byte)expected[gidOffset+byte]=static_cast<std::uint8_t>(pid>>(8*byte));
    expected[expected.size()-4]=123;
    return CheckStep(viewer.worldId&&scene==expected&&viewer.Read()==Frame(28,Bytes{0}),"guild level1 scene hides names but preserves GID and date123")&&
        CheckStep(viewer.Send(46,Bytes{8})&&viewer.Read()==Status(guildExperience)&&viewer.Send(46,Bytes{7})&&viewer.Read()==Frame(94,PermissionFields(7,permissions)),
            "guild status and PID==GID permission queries")&&GroundViewerQuiet(viewer);
}

bool UpdatePermissions(MonsterViewer& owner){
    return CheckStep(owner.Send(46, PermissionFields(13, updatedPermissions)) && owner.Read() == Frame(94, Bytes{0, 47}) &&
        owner.Send(46, Bytes{7}) && owner.Read() == Frame(94, PermissionFields(7, updatedPermissions)),
        "owner rank update and immediate permissions readback") && GroundViewerQuiet(owner);
}
bool ContributeExperience(MonsterViewer& owner){
    for (const auto amount : {2u,5u}) {
        const auto remaining=amount==2?5u:0u;
        Bytes change{25};AppendFixtureQword(change,remaining);AppendFixtureQword(change,static_cast<std::uint64_t>(-static_cast<std::int64_t>(amount)));
        Bytes result{0,52};AppendNumber(result,amount);
        if(!CheckStep(owner.Send(46,Bytes{12,static_cast<std::uint8_t>(amount==2?10:1)}) &&
            owner.Read()==Frame(69,change) && owner.Read()==Frame(94,result),"guild EXP debit and contribution reply"))return false;
    }
    return CheckStep(owner.Send(46,Bytes{12,10})&&owner.Read()==Frame(94,Bytes{0,51})&&
        owner.Send(46,Bytes{8})&&owner.Read()==Status(7),"spent balance and guild EXP status")&&GroundViewerQuiet(owner);
}
} // namespace guild_entry_live

bool DriveLiveGuildEntry(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
                         const std::function<bool()>& finishBeforeReload,
                         const std::function<bool()>& persistAndExpire = {}, bool experience = false){
    fixtureWaitClock.Pause();
    for(unsigned attempt=0;attempt<2;++attempt){
        MonsterViewer owner{"GuildEntryA","guildentrya",guild_entry_live::pid,guild_entry_live::uid,false,2};
        owner.x=guild_entry_live::x;owner.y=guild_entry_live::y;owner.z=0;
        const auto& permissions = persistAndExpire && attempt && !experience ? guild_entry_live::updatedPermissions : guild_entry_live::initialPermissions;
        const bool update = persistAndExpire && !attempt;
        if (!guild_entry_live::LoadViewer(port, auth, owner,experience&&!attempt?7:0,experience&&attempt?7:0) ||
            !guild_entry_live::Enter(owner, permissions,experience&&attempt?7:0) ||
            (update && !(experience ? guild_entry_live::ContributeExperience(owner) : guild_entry_live::UpdatePermissions(owner))) ||
            !player_trade_live::Logout(owner, auth)) return false;
        if (update && !persistAndExpire()) return false;
    }
    return finishBeforeReload()&&CheckStep(listener.WorldPopulation()==0,"guild cold/cache two entered retirements leave no resident");
}
