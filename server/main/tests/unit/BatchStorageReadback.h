#pragma once
constexpr std::uint32_t batchFirstReadback=0x7fff0e00u,batchFinalReadback=0x7fff0e05u;
bool MatchesBatchStorageReadback(const mainsvrt::CharacterProfile& profile,std::uint32_t session,
                                batch_storage_session::DynamicIds ids){
    using namespace batch_storage_session;
    const auto& p=profile.properties;
    const bool foreign=session==batchFinalReadback&&profile.name=="BatchOther";
    const bool flags=session==batchFinalReadback&&profile.name=="BatchFlags";
    const bool peer=session==batchFinalReadback&&profile.name=="BatchPeer";
    const unsigned stage=session-batchFirstReadback;
    const char* name=flags?"BatchFlags":foreign?"BatchOther":peer?"BatchPeer":stage<2?"BatchStoreA":stage==2?"BatchMoney":"BatchStack";
    if(profile.name!=name||profile.characterClass||profile.face||profile.hair||profile.revivalId||
       p.level!=2||p.specialty||p.combatRole!=(foreign?255:0)||p.currentHp!=(foreign?77u:149u)||p.currentMp!=(foreign?88u:157u)||
       p.skillPoints!=(foreign?5:0)||p.propertyPoints||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||p.contribution||p.killed||p.map||
       p.x!=57344||p.y!=7168||p.z||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       profile.GeneralState()||profile.blocking||!profile.skills.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||
       !profile.stateMarkers.Empty()||profile.weapon.itemId)return false;
    WorldFixtureLoad expected;
    if(flags)Add(expected,Simple(6215,60232,1020,136,207,7,true),Simple(6215,60232,1020,136,207));
    else if(foreign){
        auto db=Gear(0,true),client=Gear(0);mainsvrt::protocol::WriteU32(db.data()+2,6229);mainsvrt::protocol::WriteU32(client.data(),6229);
        db[15]=client[15]=13;db[16]=client[16]=12;db[17]=client[17]=145;Add(expected,db,client);
        Stored(expected,Simple(6227,60230,7,24,146,7,true));
    }else if(peer)Stored(expected,Simple(6228,60230,7,24,145,7,true));
    else if(stage<2)expected=Load(0,stage?2:1);
    else if(stage==2)Add(expected,Simple(ids.money,60232,990,136,0,0,true,false),Simple(ids.money,60232,990,136,0,0));
    else expected=Load(2,1,ids);
    Bytes actual(3+mainsvrt::protocol::maxInventoryPacketSize);
    const auto size=mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,actual.data(),actual.size());actual.resize(size);
    if(actual!=Frame(4,expected.clientRows)||profile.storage.size()!=expected.storageRows.front())return false;
    for(std::size_t i=1;i<expected.storageRows.size();i+=26){
        const auto id=ReadNumber(expected.storageRows,i+2);const auto row=profile.storage.find(static_cast<std::int32_t>(id));
        if(row==profile.storage.end()||!std::equal(row->second.begin(),row->second.end(),expected.storageRows.begin()+i))return false;
    }
    std::uint32_t wallet=0;
    for(std::size_t i=1;i<expected.databaseRows.size();i+=26){
        const auto id=ReadNumber(expected.databaseRows,i+2);const auto entry=std::find_if(profile.inventory.begin(),profile.inventory.end(),[&](const auto& v){return v.id==id;});
        if(entry==profile.inventory.end()||entry->version!=expected.databaseRows[i+17]||entry->awaitingClaimReadback)return false;
        if(entry->currency)wallet=entry->id;
    }
    return profile.currencyItemId==wallet;
}
