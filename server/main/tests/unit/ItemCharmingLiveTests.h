#pragma once

// Included after the shared world/operation57 fixture helpers.
namespace item_charming_live {
constexpr std::uint32_t uid=9210,pid=8291,x=90112,y=7168;
constexpr std::uint32_t ownReadback=0x7fff1100u,otherReadback=0x7fff1101u,fence=0x7fff1102u;
constexpr std::uint16_t targetIndices[]{60340,60341,60340,60342,60342,60340,60342};
using item_operation57_session::Id;

Bytes General(unsigned slot,std::uint32_t count,bool database=false){
    Bytes row;const auto iid=6600u+slot;const auto index=60330u+slot;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(0);AppendNumber(row,136);AppendNumber(row,count);
    if(database)row.insert(row.end(),{0,0,197,0,0,0,0,0,0,0,0});return row;
}
Bytes Gear(unsigned slot,bool changed=false,bool database=false,bool clearedFailure=false){
    Bytes row;const auto iid=6610u+slot;const auto index=targetIndices[slot];const bool armor=index==60342;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(0);AppendNumber(row,slot>=5&&!changed&&!clearedFailure?200:136);AppendNumber(row,1);
    row.insert(row.end(),{13,static_cast<std::uint8_t>(slot==6?1:12),145,
        static_cast<std::uint8_t>(changed&&(slot==0||slot==5)),static_cast<std::uint8_t>(changed&&slot==1),
        static_cast<std::uint8_t>(slot==6?10:changed&&slot==3),static_cast<std::uint8_t>(changed&&slot==2),
        static_cast<std::uint8_t>(changed&&slot==4),6,static_cast<std::uint8_t>(armor&&!database?0:7),
        static_cast<std::uint8_t>(armor&&!database?0:8)});return row;
}
Bytes Foreign(bool database=false){
    Bytes row;if(database){AppendNumber(row,60340,2);AppendNumber(row,6639);}else{AppendNumber(row,6639);AppendNumber(row,60340,2);}
    row.push_back(0);AppendNumber(row,136);AppendNumber(row,1);row.insert(row.end(),{13,12,145,1,2,3,4,1,6,7,8});return row;
}
WorldFixtureLoad Load(bool reload=false){
    WorldFixtureLoad load;
    const auto add=[&](const Bytes& database,const Bytes& client){
        load.databaseRows.insert(load.databaseRows.end(),database.begin(),database.end());++load.databaseRows.front();
        load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());++load.clientRows.front();
    };
    if(!reload){constexpr unsigned counts[]{2,1,1,3,1};for(unsigned slot=0;slot<5;++slot)add(General(slot,counts[slot],true),General(slot,counts[slot]));}
    for(unsigned slot=0;slot<(reload?6u:7u);++slot)add(Gear(slot,reload,true),Gear(slot,reload));return load;
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool other){
    const auto& p=profile.properties;
    if(profile.name!=(other?"CharmOther":"CharmFixture")||profile.characterClass||profile.face||profile.hair||p.level!=2||p.specialty||
       p.combatRole!=(other?255:0)||p.currentHp!=(other?77u:149u)||p.currentMp!=(other?88u:157u)||p.propertyPoints||
       p.skillPoints!=(other?5:0)||p.experience!=(other?17u:0u)||p.rage!=(other?9u:0u)||p.contribution||p.killed||p.map||
       p.x!=(other?90144u:x)||p.y!=y||p.z||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       profile.GeneralState()||profile.transientState||!profile.stateMarkers.Empty()||!profile.storage.empty()||!profile.skills.empty()||
       !profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.currencyItemId||
       !profile.armorModifierCorrections.empty()||profile.inventory.size()!=(other?1u:6u)||
       std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return iid!=0;}))return false;
    Bytes rows;if(other){rows={1};const auto row=Foreign();rows.insert(rows.end(),row.begin(),row.end());}else rows=Load(true).clientRows;
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);
    const auto size=mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size());encoded.resize(size);
    if(encoded!=Frame(4,rows))return false;
    for(const auto& item:profile.inventory){
        if(item.awaitingClaimReadback||item.currency||item.stackable||item.prefix||item.info!=136||item.quantity!=1||item.version!=145)return false;
        const auto slot=other?0u:item.id-6610u;if(!other&&(slot>=6||item.index!=targetIndices[slot]))return false;
        const bool armor=!other&&targetIndices[slot]==60342;
        const std::uint8_t attack=other?1:static_cast<std::uint8_t>(slot==0||slot==5),magic=other?2:static_cast<std::uint8_t>(slot==1);
        const std::uint8_t defense=other?3:static_cast<std::uint8_t>(slot==3),hit=other?4:static_cast<std::uint8_t>(slot==2),dodge=other?1:static_cast<std::uint8_t>(slot==4);
        if(armor){const auto& a=item.armor;
            if(!a.present||item.weapon.present||a.maximumEndurance!=13||a.currentEndurance!=12||a.protection!=6||a.correctedModifiers||
               a.extraAttack!=attack||a.extraMagic!=magic||a.extraDefense!=defense||a.extraHit!=hit||a.extraDodge!=dodge)return false;
        }else{const auto& w=item.weapon;
            if(!w.present||item.armor.present||w.maximumEndurance!=13||w.currentEndurance!=12||w.protection!=6||
               w.extraAttack!=attack||w.extraMagic!=magic||w.extraDefense!=defense||w.extraHit!=hit||w.extraDodge!=dodge||
               w.upgradeLevel!=7||w.upgradeRate!=8)return false;
        }
    }
    return true;
}
bool LoadOwner(std::uint16_t port,SOCKET auth,MonsterViewer& owner,bool reload){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(owner.client,port,owner.row))return false;owner.requestRow=owner.row;
    if(!CheckStep(owner.Send(2,LoginCredentials("charmacct",scripted?"fixturepass":"secret")),"log in charm82 owner"))return false;
    if(scripted){const auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(owner.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)),"approve charm82 owner"))return false;}
    auto roster=CharacterRecord(pid,"CharmFixture",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(owner.Send(10,select)&&owner.Read()==Frame(4,Load(reload).clientRows)&&owner.Read()==player_trade_live::Snapshot(),
           "load exact charm82 inventory and full neutral properties"))return false;
    const auto position=owner.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&owner.Read()==Frame(22,Bytes{0,0}),"load exact charm82 map/calendar");
}
bool Consume(MonsterViewer& owner,unsigned sourceSlot,std::uint32_t remaining){
    auto body=Id(6600u+sourceSlot);AppendNumber(body,remaining);body.push_back(21);
    return CheckStep(owner.Read()==Frame(9,body),"consume exact charm source count with reason21");
}
bool Success(MonsterViewer& owner,unsigned targetSlot,unsigned sourceSlot,std::uint32_t remaining){
    return CheckStep(item_operation57_session::Request(owner,6600u+sourceSlot,6610u+targetSlot)&&owner.Read()==Frame(92,Gear(targetSlot,true)),
        "charm full target row increments selected stat and retains all metadata")&&Consume(owner,sourceSlot,remaining);
}
bool Operate(MonsterViewer& owner){
    for(const auto pair:std::vector<std::pair<std::uint32_t,std::uint32_t>>{
        {6600,6600},{0,6610},{6600,0},{6600,6639},{6639,6610},{0xffffffffu,6610},{6600,0xffffffffu},{6610,6611},{6600,6601}})
        if(!item_operation57_session::Request(owner,pair.first,pair.second)||!item_operation57_session::Quiet(owner,INVALID_SOCKET))return false;
    constexpr std::uint32_t remaining[]{1,0,0,2,0};
    for(unsigned slot=0;slot<5;++slot)if(!Success(owner,slot,slot,remaining[slot]))return false;
    if(!Success(owner,5,0,0)||!CheckStep(item_operation57_session::Request(owner,6603,6616)&&owner.Read()==Frame(92,Gear(6,false,false,true)),
        "protected capped shield charm clears flag without losing endurance or protection count")||!Consume(owner,3,1)||
        !item_operation57_session::Quiet(owner,INVALID_SOCKET))return false;
    auto destroyed=Id(6616);destroyed.push_back(0);
    if(!CheckStep(item_operation57_session::Request(owner,6603,6616)&&owner.Read()==Frame(91,destroyed),
        "unprotected capped charm destroys endurance1 shield without grade40 compensation")||!Consume(owner,3,0)||
        !item_operation57_session::Quiet(owner,INVALID_SOCKET))return false;
    return item_operation57_session::Request(owner,6603,6610)&&item_operation57_session::Quiet(owner,INVALID_SOCKET);
}
bool Logout(MonsterViewer& owner,SOCKET auth){return CheckStep(shutdown(owner.client.value,SD_SEND)==0,"retire charm82 transport")&&
    (auth==INVALID_SOCKET||CheckAuthLogout(auth,owner.sessionId,"release charm82 Auth account",uid))&&
    CheckStep(SocketEnded(owner.client.value),"finish charm82 transport retirement");}
} // namespace item_charming_live

bool DriveLiveItemCharming(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& finishBeforeReload){
    namespace charm=item_charming_live;
    fixtureWaitClock.Pause();MonsterViewer owner{"CharmFixture","charmacct",charm::pid,charm::uid,false,2};owner.x=charm::x;owner.y=charm::y;owner.z=0;
    if(!charm::LoadOwner(port,auth,owner,false)||!item_operation57_session::Enter(owner)||!charm::Operate(owner)||
       !charm::Logout(owner,auth)||!finishBeforeReload())return false;
    MonsterViewer reload{"CharmFixture","charmacct",charm::pid,charm::uid,false,2};reload.x=charm::x;reload.y=charm::y;reload.z=0;
    return charm::LoadOwner(port,auth,reload,true)&&charm::Logout(reload,auth)&&
        CheckStep(listener.WorldPopulation()==0,"charm82 loaded-only reload adds no second save");
}
