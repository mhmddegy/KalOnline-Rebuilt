// Included after the ordinary arena, protocol and injected-clock fixture helpers.
namespace upper_fixture {

Bytes Request(std::uint32_t target, std::uint8_t index = 7)
{
    Bytes body{index, 1}; AppendNumber(body, target); return body;
}

Bytes Result(std::uint32_t actor, std::uint32_t target, unsigned loss, unsigned rank = 2, unsigned index = 7)
{
    Bytes body{static_cast<std::uint8_t>(index)};
    AppendNumber(body, actor); AppendNumber(body, target);
    body.insert(body.end(), {1, static_cast<std::uint8_t>(rank)});
    AppendNumber(body, loss, 2); body.insert(body.end(), {0, 0, static_cast<std::uint8_t>(loss ? 1 : 0)});
    return Frame(63, body);
}

Bytes Rage(unsigned value)
{
    Bytes body{35}; AppendNumber(body, value); return Frame(69, body);
}

Bytes Experience(unsigned total, unsigned gain)
{
    Bytes body{25}; AppendFixtureQword(body, total); AppendFixtureQword(body, gain); return Frame(69, body);
}

Bytes Death(unsigned target, bool privateKill)
{
    Bytes body; AppendNumber(body, target); body.push_back(privateKill ? 0 : 9);
    return Frame(privateKill ? 64 : 61, body);
}

WorldFixtureLoad Load(std::uint32_t iid, std::uint16_t sword, const Bytes& skills)
{
    WorldFixtureLoad fixture;
    AppendWorldFixtureSword(fixture, iid, sword, FixtureWear::Equipped);
    fixture.skills = skills;
    fixture.verifyEquipment = true;
    Bytes physical{27}; AppendNumber(physical, sword == 60050 ? 121 : 250, 2);
    AppendNumber(physical, sword == 60050 ? 121 : 250, 2);
    fixture.activationNotices = {RecoveryNotice(9, 1016), Frame(69, physical), RecoveryNotice(17, 1000)};
    fixture.defense = 0; fixture.dodge = 1; fixture.absorption = 0;
    return fixture;
}

bool Quiet(MonsterViewer& owner, SOCKET database)
{
    return CheckStep(owner.Send(27, {}) && owner.Read() == Frame(93, Bytes{1}) && SocketsQuiet(database),
                      "fence a rejected UpperSlash request without extra client or Data effects");
}

bool Progress(MonsterViewer& owner, SOCKET database, bool upgrade, unsigned rank, unsigned points)
{
    Bytes body; AppendNumber(body, owner.pid); body.push_back(7);
    if (upgrade) body.push_back(static_cast<std::uint8_t>(rank));
    AppendNumber(body, points, 2);
    return CheckStep(owner.Send(upgrade ? 42 : 41, {7}) && owner.Read() == RecoveryNotice(24, static_cast<std::uint16_t>(points)) &&
                     owner.Read() == Frame(81, Bytes{7, static_cast<std::uint8_t>(rank)}) &&
                     ReadFrame(database) == Frame(upgrade ? 10 : 9, body),
                     "learn or upgrade the actual UpperSlash slot with exact points and Data fields");
}

bool Cast(MonsterViewer& owner, mainsvrt::CClientListener& listener, DWORD tick, unsigned target,
           unsigned loss, unsigned mp, unsigned rage, MonsterViewer* observer = nullptr,
           unsigned rank = 2, unsigned index = 7)
{
    fixtureChatTick.store(tick); listener.SeedHandshake(13);
    const auto result = Result(owner.worldId, target, loss, rank, index);
    return CheckStep(owner.Send(16, Request(target, static_cast<std::uint8_t>(index))) &&
                     (!loss || owner.Read() == Rage(rage)) && owner.Read() == RecoveryNotice(8, static_cast<std::uint16_t>(mp)) &&
                     owner.Read() == result && (!observer || observer->Read() == result),
                     "apply the exact UpperSlash/Thunder policy, private debit and observer result");
}

bool Kill(MonsterViewer& owner, mainsvrt::CClientListener& listener, DWORD tick, unsigned target,
           unsigned loss, unsigned mp, unsigned rage, unsigned totalExp, unsigned gain,
           MonsterViewer* observer = nullptr, unsigned observerExp = 0)
{
    fixtureChatTick.store(tick); listener.SeedHandshake(13);
    if (!CheckStep(owner.Send(16, Request(target)) && owner.Read() == Rage(rage) &&
                   owner.Read() == Death(target, true) && owner.Read() == Experience(totalExp, gain),
                   "settle actual loss, private Rage, kill and weighted owner experience before MP")) return false;
    if (observer && observerExp && !CheckStep(observer->Read() == Experience(observerExp, observerExp),
                                             "award the other contributor its weighted share")) return false;
    const auto result = Result(owner.worldId, target, loss);
    return CheckStep(owner.Read() == Death(target, false) && owner.Read() == RecoveryNotice(8, static_cast<std::uint16_t>(mp)) &&
                     owner.Read() == result && (!observer || (observer->Read() == Death(target, false) && observer->Read() == result)),
                     "publish death before the private MP and common lethal skill result");
}

} // namespace upper_fixture

