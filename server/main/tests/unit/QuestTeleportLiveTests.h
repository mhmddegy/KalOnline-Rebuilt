#pragma once

namespace quest_teleport_live {
constexpr std::uint32_t uid = 9050;
constexpr std::uint32_t pid = 8131;
constexpr std::uint32_t x = 13312;
constexpr std::uint32_t y = 7168;
constexpr std::uint16_t quest = 15024;

Bytes Request(std::uint16_t choice)
{
    Bytes request;
    AppendNumber(request, (std::uint32_t{quest} << 16) | choice);
    return request;
}

Bytes Snapshot(bool) { return quest_exp_live::Snapshot(false); }

bool Load(std::uint16_t port, SOCKET auth, MonsterViewer& viewer, bool reload)
{
    const bool scriptedAuth = auth != INVALID_SOCKET;
    if (!NegotiateClient(viewer.client, port, viewer.row)) return false;
    viewer.requestRow = viewer.row;
    if (!CheckStep(viewer.Send(2, LoginCredentials("qtelacct", scriptedAuth ? "fixturepass" : "secret")),
                   "log in to the owned quest teleport account")) return false;
    if (scriptedAuth) {
        const auto login = ReadFrame(auth);
        viewer.sessionId = login.size() >= 7 ? ReadNumber(login, 3) : 0;
        if (!CheckStep(viewer.sessionId && login[2] == 1 && SendFrame(auth, LoginResultFrame(viewer.sessionId, 1, uid)),
                       "approve the quest teleport account login")) return false;
    }
    auto roster = CharacterRecord(pid, "QTelFixture", 0, 2);
    roster.resize(roster.size() - 8);
    roster.insert(roster.end(), {60, 1, 1, 1, 5, 0, 0, 0});
    Bytes selection;
    AppendNumber(selection, pid);
    AppendNumber(selection, 0);
    if (!CheckCharacterRoster(INVALID_SOCKET, viewer.client.value, viewer.row, viewer.sessionId, uid, roster, nullptr,
                              scriptedAuth ? expiration : 0) ||
        !CheckStep(viewer.Send(10, selection) && viewer.Read() == Frame(4, Bytes{0}) &&
                   viewer.Read() == Snapshot(reload),
                   "load the exact full quest teleport snapshot and empty inventory")) return false;
    const auto position = viewer.Read();
    return CheckStep(position.size() == 13 && position[2] == 27 && position[3] < 60 && position[4] < 24 &&
                     ReadNumber(position, 5) == (reload ? 14336u : x) && ReadNumber(position, 9) == y &&
                     viewer.Read() == Frame(22, Bytes{0, 0}), "load the persisted quest teleport position and map state");
}

bool Reward(MonsterViewer& viewer)
{
    return quest_teleport_session::Offer(viewer, 10, 1, 14336, y, 74640) &&
        quest_teleport_session::Ack(viewer, 2, 0x12345678) && GroundViewerQuiet(viewer);
}

bool Logout(MonsterViewer& viewer, SOCKET auth, mainsvrt::CClientListener& listener)
{
    return CheckStep(shutdown(viewer.client.value, SD_SEND) == 0 &&
                     (auth == INVALID_SOCKET || CheckAuthLogout(auth, viewer.sessionId, "release the quest teleport account", uid)) &&
                     SocketEnded(viewer.client.value) && listener.WorldPopulation() == 0,
                     "retire the owned quest teleport session normally");
}
} // namespace quest_teleport_live

bool DriveLiveQuestTeleport(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener,
                                 const std::function<bool()>& finishBeforeReload)
{
    MonsterViewer owner{"QTelFixture", "qtelacct", quest_teleport_live::pid, quest_teleport_live::uid, false, 2};
    owner.x = quest_teleport_live::x;
    owner.y = quest_teleport_live::y;
    owner.z = 0;
    if (!quest_teleport_live::Load(port, auth, owner, false) ||
        !CheckStep(owner.Send(11, Bytes{1, 0, 0, 0, 0}), "enter the ordinary quest teleport fixture") ||
        !CheckSelfScene(owner.client.value, owner.row, false, owner.worldId, owner.name, owner.x,
                       &liveAppearance, 0, 0, owner.y) ||
        !CheckStep(owner.Read() == Frame(28, Bytes{0}), "finish the guildless quest teleport scene") ||
        !quest_teleport_live::Reward(owner) ||
        !GroundViewerQuiet(owner) || !quest_teleport_live::Logout(owner, auth, listener) || !finishBeforeReload()) return false;

    MonsterViewer returned{"QTelFixture", "qtelacct", quest_teleport_live::pid, quest_teleport_live::uid, false, 2};
    returned.x = quest_teleport_live::x;
    returned.y = quest_teleport_live::y;
    returned.z = 0;
    return quest_teleport_live::Load(port, auth, returned, true) &&
        CheckStep(returned.Send(51, quest_teleport_live::Request(1)), "keep loaded-only point reward requests quiet") &&
        quest_teleport_live::Logout(returned, auth, listener);
}
