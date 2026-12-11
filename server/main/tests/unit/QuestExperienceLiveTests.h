#pragma once

namespace quest_exp_live {
constexpr std::uint32_t uid = 9046;
constexpr std::uint32_t pid = 8127;
constexpr std::uint32_t x = 11264;
constexpr std::uint32_t y = 7168;
constexpr std::uint16_t quest = 15023;

Bytes Request(std::uint16_t choice)
{
    Bytes request;
    AppendNumber(request, (std::uint32_t{quest} << 16) | choice);
    return request;
}

Bytes Snapshot(bool reload)
{
    Bytes body{0, 0, 0};
    AppendNumber(body, 0, 2);
    body.insert(body.end(), {60, 1, 1, 1, 5});
    for (const auto value : {reload ? 167 : 149, reload ? 167 : 149, reload ? 165 : 157,
                             reload ? 165 : 157, 16, 1, 0}) AppendNumber(body, value, 2);
    body.push_back(0);
    AppendFixtureQword(body, reload ? 6 : 0);
    for (const auto value : {reload ? 22 : 21, reload ? 34 : 33, 0xfffc, 0xfffd, reload ? 5 : 0})
        AppendNumber(body, value, 2);
    AppendNumber(body, reload ? 1 : 0, 2);
    body.insert(body.end(), 9, 0);
    return Frame(66, body);
}

bool Load(std::uint16_t port, SOCKET auth, MonsterViewer& viewer, bool reload)
{
    const bool scriptedAuth = auth != INVALID_SOCKET;
    if (!NegotiateClient(viewer.client, port, viewer.row)) return false;
    viewer.requestRow = viewer.row;
    if (!CheckStep(viewer.Send(2, LoginCredentials("qexpacct", scriptedAuth ? "fixturepass" : "secret")),
                   "log in to the owned quest EXP account")) return false;
    if (scriptedAuth) {
        const auto login = ReadFrame(auth);
        viewer.sessionId = login.size() >= 7 ? ReadNumber(login, 3) : 0;
        if (!CheckStep(viewer.sessionId && login[2] == 1 && SendFrame(auth, LoginResultFrame(viewer.sessionId, 1, uid)),
                       "approve the quest EXP account login")) return false;
    }
    auto roster = CharacterRecord(pid, "QuestExpFixture", 0, reload ? 3 : 2);
    roster.resize(roster.size() - 8);
    roster.insert(roster.end(), {60, 1, 1, 1, 5, 0, 0, 0});
    Bytes selection;
    AppendNumber(selection, pid);
    AppendNumber(selection, 0);
    if (!CheckCharacterRoster(INVALID_SOCKET, viewer.client.value, viewer.row, viewer.sessionId, uid, roster, nullptr,
                              scriptedAuth ? expiration : 0) ||
        !CheckStep(viewer.Send(10, selection) && viewer.Read() == Frame(4, Bytes{0}) &&
                   viewer.Read() == Snapshot(reload),
                   "load the exact full quest EXP snapshot and empty inventory")) return false;
    const auto position = viewer.Read();
    return CheckStep(position.size() == 13 && position[2] == 27 && position[3] < 60 && position[4] < 24 &&
                     ReadNumber(position, 5) == x && ReadNumber(position, 9) == y &&
                     viewer.Read() == Frame(22, Bytes{0, 0}), "load the persisted quest EXP position and map state");
}

bool Reward(MonsterViewer& viewer)
{
    Bytes effect; AppendNumber(effect, viewer.worldId); effect.push_back(3);
    Bytes html; AppendNumber(html, 74620);
    return CheckStep(viewer.Send(mainsvrt::protocol::client_to_main::quest, Request(1)) &&
        viewer.Read() == Frame(69, Bytes{26, 3}) && viewer.Read() == Frame(69, Bytes{5, 167, 0, 167, 0}) &&
        viewer.Read() == Frame(69, Bytes{6, 165, 0, 165, 0}) && viewer.Read() == Frame(69, Bytes{27, 22, 0, 34, 0}) &&
        viewer.Read() == Frame(73, effect) && viewer.Read() == RecoveryNotice(23, 5) && viewer.Read() == RecoveryNotice(24, 1) &&
        viewer.Read() == quest_exp_session::Notice(6, 30) && viewer.Read() == Frame(74, html),
        "grant quest EXP30 and promote with exact full-width remainder, vitals, effect, points and final page");
}

bool Logout(MonsterViewer& viewer, SOCKET auth, mainsvrt::CClientListener& listener)
{
    return CheckStep(shutdown(viewer.client.value, SD_SEND) == 0 &&
                     (auth == INVALID_SOCKET || CheckAuthLogout(auth, viewer.sessionId, "release the quest EXP account", uid)) &&
                     SocketEnded(viewer.client.value) && listener.WorldPopulation() == 0,
                     "retire the owned quest EXP session normally");
}
} // namespace quest_exp_live

bool DriveLiveQuestExperience(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener,
                                 const std::function<bool()>& finishBeforeReload)
{
    MonsterViewer owner{"QuestExpFixture", "qexpacct", quest_exp_live::pid, quest_exp_live::uid, false, 2};
    owner.x = quest_exp_live::x;
    owner.y = quest_exp_live::y;
    owner.z = 0;
    if (!quest_exp_live::Load(port, auth, owner, false) ||
        !CheckStep(owner.Send(11, Bytes{1, 0, 0, 0, 0}), "enter the ordinary quest EXP fixture") ||
        !CheckSelfScene(owner.client.value, owner.row, false, owner.worldId, owner.name, owner.x,
                       &liveAppearance, 0, 0, owner.y) ||
        !CheckStep(owner.Read() == Frame(28, Bytes{0}), "finish the guildless quest EXP scene") ||
        !quest_exp_live::Reward(owner) ||
        !GroundViewerQuiet(owner) || !quest_exp_live::Logout(owner, auth, listener) || !finishBeforeReload()) return false;

    MonsterViewer returned{"QuestExpFixture", "qexpacct", quest_exp_live::pid, quest_exp_live::uid, false, 2};
    returned.x = quest_exp_live::x;
    returned.y = quest_exp_live::y;
    returned.z = 0;
    return quest_exp_live::Load(port, auth, returned, true) &&
        CheckStep(returned.Send(51, quest_exp_live::Request(1)), "keep loaded-only point reward requests quiet") &&
        quest_exp_live::Logout(returned, auth, listener);
}
