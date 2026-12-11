#pragma once

// The neutral flow retains its original contract; positive STR is an explicit mode.
namespace ornament_live {
constexpr std::uint32_t uid=9260,pid=8341,observerUid=9261,observerPid=8342,x=106496,y=7168;
constexpr std::uint32_t ownReadback=0x7fff1400u,otherReadback=0x7fff1401u,fence=0x7fff1402u;
using item_operation57_session::Id;

Bytes StrengthNotice(bool applied){
    Bytes body{0,static_cast<std::uint8_t>(applied?70:60)};
    const auto words=applied?std::array<int,3>{{19,25,38}}:std::array<int,3>{{16,21,33}};
    for(const auto value:words)AppendNumber(body,value,2);
    return Frame(69,body);
}
Bytes Snapshot(bool positive){
    if(!positive)return player_trade_live::Snapshot();
    Bytes body{0,0,0};AppendNumber(body,0,2);body.insert(body.end(),{70,1,1,1,5});
    for(const auto value:{149,149,157,157,19,1,0})AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);for(const auto value:{25,38,0xfffc,0xfffd,0})AppendNumber(body,value,2);
    AppendNumber(body,0,2);body.insert(body.end(),9,0);return Frame(66,body);
}

Bytes Ornament(unsigned slot,bool final=false,bool database=false,bool foreign=false){
    const auto iid=foreign?900139u:900100u+slot;const auto index=static_cast<std::uint16_t>(60450+slot%3);
    Bytes row;if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(foreign||final&&slot>=3?7:0);AppendNumber(row,foreign?201:slot<3?137:200);AppendNumber(row,1);
    if(database){if(foreign)row.insert(row.end(),{99,98,222,31,32,33,34,35,36,37,38});
        else row.insert(row.end(),{13,12,145,1,2,3,4,1,6,7,8});}return row;
}
Bytes Source(bool database=false){
    Bytes row;if(database){AppendNumber(row,60460,2);AppendNumber(row,900110);}else{AppendNumber(row,900110);AppendNumber(row,60460,2);}
    row.push_back(0);AppendNumber(row,136);AppendNumber(row,6);
    if(database)row.insert(row.end(),{0,0,197,0,0,0,0,0,0,0,0});return row;
}
WorldFixtureLoad Load(bool reload=false){
    WorldFixtureLoad load;
    const auto add=[&](const Bytes& database,const Bytes& client){
        load.databaseRows.insert(load.databaseRows.end(),database.begin(),database.end());++load.databaseRows.front();
        load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());++load.clientRows.front();};
    for(unsigned slot=0;slot<6;++slot)add(Ornament(slot,reload,true),Ornament(slot,reload));
    if(!reload)add(Source(true),Source());return load;
}
// Raw DecodeCharacterProfile does not run QueueLoadedEquipment activation.
// Ordinary initial selection/66 checks below exercise the occupied runtime slots.
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign){
    const auto& p=profile.properties;
    if(profile.name!=(foreign?"OrnamentForeign":"OrnamentFixture")||profile.characterClass||profile.face||profile.hair||p.level!=2||p.specialty||
       p.combatRole!=(foreign?255:0)||p.currentHp!=(foreign?77u:149u)||p.currentMp!=(foreign?88u:157u)||p.propertyPoints||
       p.skillPoints!=(foreign?5:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||p.contribution||p.killed||p.map||
       p.x!=(foreign?106560u:x)||p.y!=y||p.z||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       profile.GeneralState()||profile.transientState||!profile.stateMarkers.Empty()||!profile.storage.empty()||!profile.skills.empty()||
       !profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.currencyItemId||
       profile.modifiersActive||!profile.armorModifierCorrections.empty()||profile.inventory.size()!=(foreign?1u:6u)||profile.ornament.occupancy!=0||
       std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return iid!=0;}))return false;
    Bytes rows;if(foreign){rows={1};const auto row=Ornament(0,true,false,true);rows.insert(rows.end(),row.begin(),row.end());}else rows=Load(true).clientRows;
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);
    const auto size=mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size());encoded.resize(size);
    if(encoded!=Frame(4,rows))return false;
    for(const auto& item:profile.inventory){
        const auto slot=foreign?0u:item.id-900100u;
        if(slot>=6||item.index!=60450+slot%3||!item.ornament||item.weapon.present||item.armor.present||item.currency||item.stackable||
           item.awaitingClaimReadback||item.version!=(foreign?222:145)||item.quantity!=1||item.prefix!=(foreign||slot>=3?7:0)||
           item.info!=(foreign?201u:slot<3?137u:200u))return false;
    }return true;
}
bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool owner,bool reload=false,bool positive=false){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(owner?"ornamentacct":"ornamentpeer",scripted?"fixturepass":"secret")),"log in ornament participant"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve ornament participant"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    //Data's roster includes the three persisted Info1 ornaments before selection.
    if(owner){roster.back()=3;for(std::uint16_t index=60450;index<=60452;++index)AppendNumber(roster,index,2);}
    auto select=Id(viewer.pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !viewer.Send(10,select))return false;
    if(positive&&owner&&!CheckStep(viewer.Read()==StrengthNotice(true),"loaded STR70 notice precedes ornament inventory"))return false;
    if(!CheckStep(viewer.Read()==Frame(4,owner?Load(reload).clientRows:Bytes{0})&&viewer.Read()==Snapshot(positive&&owner),
           "load exact15-byte ornament rows and complete57-byte properties"))return false;
    const auto position=viewer.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==viewer.x&&ReadNumber(position,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"load ornament map and calendar");
}
bool Quiet(MonsterViewer& owner,MonsterViewer& observer){return GroundViewerQuiet(owner)&&GroundViewerQuiet(observer);}
bool Operate(MonsterViewer& owner,MonsterViewer& observer,bool positive=false){
    for(unsigned slot=0;slot<3;++slot){
        const auto iid=900100u+slot;
        if(!owner.Send(65,Id(iid))||!Quiet(owner,observer))return false;
        auto body=Id(owner.worldId);AppendNumber(body,iid);AppendNumber(body,60450+slot,2);
        if(!owner.Send(66,Id(iid)))return false;
        if(positive&&slot==0&&!CheckStep(owner.Read()==StrengthNotice(false),"STR60 removal precedes ornament off notice"))return false;
        if(!CheckStep(owner.Read()==Frame(6,body)&&observer.Read()==Frame(6,body),"ornament off is owner and sight only")||
           !owner.Send(65,Id(iid)))return false;
        if(positive&&slot==0&&!CheckStep(owner.Read()==StrengthNotice(true),"STR70 application precedes ornament on notice"))return false;
        if(!CheckStep(owner.Read()==Frame(5,body),"ornament on is private owner only")||!Quiet(owner,observer))return false;
    }
    std::uint32_t remaining=6;
    for(unsigned slot=3;slot<6;++slot){
        for(bool same:{false,true}){
            if(!item_operation57_session::Request(owner,900110,900100+slot))return false;
            if(!CheckStep(owner.Read()==(same?Frame(67,Bytes{54}):Frame(92,Ornament(slot,true))),"ornament prefix full18-byte row or same error54"))return false;
            auto body=Id(900110);AppendNumber(body,--remaining);body.push_back(21);
            if(!CheckStep(owner.Read()==Frame(9,body),"ornament prefix source reason21 exact count")||!Quiet(owner,observer))return false;
        }
    }return true;
}
} // namespace ornament_live

