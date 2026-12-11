// Included inside the ordinary client session fixture namespace.
bool CheckArmorCodec(const mainsvrt::CItemDefinitions& definitions)
{
    for (const auto index : {60022, 60027, 60028, 60029, 60030}) {
        if (!CheckStep(definitions.Find(static_cast<std::uint16_t>(index), 1).kind == mainsvrt::InventoryItemKind::Armor,
                       "classify each ordinary body slot through production config")) return false;
    }
    for (const auto index : {60032, 60033, 60034}) {
        if (!CheckStep(definitions.Find(static_cast<std::uint16_t>(index), 1).kind == mainsvrt::InventoryItemKind::Unsupported,
                       "retain explicit unsupported mask standard and percentage definitions")) return false;
    }
    const std::uint8_t persisted[] = {4,3,197,21,21,11,21,2,17,7,8};
    const auto armor = mainsvrt::protocol::DecodeArmorItemDetails(persisted);
    std::uint8_t encoded[11]{};
    mainsvrt::protocol::EncodeArmorItemDetails(armor,197,encoded);
    return CheckStep(armor.correctedModifiers == 31 && encoded[0]==4 && encoded[1]==3 && encoded[2]==197 &&
                     encoded[3]==0 && encoded[4]==0 && encoded[5]==0 && encoded[6]==0 && encoded[7]==0 &&
                     encoded[8]==17 && encoded[9]==0 && encoded[10]==0,
                     "clamp all five armor modifiers and serialize the two zero extension bytes");
}

constexpr std::uint16_t armorFixtureIndex = 60022;
constexpr std::uint32_t armorFixtureIid = 5442;

void AppendArmorFixture(WorldFixtureLoad& load, std::uint32_t iid, std::uint16_t index,
                        std::uint32_t info = 0, std::uint8_t extraDefense = 0, std::uint8_t extraDodge = 0,
                        std::uint32_t expectedInfo = 0xffffffffu)
{
    const auto start = load.databaseRows.size();
    AppendPersistedItem(load.databaseRows, index, iid, 1, 197);
    auto* row = load.databaseRows.data() + start;
    mainsvrt::protocol::WriteU32(row + 7, info);
    row[15] = 4; row[16] = 3;
    row[18] = 4; row[19] = 5; row[20] = extraDefense; row[21] = 6; row[22] = extraDodge;
    row[24] = 7; row[25] = 8;
    ++load.databaseRows.front();
    AppendNumber(load.clientRows, iid);
    AppendNumber(load.clientRows, index, 2);
    load.clientRows.push_back(0);
    AppendNumber(load.clientRows, expectedInfo == 0xffffffffu ? info : expectedInfo);
    AppendNumber(load.clientRows, 1);
    load.clientRows.insert(load.clientRows.end(), row + 15, row + 24);
    load.clientRows.insert(load.clientRows.end(), {0, 0});
    ++load.clientRows.front();
}

