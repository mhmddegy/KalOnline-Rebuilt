#pragma once

namespace quest_general_state_live {
constexpr std::uint32_t uid = 9054;
constexpr std::uint32_t pid = 8135;
constexpr std::uint32_t x = 17408;
constexpr std::uint32_t y = 7168;
constexpr std::uint16_t quest = 15025;

Bytes Request(std::uint16_t choice)
{
    Bytes request;
    AppendNumber(request, (std::uint32_t{quest} << 16) | choice);
    return request;
}

Bytes Inventory(std::uint32_t iid) { Bytes b{1};AppendNumber(b,iid);AppendNumber(b,237,2);b.push_back(0);AppendNumber(b,0);AppendNumber(b,1);return Frame(4,b); }

Bytes Snapshot(bool) { return quest_exp_live::Snapshot(false); }

bool Load(std::uint16_t port, SOCKET auth, MonsterViewer& viewer, bool reload,std::uint32_t reward=0)
{
    const bool scriptedAuth = auth != INVALID_SOCKET;
    if (!NegotiateClient(viewer.client, port, viewer.row)) return false;
    viewer.requestRow = viewer.row;
    if (!CheckStep(viewer.Send(2, LoginCredentials("qstateacct", scriptedAuth ? "fixturepass" : "secret")),
                   "log in to the owned quest teleport account")) return false;
    if (scriptedAuth) {
        const auto login = ReadFrame(auth);
        viewer.sessionId = login.size() >= 7 ? ReadNumber(login, 3) : 0;
        if (!CheckStep(viewer.sessionId && login[2] == 1 && SendFrame(auth, LoginResultFrame(viewer.sessionId, 1, uid)),
                       "approve the quest teleport account login")) return false;
    }
    auto roster = CharacterRecord(pid, "QStateFixture", 0, 2);
    roster.resize(roster.size() - 8);
    roster.insert(roster.end(), {60, 1, 1, 1, 5, 0, 0, 0});
    Bytes selection;
    AppendNumber(selection, pid);
    AppendNumber(selection, 0);
    if (!CheckCharacterRoster(INVALID_SOCKET, viewer.client.value, viewer.row, viewer.sessionId, uid, roster, nullptr,
                              scriptedAuth ? expiration : 0) ||
        !CheckStep(viewer.Send(10, selection) && viewer.Read() == (reload ? Inventory(reward) : Frame(4, Bytes{0})) &&
                   viewer.Read() == Snapshot(reload),
                   "load the exact full quest teleport snapshot and empty inventory")) return false;
    const auto position = viewer.Read();
    return CheckStep(position.size() == 13 && position[2] == 27 && position[3] < 60 && position[4] < 24 &&
                     ReadNumber(position, 5) == x && ReadNumber(position, 9) == y &&
                     viewer.Read() == Frame(22, Bytes{0, 0}), "load the persisted quest teleport position and map state");
}

bool Logout(MonsterViewer& viewer, SOCKET auth, mainsvrt::CClientListener& listener)
{
    return CheckStep(shutdown(viewer.client.value, SD_SEND) == 0 &&
                     (auth == INVALID_SOCKET || CheckAuthLogout(auth, viewer.sessionId, "release the quest teleport account", uid)) &&
                     SocketEnded(viewer.client.value) && listener.WorldPopulation() == 0,
                     "retire the owned quest teleport session normally");
}
} // namespace quest_general_state_live

bool DriveLiveQuestGeneralState(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,const std::function<bool(std::uint32_t)>& finishBeforeReload)
{
    using namespace quest_general_state_live;
    MonsterViewer owner{"QStateFixture","qstateacct",pid,uid,false,2};owner.x=x;owner.y=y;owner.z=0;
    if(!Load(port,auth,owner,false)||!owner.Send(11,Bytes{1,0,0,0,0})||
       !CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,owner.x,&liveAppearance,0,0,owner.y)||
       owner.Read()!=Frame(28,Bytes{0})||!owner.Send(15,Bytes{1,0,0,0,0})||!GroundViewerQuiet(owner))return false;
    const auto now=ReadFixtureChatTick();const auto timer=fixtureWaitClock.Read();
    if(!quest_general_state_session::Set(owner,1,32,74900,nullptr,true))return false;
    listener.SeedHandshake(13);std::uint32_t reward=0;
    if(!AdvanceFixtureTimers(waitLoop,wake,timer+1100,now+600000)||
       !ReadNewMerchantItem(owner,INVALID_SOCKET,237,1,2,reward)||owner.Read()!=Frame(67,Bytes{44})||
       !quest_general_state_session::Page(owner,3,74902)||!Logout(owner,auth,listener)||!finishBeforeReload(reward))return false;
    MonsterViewer returned{"QStateFixture","qstateacct",pid,uid,false,2};returned.x=x;returned.y=y;returned.z=0;
    return Load(port,auth,returned,true,reward)&&returned.Send(11,Bytes{1,0,0,0,0})&&
        CheckSelfScene(returned.client.value,returned.row,false,returned.worldId,returned.name,returned.x,&liveAppearance,0,0,returned.y)&&
        returned.Read()==Frame(28,Bytes{0})&&quest_general_state_session::Page(returned,3,74903)&&
        GroundViewerQuiet(returned)&&Logout(returned,auth,listener);
}
