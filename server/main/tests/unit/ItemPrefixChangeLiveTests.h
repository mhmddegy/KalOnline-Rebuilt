#pragma once

// Included after the shared world/operation57 fixture helpers.
namespace item_prefix_change_live {
constexpr std::uint32_t uid=9230,pid=8311,x=98304,y=7168;
constexpr std::uint32_t ownReadback=0x7fff1200u,otherReadback=0x7fff1201u,fence=0x7fff1202u;
constexpr std::uint16_t sourceIndices[]{60370,60371,60376,60376,60376,60378,60379};
constexpr std::uint16_t targetIndices[]{60380,60381,60380,60380,60380,60380,60381};
using item_operation57_session::Id;

Bytes General(unsigned slot,std::uint32_t count,bool database=false){
    Bytes row;const auto iid=7200u+slot;const auto index=sourceIndices[slot];
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(0);AppendNumber(row,136);AppendNumber(row,count);
    if(database)row.insert(row.end(),{0,0,197,0,0,0,0,0,0,0,0});return row;
}
Bytes Gear(unsigned slot,bool final=false,bool database=false,bool firstChange=false){
    Bytes row;const auto iid=7210u+slot;const auto index=targetIndices[slot];const bool armor=index==60381;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    std::uint8_t prefix=slot>=2&&slot<=4?7:0;
    if(final||firstChange){if(slot<=1)prefix=7;else if(slot==6)prefix=final&&!database?0:255;}
    row.push_back(prefix);AppendNumber(row,!final&&!firstChange&&(slot==1||slot==2)?200:136);AppendNumber(row,1);
    const auto endurance=static_cast<std::uint8_t>(slot==4?5:final&&(slot==3||slot>=5)?7:12);
    row.insert(row.end(),{13,endurance,145,0,0,0,0,0,6,static_cast<std::uint8_t>(armor&&!database?0:7),
        static_cast<std::uint8_t>(armor&&!database?0:8)});return row;
}
Bytes Foreign(bool database=false){
    Bytes row;if(database){AppendNumber(row,60380,2);AppendNumber(row,7239);}else{AppendNumber(row,7239);AppendNumber(row,60380,2);}
    row.push_back(7);AppendNumber(row,136);AppendNumber(row,1);row.insert(row.end(),{13,12,145,1,2,3,4,1,6,7,8});return row;
}
WorldFixtureLoad Load(bool reload=false){
    WorldFixtureLoad load;
    const auto add=[&](const Bytes& database,const Bytes& client){
        load.databaseRows.insert(load.databaseRows.end(),database.begin(),database.end());++load.databaseRows.front();
        load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());++load.clientRows.front();
    };
    if(!reload){constexpr unsigned counts[]{1,1,1,1,1,2,2};for(unsigned slot=0;slot<7;++slot)add(General(slot,counts[slot],true),General(slot,counts[slot]));}
    for(unsigned slot=0;slot<7;++slot){if(reload&&slot==4)continue;add(Gear(slot,reload,true),Gear(slot,reload));}return load;
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool other){
    const auto& p=profile.properties;
    if(profile.name!=(other?"PrefixOther":"PrefixFixture")||profile.characterClass||profile.face||profile.hair||p.level!=2||p.specialty||
       p.combatRole!=(other?255:0)||p.currentHp!=(other?77u:149u)||p.currentMp!=(other?88u:157u)||p.propertyPoints||
       p.skillPoints!=(other?5:0)||p.experience!=(other?17u:0u)||p.rage!=(other?9u:0u)||p.contribution||p.killed||p.map||
       p.x!=(other?98336u:x)||p.y!=y||p.z||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       profile.GeneralState()||profile.transientState||!profile.stateMarkers.Empty()||!profile.storage.empty()||!profile.skills.empty()||
       !profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.currencyItemId||
       !profile.armorModifierCorrections.empty()||profile.inventory.size()!=(other?1u:6u)||
       std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return iid!=0;}))return false;
    Bytes rows;if(other){rows={1};const auto row=Foreign();rows.insert(rows.end(),row.begin(),row.end());}else rows=Load(true).clientRows;
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);
    const auto size=mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size());encoded.resize(size);
    if(encoded!=Frame(4,rows))return false;
    for(const auto& item:profile.inventory){
        if(item.awaitingClaimReadback||item.currency||item.stackable||item.info!=136||item.quantity!=1||item.version!=145)return false;
        const auto slot=other?0u:item.id-7210u;if(!other&&(slot>=7||slot==4||item.index!=targetIndices[slot]))return false;
        const auto prefix=static_cast<std::uint8_t>(other||slot<=3?7:0);
        if(item.prefix!=prefix)return false;
        const bool armor=!other&&targetIndices[slot]==60381;
        const auto endurance=static_cast<std::uint8_t>(!other&&(slot==3||slot>=5)?7:12);
        if(armor){const auto& a=item.armor;
            if(!a.present||item.weapon.present||a.maximumEndurance!=13||a.currentEndurance!=endurance||a.protection!=6||a.correctedModifiers||
               a.extraAttack||a.extraMagic||a.extraDefense||a.extraHit||a.extraDodge)return false;
        }else{const auto& w=item.weapon;
            if(!w.present||item.armor.present||w.maximumEndurance!=13||w.currentEndurance!=endurance||w.protection!=6||
               w.extraAttack!=(other?1:0)||w.extraMagic!=(other?2:0)||w.extraDefense!=(other?3:0)||w.extraHit!=(other?4:0)||
               w.extraDodge!=(other?1:0)||w.upgradeLevel!=7||w.upgradeRate!=8)return false;
        }
    }
    return true;
}
bool LoadOwner(std::uint16_t port,SOCKET auth,MonsterViewer& owner,bool reload){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(owner.client,port,owner.row))return false;owner.requestRow=owner.row;
    if(!CheckStep(owner.Send(2,LoginCredentials("prefixacct",scripted?"fixturepass":"secret")),"log in prefix88 owner"))return false;
    if(scripted){const auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(owner.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)),"approve prefix88 owner"))return false;}
    auto roster=CharacterRecord(pid,"PrefixFixture",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(owner.Send(10,select)&&owner.Read()==Frame(4,Load(reload).clientRows)&&owner.Read()==player_trade_live::Snapshot(),
           "load exact prefix88 inventory and full neutral properties"))return false;
    const auto position=owner.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&owner.Read()==Frame(22,Bytes{0,0}),"load exact prefix88 map/calendar");
}
bool Consume(MonsterViewer& owner,unsigned sourceSlot,std::uint32_t remaining){
    auto body=Id(7200u+sourceSlot);AppendNumber(body,remaining);body.push_back(21);
    return CheckStep(owner.Read()==Frame(9,body),"consume exact prefix source count with reason21");
}
bool Changed(MonsterViewer& owner,unsigned slot,std::uint32_t remaining){
    return CheckStep(item_operation57_session::Request(owner,7200u+slot,7210u+slot)&&owner.Read()==Frame(92,Gear(slot,false,false,true)),
        "prefix exact full changed row including protection clear and low-byte identity")&&Consume(owner,slot,remaining);
}
bool Same(MonsterViewer& owner,unsigned slot,std::uint8_t endurance,std::uint32_t remaining){
    auto body=Id(7210u+slot);body.push_back(endurance);
    return CheckStep(item_operation57_session::Request(owner,7200u+slot,7210u+slot)&&owner.Read()==Frame(91,body),
        "same full prefix identity loses exactly5 endurance or destroys grade2 target")&&Consume(owner,slot,remaining);
}
bool Operate(MonsterViewer& owner){
    for(const auto pair:std::vector<std::pair<std::uint32_t,std::uint32_t>>{
        {7200,7200},{0,7210},{7200,0},{7200,7239},{7239,7210},{0xffffffffu,7210},{7200,0xffffffffu},{7210,7211},{7200,7201}})
        if(!item_operation57_session::Request(owner,pair.first,pair.second)||!item_operation57_session::Quiet(owner,INVALID_SOCKET))return false;
    if(!Changed(owner,0,0)||!Changed(owner,1,0)||!Changed(owner,2,0)||!Same(owner,3,7,0)||!Same(owner,4,0,0)||
       !item_operation57_session::Quiet(owner,INVALID_SOCKET)||!Changed(owner,5,1)||!Same(owner,5,7,0)||
       !Changed(owner,6,1)||!Same(owner,6,7,0)||!item_operation57_session::Quiet(owner,INVALID_SOCKET))return false;
    return item_operation57_session::Request(owner,7206,7210)&&item_operation57_session::Quiet(owner,INVALID_SOCKET);
}
bool Logout(MonsterViewer& owner,SOCKET auth){return CheckStep(shutdown(owner.client.value,SD_SEND)==0,"retire prefix88 transport")&&
    (auth==INVALID_SOCKET||CheckAuthLogout(auth,owner.sessionId,"release prefix88 Auth account",uid))&&
    CheckStep(SocketEnded(owner.client.value),"finish prefix88 transport retirement");}
} // namespace item_prefix_change_live

bool DriveLiveItemPrefixChange(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& finishBeforeReload){
    namespace prefix=item_prefix_change_live;
    fixtureWaitClock.Pause();MonsterViewer owner{"PrefixFixture","prefixacct",prefix::pid,prefix::uid,false,2};owner.x=prefix::x;owner.y=prefix::y;owner.z=0;
    if(!prefix::LoadOwner(port,auth,owner,false)||!item_operation57_session::Enter(owner)||!prefix::Operate(owner)||
       !prefix::Logout(owner,auth)||!finishBeforeReload())return false;
    MonsterViewer reload{"PrefixFixture","prefixacct",prefix::pid,prefix::uid,false,2};reload.x=prefix::x;reload.y=prefix::y;reload.z=0;
    return prefix::LoadOwner(port,auth,reload,true)&&prefix::Logout(reload,auth)&&
        CheckStep(listener.WorldPopulation()==0,"prefix88 loaded-only reload adds no second save");
}
