#pragma once

namespace quest_exp_session {
Bytes Request(std::uint16_t choice)
{
    Bytes body;
    AppendNumber(body, (std::uint32_t{15023} << 16) | choice);
    return body;
}

Bytes Save(const MonsterViewer& viewer, std::uint64_t experience, bool promoted, bool changed, std::int32_t points = -1, std::uint8_t strength = 60)
{
    Bytes body;
    AppendNumber(body, viewer.pid);
    body.insert(body.end(), {static_cast<std::uint8_t>(promoted ? 3 : 2), 0, 0, 0});
    AppendFixtureQword(body, experience);
    body.insert(body.end(), {0, strength, 1, 1, 1, 5});
    AppendNumber(body, promoted ? 167 : 149, 2);
    AppendNumber(body, promoted ? 165 : 157, 2);
    AppendNumber(body, static_cast<std::uint16_t>(points < 0 ? (promoted ? 5 : 0) : points), 2);
    AppendNumber(body, promoted ? 1 : 0, 2);
    body.insert(body.end(), {0, 0});
    AppendNumber(body, viewer.x); AppendNumber(body, viewer.y); AppendNumber(body, viewer.z);
    AppendNumber(body, 0); body.push_back(changed ? 1 : 0);
    return Frame(mainsvrt::protocol::main_to_db::saveCharacterProperties, body);
}

Bytes Notice(std::uint64_t balance, std::uint64_t delta)
{
    Bytes body{25};
    AppendFixtureQword(body, balance); AppendFixtureQword(body, delta);
    return Frame(mainsvrt::protocol::main_to_client::updateProperty, body);
}

bool Reward(MonsterViewer& viewer, SOCKET database, std::uint16_t choice, std::uint64_t balance,
            std::uint64_t delta, std::uint32_t page, bool promotion = false, std::int32_t promotionPoints = 5)
{
    if (!CheckStep(viewer.Send(mainsvrt::protocol::client_to_main::quest, Request(choice)),
                   "run the authored signed EXP action through normal C2S51")) return false;
    if (promotion) {
        Bytes effect; AppendNumber(effect, viewer.worldId); effect.push_back(3);
        if (!CheckStep(viewer.Read() == Frame(69, Bytes{26, 3}) &&
                       viewer.Read() == Frame(69, Bytes{5, 167, 0, 167, 0}) &&
                       viewer.Read() == Frame(69, Bytes{6, 165, 0, 165, 0}) &&
                       viewer.Read() == Frame(69, Bytes{27, 22, 0, 34, 0}) &&
                       viewer.Read() == Frame(73, effect) &&
                       viewer.Read() == RecoveryNotice(23, static_cast<std::uint16_t>(promotionPoints)) && viewer.Read() == RecoveryNotice(24, 1) &&
                       ReadFrame(database) == Save(viewer, balance, true, true, promotionPoints),
                       "promote with exact vitals, attack, sight effect, points and immediate DB2 before final EXP")) return false;
    }
    return CheckStep(viewer.Read() == Notice(balance, delta), "emit both full QWORD EXP fields without narrowing or saturation") &&
        QuestPage(viewer, page);
}

bool HighPointAllocations(MonsterViewer& viewer, SOCKET database)
{
    constexpr std::uint8_t strengths[]{61, 62, 63};
    constexpr std::uint16_t points[]{2, 0, 65534};
    constexpr std::uint16_t hit[]{16, 17, 17};
    constexpr std::uint16_t minimum[]{22, 23, 23};
    constexpr std::uint16_t maximum[]{34, 35, 35};
    for (unsigned i = 0; i != 3; ++i) {
        Bytes notice{0, strengths[i]};
        AppendNumber(notice, hit[i], 2); AppendNumber(notice, minimum[i], 2); AppendNumber(notice, maximum[i], 2);
        Bytes write; AppendNumber(write, viewer.pid); write.push_back(23); AppendNumber(write, points[i], 2);
        write.insert(write.end(), {0, strengths[i]});
        if (!CheckStep(viewer.Send(mainsvrt::protocol::client_to_main::allocatePropertyPoint, Bytes{0}) &&
                       viewer.Read() == RecoveryNotice(23, points[i]) && viewer.Read() == Frame(69, notice) &&
                       ReadFrame(database) == Frame(mainsvrt::protocol::main_to_db::updateCharacterProperty, write),
                       "retain full PU after promotion and successful allocations through a zero wire word")) return false;
    }
    return true;
}

bool Retire(SOCKET auth, SOCKET database, MonsterViewer& viewer, std::uint64_t balance, bool promoted, std::int32_t points = -1, std::uint8_t strength = 60)
{
    return GroundViewerQuiet(viewer) && SocketsQuiet(database) &&
        CheckStep(shutdown(viewer.client.value, SD_SEND) == 0 && ReadFrame(database) == Save(viewer, balance, promoted, false, points, strength),
                  "save the exact signed-bit EXP balance and promoted state once at ordinary retirement") &&
        CheckAuthLogout(auth, viewer.sessionId, "release the quest EXP owner", viewer.uid) && SocketEnded(viewer.client.value);
}
} // namespace quest_exp_session

