// Included after the ordinary socket fixture helpers.
mainsvrt::CalendarDate ReadFixtureCalendarDate() { return {2026,11,28,17,59,58}; }
std::atomic<std::uint32_t> fixtureCensusClockBias{0};
std::uint32_t ReadFixtureCalendarTick() { return static_cast<std::uint32_t>(fixtureWaitClock.Read()) + fixtureCensusClockBias.load(); }

bool DriveHourlyCensus(std::uint16_t port, SOCKET auth, SOCKET database, mainsvrt::CClientListener& listener,
                       mainsvrt::CIOWaitLoop& waitLoop, HANDLE wake, bool quietSystem)
{
    struct ResetClockBias { ~ResetClockBias() { fixtureCensusClockBias.store(0); } } resetClockBias;
    fixtureCensusClockBias.store(quietSystem ? 0 : 500);
    MonsterViewer owner{fixtureCharacterName,"censusacct",characterId,accountId,false,31};
    constexpr WorldFixtureStats stats{652,389,60,5};
    const auto census = [](std::uint32_t count) {
        Bytes fields;
        for (const auto field : {count,0u,0u,count,0u,0u,0u}) AppendNumber(fields,field);
        return Frame(74,fields);
    };
    FixtureActivationVitals snapshots;
    if (!LoadScriptedWorldViewer(port,auth,database,owner,stats,{}, {}, &snapshots) ||
        !CheckStep(snapshots.calendarMinute == 59 && snapshots.calendarHour == 17,
                   "S2C27 reads the normal cached calendar seed before its first timer" ) ||
        !CheckStep(listener.WorldPopulation() == 0,"census fixture remains loaded before scene entry") ||
        !AdvanceFixtureTimers(waitLoop,wake,998,fixtureChatTick.load()) ||
        !CheckStep(SocketsQuiet(owner.client.value,database),"no census or keepalive before first scheduler deadline") ||
        !AdvanceFixtureTimers(waitLoop,wake,1000,fixtureChatTick.load()) ||
        (!quietSystem && !CheckStep(TransformClientFrame(ReadFrame(owner.client.value),owner.row,false) == Frame(30,{}),"normal calendar queues keepalive at hour boundary")) ||
        !CheckStep(ReadFrame(database) == census(1),"normal calendar counts loaded-preentry character in exact original DB74") ||
        !CheckStep(SocketsQuiet(owner.client.value,database),"no duplicate census or extra client output")) return false;

    if (quietSystem) {
        if (!EnterScriptedWorldViewer(database,owner) ||
            !AdvanceFixtureTimers(waitLoop,wake,3601000,fixtureChatTick.load()) ||
            !CheckStep(ReadFrame(database) == census(1) && SocketsQuiet(owner.client.value,database),
                       "System2 still reports entered owner next hour without keepalives or currency reset") ||
            !LogoutScriptedWorldViewer(auth,database,owner,stats)) return false;
    } else {
        if (!CheckStep(shutdown(owner.client.value,SD_SEND) == 0,"retire loaded-only census owner") ||
            !CheckAuthLogout(auth,owner.sessionId,"loaded-only census Auth logout",owner.uid) ||
            !CheckStep(SocketEnded(owner.client.value) && SocketsQuiet(database),"loaded-only retirement emits no property save")) return false;
    }
    if (!quietSystem) {
        // Calendar has a500ms next delay while the ordinary recovery visit is due at2000.
        // Its independent provider catches up an hour without advancing that recovery timer.
        fixtureCensusClockBias.store(3600000);
        if (!AdvanceFixtureTimers(waitLoop,wake,1500,fixtureChatTick.load()) ||
            !CheckStep(ReadFrame(database) == census(1) && SocketsQuiet(database),
                       "census retains deleted registry object before ordinary one-second removal")) return false;
        if (!AdvanceFixtureTimers(waitLoop,wake,2000,fixtureChatTick.load()) ||
            !CheckStep(SocketsQuiet(database), "ordinary one-second removal does not publish its own census")) return false;
        fixtureCensusClockBias.store(7200000);
        return AdvanceFixtureTimers(waitLoop,wake,3000,fixtureChatTick.load()) &&
            CheckStep(ReadFrame(database) == census(0) && SocketsQuiet(database),
                      "ordinary one-second player visit releases retired registry before later census");
    }
    // Run the ordinary recovery visit before jumping to the settled next-hour sample.
    // At a tied deadline the census can legitimately precede that visit and still see the node.
    if (!AdvanceFixtureTimers(waitLoop,wake,3602000,fixtureChatTick.load()) ||
        !CheckStep(SocketsQuiet(database), "settle ordinary retirement sweep without a census side effect")) return false;
    const ULONGLONG nextHour = 7201000;
    if (!AdvanceFixtureTimers(waitLoop,wake,nextHour,fixtureChatTick.load())) return false;
    const auto report = ReadFrame(database);
    if (report != census(0)) {
        std::fprintf(stderr,"Unexpected settled retirement census:");
        for (const auto byte : report) std::fprintf(stderr,"%02X",static_cast<unsigned>(byte));
        std::fputc('\n',stderr);
    }
    return CheckStep(report == census(0) && SocketsQuiet(database),
                     "later normal census omits released registry owner and preserves zero cumulative currency");
}
