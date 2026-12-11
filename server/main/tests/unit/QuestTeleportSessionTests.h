#pragma once

namespace quest_teleport_session {
Bytes Request(std::uint16_t choice) { Bytes out; AppendNumber(out, (15024u << 16) | choice); return out; }

bool Offer(MonsterViewer& owner, std::uint16_t choice, std::uint8_t map, std::uint32_t x, std::uint32_t y, std::uint32_t page)
{
    Bytes body{map}; AppendNumber(body, x); AppendNumber(body, y); AppendNumber(body, 0); body.push_back(0);
    return CheckStep(owner.Send(mainsvrt::protocol::client_to_main::quest, Request(choice)) &&
        owner.Read() == Frame(mainsvrt::protocol::main_to_client::travelOffer, body) &&
        owner.Read() == Frame(22, Bytes{0, 0}), "offer wrapped action coordinates before destination map state") && QuestPage(owner, page);
}

bool Ack(MonsterViewer& owner, std::uint8_t accepted, std::uint32_t z)
{
    Bytes body{accepted}; AppendNumber(body, z);
    return CheckStep(owner.Send(mainsvrt::protocol::client_to_main::acknowledgeTravel, body), "send ordinary travel acknowledgment");
}

bool Retire(MonsterViewer& owner, SOCKET auth, SOCKET database, std::uint8_t map, bool knockout = false,
            const MonsterViewer* nearby = nullptr)
{
    auto save = quest_exp_session::Save(owner, 0, false, false); save[34] = map;
    if (knockout) save[25] = save[26] = 0;
    Bytes id; AppendNumber(id, owner.worldId);
    return GroundViewerQuiet(owner) && CheckStep(SocketsQuiet(database) && shutdown(owner.client.value, SD_SEND) == 0 &&
        ReadFrame(database) == save, "persist exact committed or still-pending teleport position only at normal retirement") &&
        (!knockout || CheckKnockoutBuffSave(database, owner.pid, {600, false, 590})) &&
        (!nearby || CheckStep(nearby->Read() == Frame(55, id), "remove the same resident at retirement")) &&
        CheckAuthLogout(auth, owner.sessionId, "release quest teleport owner", owner.uid) && SocketEnded(owner.client.value);
}
}

bool DriveScriptedQuestTeleport(std::uint16_t port, SOCKET auth, SOCKET database, mainsvrt::CClientListener& listener)
{
    using namespace quest_teleport_session;
    MonsterViewer owner{"QTelFixture", "qtelacct", 8131, 9050, false, 2}; owner.x = 128; owner.y = 4096;
    MonsterViewer old{"QTelOld", "qtelold", 8132, 9051, false, 2}; old.x = 160; old.y = 4096;
    MonsterViewer next{"QTelNew", "qtelnew", 8133, 9052, false, 2}; next.x = 4128; next.y = 4128;
    ScriptedWorldScene empty; empty.includeServiceActors = false;
    auto beside = empty; beside.incumbent = &owner;
    if (!LoadScriptedWorldViewer(port, auth, database, owner, arenaArmedStats) ||
        !CheckStep(owner.Send(51, Request(1)), "ignore teleport while only loaded") ||
        !EnterScriptedWorldViewer(database, owner, empty) ||
        !LoadScriptedWorldViewer(port, auth, database, old, arenaArmedStats) || !EnterScriptedWorldViewer(database, old, beside) ||
        !LoadScriptedWorldViewer(port, auth, database, next, arenaArmedStats) || !EnterScriptedWorldViewer(database, next, empty) ||
        !Offer(owner, 12, 2, 4352, 4096, 74641) || !Offer(owner, 6, 31, 0, 0, 74645) ||
        !Offer(owner, 11, 1, 4096, 4096, 74640)) return false;
    for (const auto choice : std::array<std::uint16_t, 5>{{3, 4, 5, 7, 8}}) {
        if (!CheckStep(owner.Send(51, Request(choice)), "reject invalid map/cell/signed coordinates without erasing target") ||
            !QuestPage(owner, 74639u + choice)) return false;
    }
    if (!Ack(owner, 0, 99) || !GroundViewerQuiet(owner) || !GroundViewerQuiet(old) || !GroundViewerQuiet(next) ||
        !CheckStep(SocketsQuiet(database), "declined offers do not write Data or change sight")) return false;
    Bytes id; AppendNumber(id, owner.worldId);
    if (!Ack(owner, 2, 0x12345678) || !CheckStep(old.Read() == Frame(55, id) &&
        owner.Read() == PlayerScene(next.worldId, next.name, liveAppearance, next.x, next.z, 0x2000, false, 1, 0, next.y) &&
        next.Read() == PlayerScene(owner.worldId, owner.name, liveAppearance, 4096, 0x12345678, 0x2000, false, 1, 0, 4096),
        "move ownership with old removal and reciprocal new sight, preserving runtime ID")) return false;
    owner.x = 4096; owner.y = 4096; owner.z = 0x12345678;
    if (!Ack(owner, 1, 0xffffffffu) || !CheckStep(next.Read() == Frame(55, id) &&
        owner.Read() == PlayerScene(next.worldId, next.name, liveAppearance, next.x, next.z, 0x2000, false, 1, 0, next.y) &&
        next.Read() == PlayerScene(owner.worldId, owner.name, liveAppearance, owner.x, 0xffffffffu, 0x2000, false, 1, 0, owner.y),
        "reuse retained accepted target and apply full repeated client Z")) return false;
    owner.z = 0xffffffffu;
    if (!Retire(owner, auth, database, 1, false, &next) ||
        !LogoutScriptedWorldViewer(auth, database, old, arenaArmedStats) ||
        !LogoutScriptedWorldViewer(auth, database, next, arenaArmedStats)) return false;
    for (unsigned mode = 0; mode != 2; ++mode) {
        MonsterViewer pending{"QTelFixture", "qtelacct", 8131, 9050, false, 2}; pending.x = 128; pending.y = 4096;
        auto stats = arenaArmedStats; if (mode) stats.hp = 0;
        auto scene = empty; if (mode) scene.state = 2;
        if (!LoadScriptedWorldViewer(port, auth, database, pending, stats, {}, {600, mode != 0}) ||
            !EnterScriptedWorldViewer(database, pending, scene) || !Offer(pending, 11, 1, 4096, 4096, 74640)) return false;
        if (mode) {
            if (!Ack(pending, 2, 0xabcdef01) || !GroundViewerQuiet(pending)) return false;
            pending.x = 4096; pending.y = 4096; pending.z = 0xabcdef01;
        }
        if (!Retire(pending, auth, database, mode ? 1 : 0, mode != 0)) return false;
    }
    return CheckStep(listener.WorldPopulation() == 0 && SocketsQuiet(database), "retire all quest teleport owners exactly once");
}
