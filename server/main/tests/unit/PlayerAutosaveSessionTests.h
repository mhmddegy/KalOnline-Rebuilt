// Normal Auth/Data selection and ordinary one-second recovery callbacks.
// System2 suppresses unrelated keepalive expiry while the scheduler visits are accelerated.
Bytes AutosaveFrame(const MonsterViewer& owner, const WorldFixtureStats& stats, std::uint32_t z)
{
    Bytes body; AppendNumber(body,owner.pid);
    body.insert(body.end(),{owner.level,stats.specialty}); AppendNumber(body,0,2);
    AppendFixtureQword(body,stats.experience);
    body.insert(body.end(),{0,stats.strength,1,1,1,stats.dexterity});
    AppendNumber(body,stats.hp,2); AppendNumber(body,stats.mp,2);
    AppendNumber(body,0,2); AppendNumber(body,stats.skillPoints,2);
    body.insert(body.end(),{stats.killed,0});
    AppendNumber(body,owner.x); AppendNumber(body,owner.y); AppendNumber(body,z);
    AppendNumber(body,stats.rage); body.push_back(0);
    return Frame(2,body);
}

bool AutosaveVisits(mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,unsigned count,DWORD gameTick)
{
    for (unsigned visit=0;visit<count;++visit)
        if (!AdvanceFixtureTimers(waitLoop,wake,fixtureWaitClock.Read()+1000,gameTick)) return false;
    return true;
}

bool RetireLoadedAutosave(SOCKET auth,SOCKET database,const MonsterViewer& owner)
{
    return CheckStep(shutdown(owner.client.value,SD_SEND)==0,"retire autosaved loaded-only owner") &&
        CheckAuthLogout(auth,owner.sessionId,"release loaded-only autosave account",owner.uid) &&
        CheckStep(SocketEnded(owner.client.value)&&SocketsQuiet(database),"loaded-only retirement adds no DB2");
}

bool DriveAutosavePromotion(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener,
                            mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake)
{
    MonsterViewer owner{monsterExperienceName,"expacct",monsterExperiencePid,monsterExperienceUid,true,2,monsterExperienceSwordIndex};
    if (!EnterMonsterViewer(port,auth,database,owner,{},experienceSword) ||
        !AutosaveVisits(waitLoop,wake,1,monsterExperienceStartTick)) return false;
    const auto spawn=owner.Read(); const auto id=spawn.size()==46?ReadNumber(spawn,5):0;
    if (!CheckStep(id && spawn==FixtureMonsterCreate(60001,id,128,133,1),"bind autosave promotion attacker") ||
        !AutosaveVisits(waitLoop,wake,598,monsterExperienceStartTick) ||
        !CheckStep(SocketsQuiet(owner.client.value,database),"promotion fixture has no DB2 through599 visits")) return false;
    Bytes request{1};AppendNumber(request,id);
    Bytes killed;AppendNumber(killed,id);killed.push_back(0);
    Bytes promoted;AppendNumber(promoted,owner.worldId);promoted.push_back(3);
    fixtureChatTick.store(monsterExperienceStartTick+1001);listener.SeedHandshake(3);
    if (!CheckStep(owner.Send(15,request)&&owner.Read()==Frame(64,killed)&&owner.Read()==Frame(69,Bytes{26,3})&&
        owner.Read()==Frame(69,Bytes{5,167,0,167,0})&&owner.Read()==Frame(69,Bytes{6,165,0,165,0})&&
        owner.Read()==Frame(69,Bytes{27,182,0,194,0})&&owner.Read()==Frame(73,promoted)&&
        owner.Read()==Frame(69,Bytes{23,5,0})&&owner.Read()==Frame(69,Bytes{24,1,0})&&
        ReadFrame(database)==PromotedCharacterSave(owner.pid,7,true),"promotion writes exact mode1 at counter599")) return false;
    Bytes exp{25};AppendFixtureQword(exp,6);AppendNumber(exp,30);AppendNumber(exp,0);
    killed.back()=9;Bytes attack;AppendNumber(attack,owner.worldId);AppendNumber(attack,id);attack.insert(attack.end(),{133,0,0,0,1});
    if (!CheckStep(owner.Read()==Frame(69,exp)&&owner.Read()==Frame(61,killed)&&owner.Read()==Frame(62,attack),"finish normal promotion reward") ||
        !AutosaveVisits(waitLoop,wake,599,monsterExperienceStartTick+1001) ||
        !CheckStep(SocketsQuiet(owner.client.value,database),"promotion restarts600-visit counter instead of saving on next visit") ||
        !AutosaveVisits(waitLoop,wake,1,monsterExperienceStartTick+1001) ||
        !CheckStep(ReadFrame(database)==PromotedCharacterSave(owner.pid,7,false)&&SocketsQuiet(database),"600 visits after promotion save ordinary mode0") ||
        !CheckStep(shutdown(owner.client.value,SD_SEND)==0&&ReadFrame(database)==PromotedCharacterSave(owner.pid,7,false),"retirement repeats exact promoted ordinary save") ||
        !CheckAuthLogout(auth,owner.sessionId,"release promoted autosave owner",owner.uid) ||
        !CheckStep(SocketEnded(owner.client.value),"retire promoted autosave socket")) return false;
    return AutosaveVisits(waitLoop,wake,600,monsterExperienceStartTick+1001)&&CheckStep(SocketsQuiet(database),"retired promotion owner receives no further periodic save");
}