bool DriveArmorEquipment(std::uint16_t port, SOCKET auth, SOCKET database, mainsvrt::CClientListener& listener,
                         mainsvrt::CIOWaitLoop&)
{
    constexpr WorldFixtureStats stats{149, 157, 60, 5};
    WorldFixtureLoad owned;
    AppendArmorFixture(owned, 5442, 60022);
    AppendWorldFixtureSword(owned, 5444, fixtureSwordIndex, FixtureWear::Equipped);
    for (unsigned i = 0; i < 7; ++i) {
        AppendArmorFixture(owned, 5445 + i, static_cast<std::uint16_t>(60024 + i), 0, i == 0 ? 3 : 0, i == 0 ? 1 : 0);
    }
    owned.verifyEquipment = true;
    owned.activationNotices = {RecoveryNotice(17, 1000)};
    owned.defense = 0; owned.dodge = 1; owned.absorption = 0;
    WorldFixtureLoad foreign;
    AppendArmorFixture(foreign, 5443, 60022);
    MonsterViewer owner{fixtureCharacterName, "fixtureacct", characterId, accountId, true, 2};
    MonsterViewer observer{rosterCharacterName, "fixtureroster", rosterCharacterId, rosterAccountId, false, 2};
    if (!LoadScriptedWorldViewer(port, auth, database, owner, stats, owned) ||
        !CheckStep(owner.Send(65, ItemUseRequest(5442)) && owner.Send(66, ItemUseRequest(5442)), "probe armor before entry") ||
        !EnterScriptedWorldViewer(database, owner) ||
        !LoadScriptedWorldViewer(port, auth, database, observer, stats, foreign) ||
        !EnterScriptedWorldViewer(database, observer, {&owner, fixtureSwordIndex})) return false;
    const auto change = [&](bool on, unsigned iid, unsigned index, std::initializer_list<Bytes> props) {
        return CheckManualEquipmentChange(owner, database, on, iid, static_cast<std::uint16_t>(index), props, &observer);
    };
    const auto quiet = [&] {
        return CheckStep(owner.Send(27, {}) && owner.Read() == Frame(93, Bytes{1}) && observer.Send(27, {}) &&
                         observer.Read() == Frame(93, Bytes{1}) && SocketsQuiet(database), "keep ineffective armor requests quiet");
    };
    const auto denial = [&](unsigned iid, unsigned reason) {
        return CheckStep(owner.Send(65, ItemUseRequest(iid)) && owner.Read() == Frame(67, Bytes{static_cast<std::uint8_t>(reason)}),
                         "enforce armor requirements before occupancy");
    };
    if (!change(true, 5442, 60022, {RecoveryNotice(15, 6)}) ||
        !CheckStep(owner.Send(65, ItemUseRequest(5442)) && owner.Send(65, ItemUseRequest(5443)) &&
                   owner.Send(66, ItemUseRequest(5445)) && owner.Send(65, Bytes{1,2,3}) && owner.Send(66, Bytes{1,2,3}), "probe ineffective armor requests") ||
        !quiet() || !denial(5445,10) || !denial(5446,12) || !denial(5447,12) || !quiet() ||
        !change(true,5448,60027,{RecoveryNotice(10,4),RecoveryNotice(15,8),RecoveryNotice(16,10)}) ||
        !change(true,5449,60028,{RecoveryNotice(15,9)}) ||
        !change(true,5450,60029,{RecoveryNotice(15,10)}) ||
        !change(true,5451,60030,{RecoveryNotice(15,11)}) ||
        !change(false,5448,60027,{RecoveryNotice(10,1),RecoveryNotice(15,9),RecoveryNotice(16,0)}) ||
        !change(false,5449,60028,{RecoveryNotice(15,8)}) ||
        !change(false,5450,60029,{RecoveryNotice(15,7)}) ||
        !change(false,5451,60030,{RecoveryNotice(15,6)}) ||
        !change(false,5442,60022,{RecoveryNotice(15,0)}) ||
        !change(true,5445,60024,{RecoveryNotice(15,3),RecoveryNotice(15,6),RecoveryNotice(10,2)}) ||
        !change(false,5445,60024,{RecoveryNotice(15,3),RecoveryNotice(15,0),RecoveryNotice(10,1)}) || !quiet()) return false;

    fixtureChatTick.store(monsterFixtureStartTick);
    const auto spawn=owner.Read();
    const auto monsterId=spawn.size()==46?ReadNumber(spawn,5):0;
    if (!CheckStep(monsterId && spawn==FixtureMonsterCreate(60001,monsterId,128,133,1) && observer.Read()==spawn,"spawn armor attacker")) return false;
    fixtureChatTick.store(monsterFixtureStartTick-1);
    listener.SeedHandshake(9);
    Bytes request{1};AppendNumber(request,monsterId);
    Bytes miss;AppendNumber(miss,owner.worldId);AppendNumber(miss,monsterId);miss.insert(miss.end(),5,0);
    if (!CheckStep(owner.Send(15,request)&&owner.Read()==Frame(62,miss)&&observer.Read()==Frame(62,miss),"provoke armor retaliation")) return false;
    const auto hit=[&](DWORD tick,unsigned loss) {
        listener.SeedHandshake(3);fixtureChatTick.store(tick);
        Bytes body;AppendNumber(body,monsterId);AppendNumber(body,owner.worldId);AppendNumber(body,loss,2);body.insert(body.end(),{0,0,1});
        return CheckStep(owner.Read()==Frame(62,body)&&observer.Read()==Frame(62,body)&&SocketsQuiet(database),"apply real armor defense to incoming 25");
    };
    if (!hit(monsterFixtureStartTick,25)||!change(true,5442,60022,{RecoveryNotice(15,6)})||
        !hit(monsterFixtureStartTick+900,19)||!change(false,5442,60022,{RecoveryNotice(15,0)})||
        !hit(monsterFixtureStartTick+1800,25)||!LogoutScriptedWorldViewer(auth,database,observer,stats,&owner)||
        !LogoutScriptedWorldViewer(auth,database,owner,{80,157,60,5})) return false;

    WorldFixtureLoad reload;
    AppendArmorFixture(reload,0x80000001u,60022,1);
    AppendArmorFixture(reload,5442,60022,1,0,0,0);
    AppendArmorFixture(reload,5446,60025,1,0,0,0);
    std::rotate(reload.databaseRows.begin()+1,reload.databaseRows.begin()+27,reload.databaseRows.end());
    reload.verifyEquipment=true;reload.activationNotices={RecoveryNotice(15,6)};
    reload.defense=6;reload.dodge=1;reload.absorption=0;
    MonsterViewer restored{fixtureCharacterName,"fixtureacct",characterId,accountId,false,2};
    std::array<std::uint16_t,7> slots{};slots[3]=60022;
    const auto retained = FixtureMonsterCreate(60001, monsterId, 128, 133, 1, 0xe000);
    ScriptedWorldScene scene;scene.selfArmor=&slots;scene.nearMonster=&retained;
    // Keep generation and attacks parked while this independent load checks signed order and correction.
    fixtureChatTick.store(monsterFixtureStartTick-1);
    return LoadScriptedWorldViewer(port,auth,database,restored,stats,reload)&&
        CheckStep(ReadFrame(database)==Frame(5,ItemUseRequest(5442))&&ReadFrame(database)==Frame(5,ItemUseRequest(5446)),"correct conflicting and denied wear")&&
        EnterScriptedWorldViewer(database,restored,scene)&&
        CheckManualEquipmentChange(restored,database,false,0x80000001u,60022,{RecoveryNotice(15,0)})&&
        LogoutScriptedWorldViewer(auth,database,restored,stats)&&CheckStep(listener.WorldPopulation()==0,"retire armor fixture");
}