bool DriveLiveOrnament(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& finishBeforeReload,bool positive=false){
    namespace ornament=ornament_live;fixtureWaitClock.Pause();
    MonsterViewer owner{"OrnamentFixture","ornamentacct",ornament::pid,ornament::uid,false,2};owner.x=ornament::x;owner.y=ornament::y;owner.z=0;
    MonsterViewer observer{"OrnamentOther","ornamentpeer",ornament::observerPid,ornament::observerUid,false,2};observer.x=ornament::x+32;observer.y=ornament::y;observer.z=0;
    if(!ornament::LoadViewer(port,auth,owner,true,false,positive)||!player_trade_live::Enter(owner,nullptr)||
       !ornament::LoadViewer(port,auth,observer,false)||!player_trade_live::Enter(observer,&owner)||!ornament::Operate(owner,observer,positive)||
       !player_trade_live::Logout(observer,auth,&owner)||!player_trade_live::Logout(owner,auth)||!finishBeforeReload())return false;
    MonsterViewer reload{"OrnamentFixture","ornamentacct",ornament::pid,ornament::uid,false,2};reload.x=ornament::x;reload.y=ornament::y;reload.z=0;
    return ornament::LoadViewer(port,auth,reload,true,true,positive)&&player_trade_live::Logout(reload,auth)&&
        CheckStep(listener.WorldPopulation()==0,"ornament loaded-only reload produces no third save");
}
