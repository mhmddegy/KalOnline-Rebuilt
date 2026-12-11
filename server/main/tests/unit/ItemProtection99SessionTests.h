#pragma once

namespace item_protection99_session {
constexpr WorldFixtureStats stats{149,157,60,5};
constexpr std::uint32_t uid=9190,pid=8271,x=81920,y=7168;
constexpr std::uint32_t ownReadback=0x7fff1000u,otherReadback=0x7fff1001u,fence=0x7fff1002u;
using item_operation57_session::Id;

bool IsArmor(std::uint16_t index){return index==60302||index==60309;}
Bytes General(std::uint32_t iid,std::uint16_t index,std::uint32_t count,bool database=false){
    Bytes row;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(0);AppendNumber(row,136);AppendNumber(row,count);
    if(database)row.insert(row.end(),{0,0,197,0,0,0,0,0,0,0,0});return row;
}
Bytes Gear(std::uint32_t iid,std::uint16_t index,std::uint8_t count,bool protectedItem=false,bool database=false){
    Bytes row;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(0);AppendNumber(row,protectedItem?200:136);AppendNumber(row,1);
    const bool armor=IsArmor(index);
    row.insert(row.end(),{13,12,145,1,2,3,4,1,count,static_cast<std::uint8_t>(armor&&!database?0:7),
        static_cast<std::uint8_t>(armor&&!database?0:8)});
    return row;
}
WorldFixtureLoad Load(bool reload=false){
    WorldFixtureLoad load;
    const auto add=[&](const Bytes& db,const Bytes& client){
        load.databaseRows.insert(load.databaseRows.end(),db.begin(),db.end());++load.databaseRows.front();
        load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());++load.clientRows.front();
    };
    if(!reload)add(General(6430,60300,4,true),General(6430,60300,4));
    constexpr std::uint16_t indices[]{60301,60308,60302,60309};
    for(unsigned n=0;n<4;++n){
        const auto count=static_cast<std::uint8_t>((n&1u)+(reload?1u:0u));
        add(Gear(6431+n,indices[n],count,reload,true),Gear(6431+n,indices[n],count,reload));
    }
    add(General(6449,60303,2,true),General(6449,60303,2));return load;
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool other){
    const auto& p=profile.properties;
    if(profile.name!=(other?"ProtectOther":"ProtectFixture")||profile.characterClass||profile.face||profile.hair||p.level!=2||p.specialty||
       p.combatRole!=(other?255:0)||p.currentHp!=(other?77u:149u)||p.currentMp!=(other?88u:157u)||p.propertyPoints||
       p.skillPoints!=(other?5:0)||p.experience!=(other?17u:0u)||p.rage!=(other?9u:0u)||p.contribution||p.killed||p.map||
       p.x!=(other?81952u:x)||p.y!=y||p.z||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       profile.GeneralState()||profile.transientState||!profile.stateMarkers.Empty()||!profile.storage.empty()||!profile.skills.empty()||
       !profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.currencyItemId||
       !profile.armorModifierCorrections.empty()||profile.inventory.size()!=(other?1u:5u)||
       std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return iid!=0;}))return false;
    Bytes expected;
    if(other){expected={1};const auto row=Gear(6469,60301,1);expected.insert(expected.end(),row.begin(),row.end());}
    else expected=Load(true).clientRows;
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);
    const auto size=mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size());encoded.resize(size);
    if(encoded!=Frame(4,expected))return false;
    for(const auto& item:profile.inventory){
        const bool general=item.id==6449;
        if(item.awaitingClaimReadback||item.currency||item.prefix||item.stackable!=general||item.version!=(general?197:145))return false;
        if(general){if(item.weapon.present||item.armor.present)return false;continue;}
        const auto count=other?1:1+static_cast<int>((item.id-6431)&1u);
        if(IsArmor(item.index)){
            const auto& a=item.armor;
            if(!a.present||item.weapon.present||a.maximumEndurance!=13||a.currentEndurance!=12||a.protection!=count||
               a.extraAttack!=1||a.extraMagic!=2||a.extraDefense!=3||a.extraHit!=4||a.extraDodge!=1||a.correctedModifiers)return false;
        }else{
            const auto& w=item.weapon;
            if(!w.present||item.armor.present||w.maximumEndurance!=13||w.currentEndurance!=12||w.protection!=count||
               w.extraAttack!=1||w.extraMagic!=2||w.extraDefense!=3||w.extraHit!=4||w.extraDodge!=1||w.upgradeLevel!=7||w.upgradeRate!=8)return false;
        }
    }
    return true;
}
bool Apply(MonsterViewer& owner,SOCKET database,unsigned slot){
    constexpr std::uint16_t indices[]{60301,60308,60302,60309};
    const auto iid=6431u+slot;const auto index=indices[slot];const auto count=static_cast<std::uint8_t>(1+(slot&1u));
    auto write=Id(iid);AppendNumber(write,pid);AppendNumber(write,64);write.push_back(1);AppendNumber(write,index,2);
    AppendNumber(write,slot<2?0x000d9101u:0x000d9100u);AppendNumber(write,slot<2?0x02000400u:0x00030001u);write.push_back(count);
    const auto remaining=3u-slot;auto quantity=Id(6430);AppendNumber(quantity,remaining);quantity.push_back(21);
    auto debit=Id(6430);AppendNumber(debit,pid);AppendNumber(debit,60300,2);
    if(remaining){AppendNumber(debit,0xffffffffu);debit.push_back(21);}
    else{AppendNumber(debit,1);debit.push_back(21);AppendNumber(debit,0xc500);debit.insert(debit.end(),8,0);}
    return CheckStep(item_operation57_session::Request(owner,6430,iid)&&
        (database==INVALID_SOCKET||ReadFrame(database)==Frame(21,write))&&owner.Read()==Frame(92,Gear(iid,index,count,true))&&
        owner.Read()==Frame(9,quantity)&&(database==INVALID_SOCKET||ReadFrame(database)==Frame(remaining?8:3,debit)),
        "protect exact full target Data21/S2C92 before reason21 source debit/deletion");
}
bool Operate(MonsterViewer& owner,SOCKET database){
    for(const auto pair:std::vector<std::pair<std::uint32_t,std::uint32_t>>{
        {6430,6430},{0,6431},{6430,0},{6430,6469},{6469,6431},{0xffffffffu,6431},{6430,0xffffffffu},
        {6431,6432},{6430,6449},{6449,6431}})
        if(!item_operation57_session::Request(owner,pair.first,pair.second)||!item_operation57_session::Quiet(owner,database))return false;
    for(unsigned n=0;n<4;++n)if(!Apply(owner,database,n))return false;
    return item_operation57_session::Request(owner,6430,6431)&&item_operation57_session::Quiet(owner,database);
}
bool LogoutLoaded(SOCKET auth,SOCKET database,MonsterViewer& owner){
    return CheckStep(shutdown(owner.client.value,SD_SEND)==0,"retire loaded-only protection99 selection")&&
        CheckAuthLogout(auth,owner.sessionId,"release protection99 account",uid)&&
        CheckStep(SocketEnded(owner.client.value)&&SocketsQuiet(database),"protection99 loaded-only reload emits no second save");
}
} // namespace item_protection99_session

bool DriveItemProtection99(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener){
    namespace protect=item_protection99_session;
    fixtureWaitClock.Pause();MonsterViewer owner{"ProtectFixture","protectacct",protect::pid,protect::uid,false,2};owner.x=protect::x;owner.y=protect::y;owner.z=0;
    if(!LoadScriptedWorldViewer(port,auth,database,owner,protect::stats,protect::Load())||!item_operation57_session::Enter(owner)||
       !item_operation57_session::EntryWrite(database,owner)||!protect::Operate(owner,database)||
       !LogoutScriptedWorldViewer(auth,database,owner,protect::stats))return false;
    MonsterViewer reload{"ProtectFixture","protectacct",protect::pid,protect::uid,false,2};reload.x=protect::x;reload.y=protect::y;reload.z=0;
    return LoadScriptedWorldViewer(port,auth,database,reload,protect::stats,protect::Load(true))&&protect::LogoutLoaded(auth,database,reload)&&
        CheckStep(listener.WorldPopulation()==0,"protection99 retirement clears entered resident");
}