bool DrivePlayerAutosave(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener,
                        mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,FixtureWorld world)
{
    if(world==FixtureWorld::AutosavePromotion)return DriveAutosavePromotion(port,auth,database,listener,waitLoop,wake);
    const bool ko=world==FixtureWorld::AutosaveKnockout;
    const bool low=world==FixtureWorld::AutosaveVitals;
    MonsterViewer owner{fixtureCharacterName,"savefixture",characterId,accountId,false,2};
    WorldFixtureStats stats{static_cast<std::uint16_t>(ko?0:low?10:149),static_cast<std::uint16_t>(low?10:157),60,5,static_cast<std::uint8_t>(ko?1:0)};
    const DWORD start=fixtureChatTick.load();
    if(!LoadScriptedWorldViewer(port,auth,database,owner,stats,{},ko?ScriptedKnockoutLoad{1200,true}:ScriptedKnockoutLoad{}))return false;
    for(unsigned visit=1;visit<=599;++visit){
        if(!AutosaveVisits(waitLoop,wake,1,start))return false;
        if(low&&visit==1&&!CheckStep(owner.Read()==RecoveryNotice(7,11)&&owner.Read()==RecoveryNotice(8,11),"initial loaded-only vital recovery"))return false;
        if(ko&&visit%60==0&&!CheckStep(ReadFrame(database)==KnockoutBuffWrite(owner.pid,1200-visit,2),"normal KO marker60-visit update before autosave"))return false;
    }
    if(!CheckStep(SocketsQuiet(owner.client.value,database),"no periodic DB2 through599 loaded visits"))return false;
    if(low){stats.hp=11;stats.mp=11;}
    if(!AutosaveVisits(waitLoop,wake,1,low?start+6000:start))return false;
    if(ko&&!CheckStep(ReadFrame(database)==KnockoutBuffWrite(owner.pid,600,2),"KO marker update precedes autosave600"))return false;
    if(!CheckStep(ReadFrame(database)==AutosaveFrame(owner,stats,0),"visit600 saves exact loaded profile mode0"))return false;
    if(low){
        if(!CheckStep(owner.Read()==RecoveryNotice(7,12)&&SocketsQuiet(owner.client.value,database),"autosave captures HP11 before same-visit recovery to12"))return false;
        stats.hp=12;
        if(!AutosaveVisits(waitLoop,wake,599,start+6000)||!CheckStep(SocketsQuiet(owner.client.value,database),"reset counter stays quiet for another599 visits")||
           !AutosaveVisits(waitLoop,wake,1,start+12000)||!CheckStep(ReadFrame(database)==AutosaveFrame(owner,stats,0)&&owner.Read()==RecoveryNotice(7,13)&&owner.Read()==RecoveryNotice(8,12),"repeat autosave precedes HP then MP recovery"))return false;
    }else if(!ko){
        // A very large game-clock jump still contributes only one recovery visit.
        if(!AutosaveVisits(waitLoop,wake,1,start+36000000)||!CheckStep(SocketsQuiet(owner.client.value,database),"elapsed game time does not replace visit counting")||
           !AutosaveVisits(waitLoop,wake,598,start+36000000)||!CheckStep(SocketsQuiet(owner.client.value,database),"repeat599 remains quiet")||
           !AutosaveVisits(waitLoop,wake,1,start+36000000)||!CheckStep(ReadFrame(database)==AutosaveFrame(owner,stats,0)&&SocketsQuiet(database),"repeat600 resets and writes once"))return false;
    }
    if(!RetireLoadedAutosave(auth,database,owner))return false;
    return AutosaveVisits(waitLoop,wake,600,fixtureChatTick.load())&&CheckStep(SocketsQuiet(database),"deleted loaded owner no longer autosaves");
}