bool DriveScriptedQuestExperience(std::uint16_t port, SOCKET auth, SOCKET database,
                                  mainsvrt::CClientListener& listener, bool system, bool event)
{
    using namespace quest_exp_session;
    const unsigned count = system || event ? 1 : 4;
    for (unsigned mode = 0; mode != count; ++mode) {
        MonsterViewer owner{"QuestExpFixture", "qexpacct", 8127, 9046, false, 2};
        owner.x = owner.y = 7168;
        auto stats = arenaArmedStats;
        if (mode == 2) stats.experience = 0x7ffffffffffffffeULL;
        WorldFixtureLoad load;
        if (mode == 3) load.propertyPoints = 65535;
        ScriptedWorldScene scene; scene.includeServiceActors = false;
        if (!LoadScriptedWorldViewer(port, auth, database, owner, stats, load) ||
            !CheckStep(owner.Send(51, Request(1)), "ignore EXP awards while only loaded") ||
            !EnterScriptedWorldViewer(database, owner, scene) || !GroundViewerQuiet(owner) || !SocketsQuiet(database)) return false;
        std::uint64_t final = 0;
        bool promoted = false;
        if (system || event) {
            const std::uint64_t first = system ? 10 : 5;
            const auto negative = std::uint64_t{0} - first;
            if (!Reward(owner, database, 3, first, first, 74622) ||
                !Reward(owner, database, 2, negative, std::uint64_t{0} - (system ? 20 : 10), 74621) ||
                !Reward(owner, database, 4, negative, 0, 74623)) return false;
            final = negative;
        } else if (mode == 0) {
            if (!Reward(owner, database, 1, 6, 30, 74620, true)) return false;
            final = 6; promoted = true;
        } else if (mode == 1) {
            if (!Reward(owner, database, 4, 0, 0, 74623) ||
                !Reward(owner, database, 2, std::uint64_t{0} - 10, std::uint64_t{0} - 10, 74621) ||
                !Reward(owner, database, 3, std::uint64_t{0} - 5, 5, 74622) ||
                !Reward(owner, database, 3, 0, 5, 74622) || !Reward(owner, database, 3, 5, 5, 74622) ||
                !Reward(owner, database, 1, 11, 30, 74620, true)) return false;
            final = 11; promoted = true;
        } else if (mode == 2) {
            if (!Reward(owner, database, 3, 0x8000000000000003ULL, 5, 74622) ||
                !Reward(owner, database, 4, 0x8000000000000003ULL, 0, 74623) ||
                !Reward(owner, database, 3, 0x8000000000000008ULL, 5, 74622)) return false;
            final = 0x8000000000000008ULL;
        } else {
            if (!Reward(owner, database, 1, 6, 30, 74620, true, 65540) || !HighPointAllocations(owner, database)) return false;
            final = 6; promoted = true;
        }
        if (!Retire(auth, database, owner, final, promoted, mode == 3 ? 65534 : -1, mode == 3 ? 63 : 60) ||
            !CheckStep(listener.WorldPopulation() == 0 && SocketsQuiet(database), "retire each quest EXP case without extra writes")) return false;
    }
    return true;
}
