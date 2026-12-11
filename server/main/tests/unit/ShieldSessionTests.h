// Included after ArmorSessionTests.h inside the socket fixture namespace.
bool CheckShieldWeaponDefinitions(const mainsvrt::CItemDefinitions& definitions)
{
    const auto shield = definitions.Find(60035, 1);
    const auto oneHand = definitions.Find(60002, 1);
    const auto twoHand = definitions.Find(60036, 1);
    if (!CheckStep(shield.kind == mainsvrt::InventoryItemKind::Armor && shield.armor.slot == mainsvrt::ArmorSlot::Shield &&
                   shield.armor.minimumLevel == 1 && oneHand.weapon.subtype == mainsvrt::WeaponSubtype::Sword &&
                   twoHand.kind == mainsvrt::InventoryItemKind::Weapon && twoHand.weapon.subtype == mainsvrt::WeaponSubtype::Sword2h,
                   "retain explicit shield and sword2h subtype metadata and limit requirements")) return false;
    Bytes unsupported{1};
    AppendPersistedItem(unsupported, 60036, 5448, 1, 0);
    mainsvrt::protocol::WriteU32(unsupported.data() + 8, 0x101);
    const auto rejected = [&] {
        const auto* cursor = unsupported.data();
        std::vector<mainsvrt::protocol::InventoryItem> items;
        return !mainsvrt::protocol::DecodeCharacterInventory(cursor, unsupported.data() + unsupported.size(), definitions, 1, items);
    };
    if (!CheckStep(rejected(), "reject unrecovered sword2h wear-bonus rows instead of applying guessed effects")) return false;
    mainsvrt::protocol::WriteU32(unsupported.data() + 8, 0);
    mainsvrt::protocol::WriteU32(unsupported.data() + 12, 2);
    return CheckStep(rejected(), "reject unsupported stacked sword2h rows");
}