bool DriveUpperSlash(std::uint16_t port, SOCKET auth, SOCKET database, mainsvrt::CClientListener& listener,
                     mainsvrt::CIOWaitLoop& waitLoop, HANDLE wake, FixtureWorld world)
{
    using namespace upper_fixture;
    constexpr WorldFixtureStats initial{548,341,60,5,0,0,1,3};
    MonsterViewer owner{fixtureCharacterName,"fixtureacct",characterId,accountId,true,25,60050};
    owner.x = 1032; owner.y = 1024;
    const bool weight = world == FixtureWorld::UpperWeight;
    const bool raw = world == FixtureWorld::UpperLoad;
    const auto skills = weight ? Bytes{2,3,5,7,2} : raw ? Bytes{3,3,5,7,100,7,0} : Bytes{1,3,5};
    auto stats = initial; if (raw) stats.mp = 28;
    if (!LoadScriptedWorldViewer(port,auth,database,owner,stats,Load(5464,60050,skills)) ||
        !CheckStep(owner.Send(41,{7}) && owner.Send(16,Request(0x7fffffffu)), "keep active skills and progression silent before entry")) return false;
    ScriptedWorldScene empty; empty.includeServiceActors = false;
    if (!EnterScriptedWorldViewer(database,owner,empty) || !Quiet(owner,database)) return false;

    MonsterViewer observer{rosterCharacterName,"fixtureroster",rosterCharacterId,rosterAccountId,weight,25,60053};
    observer.x = 1040; observer.y = 1024;
    if (!raw) {
        WorldFixtureLoad other;
        if (weight) other = Load(5465,60053,Bytes{0});
        else other.skills = {1,3,4};
        ScriptedWorldScene beside = empty; beside.incumbent = &owner; beside.incumbentWeapon = owner.Weapon();
        if (!LoadScriptedWorldViewer(port,auth,database,observer,initial,other) ||
            !EnterScriptedWorldViewer(database,observer,beside) ||
            (!weight && (!CheckStep(observer.Send(41,{7}) && observer.Send(16,Request(0x7fffffffu)),
                                    "reject the insufficient Thunder prerequisite and unlearned execution") || !Quiet(observer,database)))) return false;
    }
    if (!weight && !raw && (!Progress(owner,database,false,1,2) || !Progress(owner,database,true,2,1) ||
        !CheckStep(owner.Send(41,{7}) && owner.Send(42,{7}), "reject duplicate learn and level25 rank3 upgrade") || !Quiet(owner,database))) return false;

    if (!AdvanceFixtureTimers(waitLoop,wake,1000,raw ? monsterFixtureStartTick-1 : monsterFixtureStartTick)) return false;
    if (raw) {
        const auto recovered = owner.Read();
        if (recovered != RecoveryNotice(8,31)) {
            std::fprintf(stderr,"UpperLoad expected MP31 before spawn; actual:");
            for (const auto byte : recovered) std::fprintf(stderr,"%02X",static_cast<unsigned>(byte));
            std::fputc('\n',stderr);
        }
        if (!CheckStep(recovered == RecoveryNotice(8,31), "observe the ordinary passive MP tick before raw-rank combat")) return false;
        // Separate the recovery visit from generation instead of assuming cross-worker output order.
        if (!CheckStep(SocketsQuiet(owner.client.value,database), "keep generation below its game deadline during the MP visit") ||
            !AdvanceFixtureTimers(waitLoop,wake,2000,monsterFixtureStartTick)) return false;
    }
    auto spawn = owner.Read(); ArenaMonster target{60051,1024,1024,549};
    if (!CheckArenaMonsterCreate(spawn,target)) {
        std::fprintf(stderr,"UpperSlash generated frame:");
        for (auto b:spawn) std::fprintf(stderr,"%02X",static_cast<unsigned>(b));
        std::fprintf(stderr,"\n");
    }
    if (!CheckStep(CheckArenaMonsterCreate(spawn,target) && (raw || observer.Read() == spawn),
                   "generate the exact same-level UpperSlash target on both streams")) return false;
    ArenaMonster alternate{60052,1056,1024,2000};
    if (!weight && !raw) {
        spawn = owner.Read();
        if (!CheckStep(CheckArenaMonsterCreate(spawn,alternate) && observer.Read() == spawn,
                       "generate the separate high-HP skill-clock control")) return false;
    }
    const DWORD start = monsterFixtureStartTick;
    if (raw) {
        if (!Cast(owner,listener,start,target.id,181,16,18,nullptr,0) || !Progress(owner,database,true,1,2) ||
            !Cast(owner,listener,start+500,target.id,101,0,28,nullptr,1) ||
            !CheckStep(owner.Send(16,Request(target.id)) && owner.Send(16,Request(0x7fffffffu)),
                       "reject low MP and missing target without debit or abort for zero first delay") || !Quiet(owner,database)) return false;
        return LogoutScriptedWorldViewer(auth,database,owner,{548,0,60,5,0,0,1,2,28});
    }
    if (weight) {
        if (!Cast(owner,listener,start,target.id,221,324,22,&observer)) return false;
        fixtureChatTick.store(start); listener.SeedHandshake(13);
        Bytes request{1}; AppendNumber(request,target.id);
        const auto attack = ArenaAttackResult(observer.worldId,target.id,250);
        if (!CheckStep(observer.Send(15,request) && observer.Read() == Rage(25) && observer.Read() == attack && owner.Read() == attack,
                       "record a larger actual normal hit but a smaller contribution than UpperSlash") ) return false;
        listener.SeedHandshake(3);
        const auto incoming = ArenaAttackResult(target.id,owner.worldId,25);
        if (!VisitFixtureMonsterAi(waitLoop,wake,start) ||
            !CheckStep(owner.Read() == incoming && observer.Read() == incoming,
                       "retain the UpperSlash owner as target using331 versus250 weighted contribution") ||
            !Kill(owner,listener,start+1000,target.id,78,307,29,9,9,&observer,5)) return false;
        return LogoutScriptedWorldViewer(auth,database,owner,{523,307,60,5,0,9,1,3,29},&observer) &&
            LogoutScriptedWorldViewer(auth,database,observer,{548,341,60,5,0,5,1,3,25});
    }
    if (!Cast(owner,listener,start,target.id,221,324,22,&observer) ||
        !Cast(owner,listener,start+500,target.id,110,307,33,&observer) ||
        !Kill(owner,listener,start+1500,target.id,218,290,54,15,15,&observer) ||
        !CheckStep(owner.Send(16,Request(target.id)), "ignore a retired UpperSlash target") || !Quiet(owner,database) ||
        !Cast(owner,listener,start+2500,alternate.id,221,273,76,&observer) ||
        !Cast(owner,listener,start+2500,alternate.id,161,258,92,&observer,5,3) ||
        !Cast(owner,listener,start+3000,alternate.id,110,241,103,&observer)) return false;
    fixtureChatTick.store(start+3500); listener.SeedHandshake(13);
    Bytes normal{1}; AppendNumber(normal,alternate.id);
    const auto paced = ArenaAttackResult(owner.worldId,alternate.id,60);
    if (!CheckStep(owner.Send(15,normal) && owner.Read() == Rage(109) && owner.Read() == paced && observer.Read() == paced,
                   "pace the next normal attack with the latest skill's shared weapon deadline")) return false;
    fixtureChatTick.store(start+4500); listener.SeedHandshake(14);
    const auto missed = Result(owner.worldId,alternate.id,0);
    if (!CheckStep(owner.Send(16,Request(alternate.id)) && owner.Read() == RecoveryNotice(8,224) &&
                   owner.Read() == missed && observer.Read() == missed,
                   "spend MP after an accepted UpperSlash miss without Rage, HP loss or accepted flag")) return false;
    return LogoutScriptedWorldViewer(auth,database,owner,{548,224,60,5,0,15,1,1,109},&observer) &&
        LogoutScriptedWorldViewer(auth,database,observer,initial) &&
        CheckStep(listener.WorldPopulation()==0 && SocketsQuiet(database),"retire UpperSlash viewers with exact saved progression, MP, EXP and Rage");
}
