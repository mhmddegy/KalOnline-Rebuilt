#pragma once

namespace item_operation57_session {
constexpr WorldFixtureStats stats{149,157,60,5};
constexpr std::uint32_t uid=9180,pid=8261,x=73792,y=7168;
constexpr std::uint32_t ownReadback=0x7fff0f00u,otherReadback=0x7fff0f01u,fence=0x7fff0f02u;
Bytes Id(std::uint32_t value){Bytes b;AppendNumber(b,value);return b;}
Bytes Simple(std::uint32_t iid,std::uint16_t index,std::uint32_t count,std::uint8_t version,bool database=false){
    Bytes b;
    if(database){AppendNumber(b,index,2);AppendNumber(b,iid);}else{AppendNumber(b,iid);AppendNumber(b,index,2);}
    b.push_back(0);AppendNumber(b,iid==6404?0:136);AppendNumber(b,count);
    if(database)b.insert(b.end(),{0,0,version,0,0,0,0,0,0,0,0});return b;
}
Bytes Gear(std::uint32_t iid,std::uint16_t index,std::uint8_t current,bool database=false,bool foreign=false){
    Bytes b;
    if(database){AppendNumber(b,index,2);AppendNumber(b,iid);}else{AppendNumber(b,iid);AppendNumber(b,index,2);}
    b.push_back(0);AppendNumber(b,foreign?136:0);AppendNumber(b,1);
    const bool armor=index>=60286&&index<=60291;
    b.insert(b.end(),{5,current,145,1,2,3,4,1,6,static_cast<std::uint8_t>(armor&&!database?0:7),static_cast<std::uint8_t>(armor&&!database?0:8)});
    return b;
}
WorldFixtureLoad Load(bool reloaded=false){
    WorldFixtureLoad load;
    const auto add=[&](const Bytes& db,const Bytes& client){
        load.databaseRows.insert(load.databaseRows.end(),db.begin(),db.end());++load.databaseRows.front();
        load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());++load.clientRows.front();
    };
    const auto simple=[&](std::uint32_t iid,std::uint16_t index,std::uint32_t count,std::uint8_t version){add(Simple(iid,index,count,version,true),Simple(iid,index,count,version));};
    const auto gear=[&](std::uint32_t iid,std::uint16_t index,std::uint8_t current){add(Gear(iid,index,current,true),Gear(iid,index,current));};
    if(!reloaded)simple(6400,60280,2,197);
    gear(6401,60281,reloaded?5:3);simple(6402,60282,2,197);
    if(!reloaded)simple(6403,60283,2,197);
    simple(6404,60292,100,222);gear(6406,60281,5);gear(6407,60281,0);gear(6408,60281,reloaded?2:0);
    if(!reloaded)simple(6409,60280,8,198);
    for(unsigned slot=0;slot<8;++slot)gear(6410+slot,static_cast<std::uint16_t>(60284+slot),reloaded?5:4);
    return load;
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool other){
    const auto& p=profile.properties;
    if(profile.name!=(other?"Op57Other":"Op57Fixture")||profile.characterClass||profile.face||profile.hair||p.level!=2||p.specialty||
       p.combatRole!=(other?255:0)||p.currentHp!=(other?77u:149u)||p.currentMp!=(other?88u:157u)||p.propertyPoints||
       p.skillPoints!=(other?5:0)||p.experience!=(other?17u:0u)||p.rage!=(other?9u:0u)||p.contribution||p.killed||p.map||
       p.x!=x||p.y!=y||p.z||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       profile.GeneralState()||profile.transientState||!profile.stateMarkers.Empty()||!profile.storage.empty()||!profile.skills.empty()||
       !profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||
       profile.currencyItemId!=(other?0u:6404u)||profile.inventory.size()!=(other?1u:14u))return false;
    Bytes expected;
    if(other){expected={1};const auto row=Gear(6429,60281,1,false,true);expected.insert(expected.end(),row.begin(),row.end());}
    else expected=Load(true).clientRows;
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);
    const auto size=mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size());encoded.resize(size);
    if(encoded!=Frame(4,expected))return false;
    // Version is not part of General client rows; check every retained runtime field separately.
    for(const auto& item:profile.inventory){
        const bool simple=item.id==6402||item.id==6404;
        if(item.awaitingClaimReadback||item.stackable!=simple||item.currency!=(item.id==6404)||
           item.version!=(item.id==6402?197:item.id==6404?222:145))return false;
        if(simple){if(item.weapon.present||item.armor.present)return false;}
        else if(item.index<60286){
            const auto& w=item.weapon;
            if(!w.present||item.armor.present||w.extraAttack!=1||w.extraMagic!=2||w.extraDefense!=3||w.extraHit!=4||
               w.extraDodge!=1||w.protection!=6||w.upgradeLevel!=7||w.upgradeRate!=8)return false;
        }else{
            const auto& a=item.armor;
            if(!a.present||item.weapon.present||a.extraAttack!=1||a.extraMagic!=2||a.extraDefense!=3||a.extraHit!=4||
               a.extraDodge!=1||a.protection!=6||a.correctedModifiers)return false;
        }
    }
    return true;
}
bool Request(MonsterViewer& owner,std::uint32_t source,std::uint32_t target){auto b=Id(source);AppendNumber(b,target);return owner.Send(57,b);}
bool Quiet(MonsterViewer& owner,SOCKET database){
    if(!GroundViewerQuiet(owner))return false;
    if(database==INVALID_SOCKET||SocketsQuiet(database))return true;
    std::array<char,512> pending{};
    const auto count=recv(database,pending.data(),static_cast<int>(pending.size()),MSG_PEEK);
    std::fprintf(stderr,"Item57 unexpected Data bytes (peek=%d):",count);
    for(int n=0;n<count;++n)std::fprintf(stderr,"%02X",static_cast<unsigned char>(pending[n]));
    std::fputc('\n',stderr);
    return CheckStep(false,"keep operation57 Data quiet without consuming unexpected frames");
}
bool EntryWrite(SOCKET database,const MonsterViewer& owner){
    auto body=Id(owner.worldId);AppendNumber(body,owner.pid);
    const auto actual=ReadFrame(database);
    if(actual!=Frame(70,body)||FixtureOptionEnabled("MAINSVRT_TEST_SESSION_TRACE")){
        std::fputs("Item57 exact entry Data frame:",stderr);
        for(const auto byte:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(byte));std::fputc('\n',stderr);
    }
    // Original458270 sends this one registered-world/PID lookup after client28.
    return CheckStep(actual==Frame(70,body),"assert exact operation57 entry Data70 before item quiet checks");
}
bool Repair(MonsterViewer& owner,SOCKET database,std::uint32_t source,std::uint16_t index,std::uint8_t version,
            std::uint32_t target,std::uint8_t endurance,std::uint32_t remaining){
    auto end=Id(target);end.push_back(endurance);auto write=Id(target);AppendNumber(write,pid);write.push_back(endurance);
    auto quantity=Id(source);AppendNumber(quantity,remaining);quantity.push_back(21);
    auto debit=Id(source);AppendNumber(debit,pid);AppendNumber(debit,index,2);
    if(remaining){AppendNumber(debit,0xffffffffu);debit.push_back(21);}
    else{AppendNumber(debit,1);debit.push_back(21);AppendNumber(debit,static_cast<std::uint32_t>(version)<<8);debit.insert(debit.end(),8,0);}
    return CheckStep(Request(owner,source,target)&&owner.Read()==Frame(91,end)&&
        (database==INVALID_SOCKET||ReadFrame(database)==Frame(18,write))&&owner.Read()==Frame(9,quantity)&&
        (database==INVALID_SOCKET||ReadFrame(database)==Frame(remaining?8:3,debit)),"repair exact target first, then reason21 source debit/deletion");
}
bool Operate(MonsterViewer& owner,SOCKET database){
    for(const auto pair:std::vector<std::pair<std::uint32_t,std::uint32_t>>{
        {6400,6400},{0,6401},{6400,0},{6400,6429},{6429,6401},{0xffffffffu,6401},{6400,0xffffffffu},
        {6404,6401},{6401,6400},{6400,6404},{6402,6401},{6400,6406}})
        if(!Request(owner,pair.first,pair.second)||!Quiet(owner,database))return false;
    if(!Request(owner,6401,6407)||!Quiet(owner,database)||!owner.Send(63,Id(6407))||!Quiet(owner,database))return false;
    if(!Repair(owner,database,6400,60280,197,6401,4,1)||!Repair(owner,database,6400,60280,197,6401,5,0)||
       !Repair(owner,database,6403,60283,197,6408,1,1)||!Repair(owner,database,6403,60283,197,6408,2,0))return false;
    for(unsigned slot=0;slot<8;++slot)if(!Repair(owner,database,6409,60280,198,6410+slot,5,7-slot))return false;
    return Request(owner,6402,6406)&&Quiet(owner,database);
}
bool LogoutLoaded(SOCKET auth,SOCKET database,MonsterViewer& owner){
    return CheckStep(shutdown(owner.client.value,SD_SEND)==0,"retire loaded-only operation57 selection")&&
        CheckAuthLogout(auth,owner.sessionId,"release operation57 account",uid)&&
        CheckStep(SocketEnded(owner.client.value)&&SocketsQuiet(database),"loaded-only reload emits no extra full save");
}
bool Enter(MonsterViewer& owner){
    const auto appearance=owner.WorldAppearance();
    return CheckStep(owner.Send(11,Bytes{1,0,0,0,0}),"enter operation57 world with original-bound Z0")&&
        CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,owner.x,&appearance,0,0,owner.y)&&
        CheckStep(owner.Read()==Frame(28,Bytes{0}),"finish operation57 world entry");
}
} // namespace item_operation57_session

bool DriveItemOperation57(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener){
    namespace op=item_operation57_session;
    fixtureWaitClock.Pause();MonsterViewer owner{"Op57Fixture","op57acct",op::pid,op::uid,false,2};owner.x=op::x;owner.y=op::y;owner.z=0;
    if(!LoadScriptedWorldViewer(port,auth,database,owner,op::stats,op::Load())||!op::Enter(owner)||!op::EntryWrite(database,owner)||
       !op::Operate(owner,database)||!LogoutScriptedWorldViewer(auth,database,owner,op::stats))return false;
    MonsterViewer reload{"Op57Fixture","op57acct",op::pid,op::uid,false,2};reload.x=op::x;reload.y=op::y;reload.z=0;
    return LoadScriptedWorldViewer(port,auth,database,reload,op::stats,op::Load(true))&&op::LogoutLoaded(auth,database,reload)&&
        CheckStep(listener.WorldPopulation()==0,"operation57 retirement clears entered owner");
}