bool DriveShieldTwoHand(std::uint16_t port, SOCKET auth, SOCKET database, mainsvrt::CClientListener& listener,
                        mainsvrt::CIOWaitLoop&)
{
    constexpr WorldFixtureStats stats{149,157,60,5};
    WorldFixtureLoad carried;
    AppendArmorFixture(carried,5445,60035);
    AppendWorldFixtureSword(carried,5447,60002,FixtureWear::Equipped);
    AppendWorldFixtureSword(carried,5448,60036);
    AppendWorldFixtureSword(carried,5452,60040);
    AppendWorldFixtureSword(carried,5453,60041);
    AppendArmorFixture(carried,5454,60038);
    AppendArmorFixture(carried,5455,60039);
    AppendArmorFixture(carried,5456,60042);
    AppendArmorFixture(carried,5457,60035);
    carried.verifyEquipment=true;
    carried.activationNotices={RecoveryNotice(17,1000)};
    carried.defense=0;carried.dodge=1;carried.absorption=0;
    WorldFixtureLoad foreign;
    AppendArmorFixture(foreign,5449,60035);
    MonsterViewer owner{fixtureCharacterName,"fixtureacct",characterId,accountId,true,2};
    MonsterViewer observer{rosterCharacterName,"fixtureroster",rosterCharacterId,rosterAccountId,false,2};
    if (!LoadScriptedWorldViewer(port,auth,database,owner,stats,carried) ||
        !CheckStep(owner.Send(65,ItemUseRequest(5445))&&owner.Send(65,ItemUseRequest(5448)),"ignore shield and two-hand requests before entry") ||
        !EnterScriptedWorldViewer(database,owner) || !LoadScriptedWorldViewer(port,auth,database,observer,stats,foreign) ||
        !EnterScriptedWorldViewer(database,observer,{&owner,60002})) return false;
    const auto change=[&](bool on,unsigned iid,unsigned index,std::initializer_list<Bytes> props) {
        return CheckManualEquipmentChange(owner,database,on,iid,static_cast<std::uint16_t>(index),props,&observer);
    };
    const auto quiet=[&] {
        return CheckStep(owner.Send(27,{})&&owner.Read()==Frame(93,Bytes{1})&&observer.Send(27,{})&&
                         observer.Read()==Frame(93,Bytes{1})&&SocketsQuiet(database),"preserve both slots and Data on quiet equipment conflict");
    };
    const auto deny=[&](unsigned iid,unsigned reason) {
        return CheckStep(owner.Send(65,ItemUseRequest(iid))&&owner.Read()==Frame(67,Bytes{static_cast<std::uint8_t>(reason)}),
                         "apply requirements and ordinary slot denial before quiet cross-slot conflict");
    };
    if (!change(true,5445,60035,{RecoveryNotice(15,6)}) || !deny(5448,10) || !deny(5452,12) || !deny(5453,12) ||
        !deny(5454,12) || !deny(5455,12) || !deny(5457,10) ||
        !CheckStep(owner.Send(65,ItemUseRequest(5445))&&owner.Send(65,ItemUseRequest(5449))&&owner.Send(65,Bytes{1,2,3})&&owner.Send(66,Bytes{1,2,3}),
                   "probe repeat foreign and truncated shield requests") || !quiet() ||
        !change(false,5447,60002,{RecoveryNotice(17,0xffff)}) ||
        !CheckStep(owner.Send(65,ItemUseRequest(5448)),"request sword2h with only shield equipped") || !quiet() ||
        !change(false,5445,60035,{RecoveryNotice(15,0)}) ||
        !change(true,5448,60036,{RecoveryNotice(9,1016),RecoveryNotice(17,1000)}) ||
        !CheckStep(owner.Send(65,ItemUseRequest(5445))&&owner.Send(65,ItemUseRequest(5448)),"request shield against bit12 and repeat sword2h") ||
        !quiet() || !deny(5454,12) || !deny(5455,12) ||
        !change(false,5448,60036,{RecoveryNotice(9,16),RecoveryNotice(17,0xffff)}) ||
        !change(true,5445,60035,{RecoveryNotice(15,6)}) ||
        !change(true,5447,60002,{RecoveryNotice(17,1000)}) ||
        !change(true,5456,60042,{RecoveryNotice(15,8)}) ||
        !change(false,5445,60035,{RecoveryNotice(15,2)}) ||
        !change(false,5456,60042,{RecoveryNotice(15,0)}) || !quiet()) return false;

    fixtureChatTick.store(monsterFixtureStartTick);
    const auto spawn=owner.Read();
    const auto monsterId=spawn.size()==46?ReadNumber(spawn,5):0;
    if (!CheckStep(monsterId&&spawn==FixtureMonsterCreate(60001,monsterId,128,133,1)&&observer.Read()==spawn,"spawn neutral shield attacker")) return false;
    fixtureChatTick.store(monsterFixtureStartTick-1);listener.SeedHandshake(9);
    Bytes request{1};AppendNumber(request,monsterId);
    Bytes miss;AppendNumber(miss,owner.worldId);AppendNumber(miss,monsterId);miss.insert(miss.end(),5,0);
    if (!CheckStep(owner.Send(15,request)&&owner.Read()==Frame(62,miss)&&observer.Read()==Frame(62,miss),"provoke shield retaliation without damaging the monster")) return false;
    const auto hit=[&](DWORD tick,unsigned loss) {
        listener.SeedHandshake(3);fixtureChatTick.store(tick);
        Bytes body;AppendNumber(body,monsterId);AppendNumber(body,owner.worldId);AppendNumber(body,loss,2);body.insert(body.end(),{0,0,1});
        return CheckStep(owner.Read()==Frame(62,body)&&observer.Read()==Frame(62,body)&&SocketsQuiet(database),"measure shield defense with neutral zero block-stat RNG path");
    };
    if (!hit(monsterFixtureStartTick,25)||!change(true,5445,60035,{RecoveryNotice(15,6)})||
        !hit(monsterFixtureStartTick+900,19)||!change(false,5445,60035,{RecoveryNotice(15,0)})||
        !hit(monsterFixtureStartTick+1800,25)||!LogoutScriptedWorldViewer(auth,database,observer,stats,&owner)||
        !LogoutScriptedWorldViewer(auth,database,owner,{80,157,60,5})) return false;

    const auto retained=FixtureMonsterCreate(60001,monsterId,128,133,1,0xe000);
    fixtureChatTick.store(monsterFixtureStartTick-1);
    for (const bool shieldFirst : {true,false}) {
        WorldFixtureLoad load;
        if (shieldFirst) {
            AppendArmorFixture(load,0x80000001u,60035,1);
            AppendWorldFixtureSword(load,5448,60036,FixtureWear::Equipped);
            mainsvrt::protocol::WriteU32(load.clientRows.data()+34,0);
            load.activationNotices={RecoveryNotice(15,6)};
        } else {
            AppendWorldFixtureSword(load,0x80000002u,60036,FixtureWear::Equipped);
            AppendArmorFixture(load,5445,60035,1,0,0,0);
            load.activationNotices={RecoveryNotice(9,1016),RecoveryNotice(17,1000)};
        }
        std::rotate(load.databaseRows.begin()+1,load.databaseRows.begin()+27,load.databaseRows.end());
        load.verifyEquipment=true;load.defense=shieldFirst?6:0;load.dodge=1;load.absorption=0;
        MonsterViewer restored{fixtureCharacterName,"fixtureacct",characterId,accountId,!shieldFirst,2,60036};
        std::array<std::uint16_t,7> slots{};slots[1]=shieldFirst?60035:0;
        ScriptedWorldScene scene;scene.selfArmor=&slots;scene.nearMonster=&retained;
        if (!LoadScriptedWorldViewer(port,auth,database,restored,stats,load)||
            !CheckStep(ReadFrame(database)==Frame(5,ItemUseRequest(shieldFirst?5448:5445))&&SocketsQuiet(database),
                       "resolve loaded conflict by signed IID despite reversed delivery with one exact DB5")||
            !EnterScriptedWorldViewer(database,restored,scene)) return false;
        if (shieldFirst) {
            if (!CheckStep(restored.Send(65,ItemUseRequest(5448))&&restored.Send(27,{})&&restored.Read()==Frame(93,Bytes{1})&&SocketsQuiet(database),
                           "retain loaded shield winner against sword2h") ||
                !CheckManualEquipmentChange(restored,database,false,0x80000001u,60035,{RecoveryNotice(15,0)})) return false;
        } else {
            if (!CheckStep(restored.Send(65,ItemUseRequest(5445))&&restored.Send(27,{})&&restored.Read()==Frame(93,Bytes{1})&&SocketsQuiet(database),
                           "retain loaded sword2h bit12 winner against shield") ||
                !CheckManualEquipmentChange(restored,database,false,0x80000002u,60036,{RecoveryNotice(9,16),RecoveryNotice(17,0xffff)}) ||
                !CheckManualEquipmentChange(restored,database,true,5445,60035,{RecoveryNotice(15,6)}) ||
                !CheckManualEquipmentChange(restored,database,false,5445,60035,{RecoveryNotice(15,0)})) return false;
        }
        if (!LogoutScriptedWorldViewer(auth,database,restored,stats)) return false;
    }
    for (const bool shieldFirst : {true,false}) {
        WorldFixtureLoad load;
        if (shieldFirst) {
            AppendArmorFixture(load,0x80000001u,60035,1);
            AppendWorldFixtureSword(load,5447,60002,FixtureWear::Equipped);
            load.activationNotices={RecoveryNotice(15,6),RecoveryNotice(17,1000)};
        } else {
            AppendWorldFixtureSword(load,0x80000002u,60002,FixtureWear::Equipped);
            AppendArmorFixture(load,5445,60035,1);
            load.activationNotices={RecoveryNotice(17,1000),RecoveryNotice(15,6)};
        }
        std::rotate(load.databaseRows.begin()+1,load.databaseRows.begin()+27,load.databaseRows.end());
        load.verifyEquipment=true;load.defense=6;load.dodge=1;load.absorption=0;
        MonsterViewer restored{fixtureCharacterName,"fixtureacct",characterId,accountId,true,2};
        std::array<std::uint16_t,7> slots{};slots[1]=60035;
        ScriptedWorldScene scene;scene.selfArmor=&slots;scene.nearMonster=&retained;
        if (!LoadScriptedWorldViewer(port,auth,database,restored,stats,load)||!CheckStep(SocketsQuiet(database),"coexist loaded one-hand and shield in both signed orders")||
            !EnterScriptedWorldViewer(database,restored,scene)||!LogoutScriptedWorldViewer(auth,database,restored,stats)) return false;
    }
    return CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(database),"retire shield and two-hand fixture without extra writes");
}
