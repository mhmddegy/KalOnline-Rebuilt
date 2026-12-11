#pragma once

namespace quest_point_session {
constexpr std::uint16_t quest = 15022;

Bytes Request(std::uint16_t choice)
{
    Bytes body;
    AppendNumber(body, (std::uint32_t{quest} << 16) | choice);
    return body;
}

bool Page(MonsterViewer& viewer, std::uint16_t choice, std::uint32_t page)
{
    return CheckStep(viewer.Send(mainsvrt::protocol::client_to_main::quest, Request(choice)),
                     "run the normal ordered contribution condition") && QuestPage(viewer, page);
}

bool Value(const MonsterViewer& viewer, SOCKET database, std::uint8_t selector, std::int32_t value)
{
    const auto word = static_cast<std::uint16_t>(value);
    Bytes write;
    AppendNumber(write, viewer.pid);
    write.push_back(selector);
    AppendNumber(write, word, 2);
    return CheckStep(viewer.Read() == RecoveryNotice(selector, word) &&
                     ReadFrame(database) == Frame(mainsvrt::protocol::main_to_db::updateCharacterProperty, write),
                     "emit the exact low-word S2C69 and owned DB16 point value in authored order");
}

bool Reward(MonsterViewer& viewer, SOCKET database, std::uint16_t choice,
            std::int32_t contribution, std::int32_t points, std::uint32_t page)
{
    return CheckStep(viewer.Send(mainsvrt::protocol::client_to_main::quest, Request(choice)),
                     "execute both signed point actions through C2S51") &&
        Value(viewer, database, 30, contribution) && Value(viewer, database, 24, points) && QuestPage(viewer, page);
}

bool SkillGate(MonsterViewer& viewer, SOCKET database)
{
    // Both requests are otherwise eligible: class0/specialty1/LV2, known skill1 rank1,
    // and unlearned skill4 with its authored level1/mask1/no-prerequisite definition.
    return CheckStep(viewer.Send(mainsvrt::protocol::client_to_main::learnSkill, Bytes{4}) &&
                     viewer.Send(mainsvrt::protocol::client_to_main::upgradeSkill, Bytes{1}),
                     "probe otherwise eligible skill learning and upgrading with a nonpositive signed balance") &&
        GroundViewerQuiet(viewer) && CheckStep(SocketsQuiet(database), "keep both nonpositive skill requests quiet on Data");
}

bool PositiveSkills(MonsterViewer& viewer, SOCKET database)
{
    Bytes learned;
    AppendNumber(learned, viewer.pid);
    learned.push_back(4);
    AppendNumber(learned, 65533, 2);
    Bytes upgraded;
    AppendNumber(upgraded, viewer.pid);
    upgraded.insert(upgraded.end(), {1, 2});
    AppendNumber(upgraded, 65532, 2);
    return CheckStep(viewer.Send(mainsvrt::protocol::client_to_main::learnSkill, Bytes{4}) &&
                     viewer.Read() == Frame(mainsvrt::protocol::main_to_client::updateSkill, Bytes{4, 1}) &&
                     ReadFrame(database) == Frame(mainsvrt::protocol::main_to_db::learnSkill, learned),
                     "learn the same eligible first-rank-free skill after restoring a positive full balance") &&
        CheckStep(viewer.Send(mainsvrt::protocol::client_to_main::upgradeSkill, Bytes{1}) &&
                  viewer.Read() == RecoveryNotice(24, 65532) &&
                  viewer.Read() == Frame(mainsvrt::protocol::main_to_client::updateSkill, Bytes{1, 2}) &&
                  ReadFrame(database) == Frame(mainsvrt::protocol::main_to_db::upgradeSkill, upgraded),
                  "upgrade the same eligible learned skill and spend one positive runtime point");
}

bool Save(SOCKET auth, SOCKET database, const MonsterViewer& viewer, std::uint8_t specialty,
          std::uint16_t contribution, std::uint16_t points)
{
    Bytes body;
    AppendNumber(body, viewer.pid);
    body.insert(body.end(), {2, specialty});
    AppendNumber(body, contribution, 2);
    AppendFixtureQword(body, 0);
    body.insert(body.end(), {0, 60, 1, 1, 1, 5});
    AppendNumber(body, 149, 2);
    AppendNumber(body, 157, 2);
    AppendNumber(body, 0, 2);
    AppendNumber(body, points, 2);
    body.insert(body.end(), {0, 0});
    AppendNumber(body, viewer.x);
    AppendNumber(body, viewer.y);
    AppendNumber(body, viewer.z);
    body.insert(body.end(), 5, 0);
    return CheckStep(shutdown(viewer.client.value, SD_SEND) == 0 &&
                     ReadFrame(database) == Frame(mainsvrt::protocol::main_to_db::saveCharacterProperties, body),
                     "save the complete character with exact narrowed contribution and remaining skill points") &&
        CheckAuthLogout(auth, viewer.sessionId, "release the quest point account", viewer.uid) &&
        CheckStep(SocketEnded(viewer.client.value), "retire the scripted quest point character");
}
} // namespace quest_point_session

bool DriveScriptedQuestPointRewards(std::uint16_t port, SOCKET auth, SOCKET database, mainsvrt::CClientListener& listener)
{
    using namespace quest_point_session;
    for (unsigned mode = 0; mode != 2; ++mode) {
        MonsterViewer owner{"QuestPointFixture", "qpointacct", 8123, 9042, false, 2};
        owner.x = owner.y = 7168;
        WorldFixtureLoad load;
        load.specialty = mode ? 1 : 0;
        if (mode) load.skills = Bytes{1, 1, 1};
        ScriptedWorldScene scene;
        scene.includeServiceActors = false;
        if (!LoadScriptedWorldViewer(port, auth, database, owner, arenaArmedStats, load) ||
            !CheckStep(owner.Send(mainsvrt::protocol::client_to_main::quest, Request(1)),
                       "ignore a point action while loaded before world entry") ||
            !EnterScriptedWorldViewer(database, owner, scene) || !GroundViewerQuiet(owner) || !SocketsQuiet(database) ||
            (mode && !SkillGate(owner, database)) ||
            !Reward(owner, database, 1, 7, 3, 74600) || !Reward(owner, database, 2, 9, 5, 74601)) return false;
        if (mode) {
            if (!Reward(owner, database, 3, 9, 5, 74602) ||
                !Reward(owner, database, 4, -1, -1, 74603) || !SkillGate(owner, database) ||
                !Page(owner, 6, 74605) ||
                !Reward(owner, database, 5, 65535, 65535, 74604) || !Page(owner, 6, 74606) ||
                !Reward(owner, database, 7, -2147418114, -2147418114, 74607) || !Page(owner, 8, 74608) ||
                !Reward(owner, database, 9, 65533, 65533, 74610) || !Page(owner, 8, 74609) ||
                !PositiveSkills(owner, database)) return false;
        }
        if (!GroundViewerQuiet(owner) || !SocketsQuiet(database) ||
            !Save(auth, database, owner, load.specialty, mode ? 65533 : 9, mode ? 65532 : 5) ||
            !CheckStep(listener.WorldPopulation() == 0 && SocketsQuiet(database),
                       "retire each point fixture without a second persistence operation")) return false;
    }
    return true;
}
