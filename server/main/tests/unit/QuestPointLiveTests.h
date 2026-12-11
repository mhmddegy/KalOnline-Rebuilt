#pragma once

namespace quest_point_live {
constexpr std::uint32_t uid = 9042;
constexpr std::uint32_t pid = 8123;
constexpr std::uint32_t x = 9216;
constexpr std::uint32_t y = 7168;
constexpr std::uint16_t quest = 15022;

Bytes Request(std::uint16_t choice)
{
    Bytes request;
    AppendNumber(request, (std::uint32_t{quest} << 16) | choice);
    return request;
}

Bytes Snapshot(std::uint16_t contribution, std::uint16_t points)
{
    Bytes body{0, 0, 0};
    AppendNumber(body, contribution, 2);
    body.insert(body.end(), {60, 1, 1, 1, 5});
    for (const auto value : {149, 149, 157, 157, 16, 1, 0}) {
        AppendNumber(body, value, 2);
    }
    body.push_back(0);
    body.insert(body.end(), 8, 0);
    for (const auto value : {21, 33, 0xfffc, 0xfffd, 0}) {
        AppendNumber(body, value, 2);
    }
    AppendNumber(body, points, 2);
    body.insert(body.end(), 9, 0);
    return Frame(66, body);
}

bool Load(std::uint16_t port, SOCKET auth, MonsterViewer& viewer, bool reload)
{
    const bool scriptedAuth = auth != INVALID_SOCKET;
    if (!NegotiateClient(viewer.client, port, viewer.row)) return false;
    viewer.requestRow = viewer.row;
    if (!CheckStep(viewer.Send(2, LoginCredentials("qpointacct", scriptedAuth ? "fixturepass" : "secret")),
                   "log in to the owned quest point account")) return false;
    if (scriptedAuth) {
        const auto login = ReadFrame(auth);
        viewer.sessionId = login.size() >= 7 ? ReadNumber(login, 3) : 0;
        if (!CheckStep(viewer.sessionId && login[2] == 1 && SendFrame(auth, LoginResultFrame(viewer.sessionId, 1, uid)),
                       "approve the quest point account login")) return false;
    }
    auto roster = CharacterRecord(pid, "QPointFixture", 0, 2);
    roster.resize(roster.size() - 8);
    roster.insert(roster.end(), {60, 1, 1, 1, 5, 0, 0, 0});
    Bytes selection;
    AppendNumber(selection, pid);
    AppendNumber(selection, 0);
    if (!CheckCharacterRoster(INVALID_SOCKET, viewer.client.value, viewer.row, viewer.sessionId, uid, roster, nullptr,
                              scriptedAuth ? expiration : 0) ||
        !CheckStep(viewer.Send(10, selection) && viewer.Read() == Frame(4, Bytes{0}) &&
                   viewer.Read() == Snapshot(reload ? 9 : 0, reload ? 5 : 0),
                   "load the exact full quest point snapshot and empty inventory")) return false;
    const auto position = viewer.Read();
    return CheckStep(position.size() == 13 && position[2] == 27 && position[3] < 60 && position[4] < 24 &&
                     ReadNumber(position, 5) == x && ReadNumber(position, 9) == y &&
                     viewer.Read() == Frame(22, Bytes{0, 0}), "load the persisted quest point position and map state");
}

bool Reward(MonsterViewer& viewer, std::uint16_t choice, std::uint16_t contribution,
             std::uint16_t points, std::uint32_t page)
{
    Bytes html;
    AppendNumber(html, page);
    return CheckStep(viewer.Send(51, Request(choice)) && viewer.Read() == RecoveryNotice(30, contribution) &&
                     viewer.Read() == RecoveryNotice(24, points) && viewer.Read() == Frame(74, html),
                     "grant contribution then skill points before the ordered quest page");
}

bool Logout(MonsterViewer& viewer, SOCKET auth, mainsvrt::CClientListener& listener)
{
    return CheckStep(shutdown(viewer.client.value, SD_SEND) == 0 &&
                     (auth == INVALID_SOCKET || CheckAuthLogout(auth, viewer.sessionId, "release the quest point account", uid)) &&
                     SocketEnded(viewer.client.value) && listener.WorldPopulation() == 0,
                     "retire the owned quest point session normally");
}
} // namespace quest_point_live

bool DriveLiveQuestPointRewards(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener,
                                 const std::function<bool()>& finishBeforeReload)
{
    MonsterViewer owner{"QPointFixture", "qpointacct", quest_point_live::pid, quest_point_live::uid, false, 2};
    owner.x = quest_point_live::x;
    owner.y = quest_point_live::y;
    owner.z = 0;
    if (!quest_point_live::Load(port, auth, owner, false) ||
        !CheckStep(owner.Send(11, Bytes{1, 0, 0, 0, 0}), "enter the ordinary quest point fixture") ||
        !CheckSelfScene(owner.client.value, owner.row, false, owner.worldId, owner.name, owner.x,
                       &liveAppearance, 0, 0, owner.y) ||
        !CheckStep(owner.Read() == Frame(28, Bytes{0}), "finish the guildless quest point scene") ||
        !quest_point_live::Reward(owner, 1, 7, 3, 74600) || !quest_point_live::Reward(owner, 2, 9, 5, 74601) ||
        !GroundViewerQuiet(owner) || !quest_point_live::Logout(owner, auth, listener) || !finishBeforeReload()) return false;

    MonsterViewer returned{"QPointFixture", "qpointacct", quest_point_live::pid, quest_point_live::uid, false, 2};
    returned.x = quest_point_live::x;
    returned.y = quest_point_live::y;
    returned.z = 0;
    return quest_point_live::Load(port, auth, returned, true) &&
        CheckStep(returned.Send(51, quest_point_live::Request(1)), "keep loaded-only point reward requests quiet") &&
        quest_point_live::Logout(returned, auth, listener);
}
