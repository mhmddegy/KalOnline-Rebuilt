// Test-only causal controls, included after loot and injected timer helpers.
bool DriveGroundClockWitness(std::uint16_t port, SOCKET auth, SOCKET database,
                             mainsvrt::CClientListener& listener, mainsvrt::CIOWaitLoop& waitLoop,
                             HANDLE wake, bool afterSeed)
{
    MonsterViewer owner{fixtureCharacterName,"fixtureacct",characterId,accountId,true,2,groundSwordIndex};
    MonsterViewer observer{rosterCharacterName,"fixtureroster",rosterCharacterId,rosterAccountId};
    MonsterViewer distant{"LootWatch","lootwatch",7401,3456};
    owner.x=groundOwnerX; observer.x=groundObserverX; distant.x=distantGroundViewerX;
    owner.y=observer.y=distant.y=groundOrigin;
    if (!EnterLootViewer(port,auth,database,owner,GroundOwnerLoad(GroundInventory::NearCapacity)) ||
        !EnterLootViewer(port,auth,database,observer,{},&owner) ||
        !EnterLootViewer(port,auth,database,distant,{})) return false;
    ArenaMonster monsters[]={{groundSingleIndex,groundOrigin,groundOrigin,groundMonsterHp},
        {groundStackIndex,groundOrigin+32,groundOrigin,groundMonsterHp},
        {groundCapacityMonsterIndex,groundOrigin+64,groundOrigin,groundMonsterHp}};
    if (!AdvanceFixtureTimers(waitLoop,wake,1000,monsterFixtureStartTick) ||
        !ReadGroundArenaSpawns(owner,observer,monsters,3)) return false;
    if (afterSeed) listener.SeedHandshake(3);
    if (!VisitFixtureMonsterAi(waitLoop,wake,5001)) return false;
    if (!afterSeed) {
        GroundFixtureDrop drop{groundSingleIndex,1};
        if (!KillGroundMonster(owner,&observer,listener,monsters[0],5001,6,drop)) return false;
        std::puts("PASS causal AI-before-seed exact GroundItems kill");
    } else {
        Bytes request{1}; AppendNumber(request,monsters[0].id);
        const auto expected=ArenaAttackResult(owner.worldId,monsters[0].id,0);
        if (!owner.Send(15,request)) return false;
        const auto actual=owner.Read();
        std::fprintf(stderr,"Controlled ground after-seed AI frame:");
        for (auto b:actual) std::fprintf(stderr,"%02X",static_cast<unsigned>(b));
        std::fputc('\n',stderr);
        if (!CheckStep(actual==expected && observer.Read()==expected && SocketsQuiet(database),
                       "one ordinary AI visit after seed3 produces exact miss without EXP or item writes")) return false;
        std::puts("PASS causal AI-after-seed exact GroundItems miss");
    }
    if (!GroundViewerQuiet(owner) || !GroundViewerQuiet(observer) || !GroundViewerQuiet(distant)) return false;
    // The distant player is outside these scenes; observer sees owner retirement only.
    return LogoutScriptedWorldViewer(auth,database,owner,{149,157,60,5,0,afterSeed?0u:6u},&observer) &&
        LogoutScriptedWorldViewer(auth,database,observer,arenaObserverStats) &&
        LogoutScriptedWorldViewer(auth,database,distant,arenaObserverStats);
}
