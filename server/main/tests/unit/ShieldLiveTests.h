#pragma once

// Included by ClientSessionTests.cpp after the shared arena and clock helpers.
namespace shield_live {
constexpr std::uint32_t uid = 9040;
constexpr std::uint32_t pid = 8121;
constexpr std::uint32_t itemId = 5445;
constexpr std::uint32_t swordId = 5447;
constexpr std::uint32_t twoHandId = 5448;
constexpr std::uint16_t twoHandIndex = 60036;
constexpr std::uint16_t itemIndex = 60035;
constexpr std::uint16_t swordIndex = 60002;
constexpr std::uint16_t monsterIndex = 60037;
constexpr std::uint32_t ownerX = 8192;
constexpr std::uint32_t ownerY = 7168;
constexpr std::uint32_t monsterX = 8160;

Bytes Inventory(bool worn)
{
    Bytes rows{3};
    AppendNumber(rows, itemId);
    AppendNumber(rows, itemIndex, 2);
    rows.push_back(0);
    AppendNumber(rows, worn ? 1 : 0);
    AppendNumber(rows, 1);
    rows.insert(rows.end(), {4, 3, 197, 0, 0, 0, 0, 0, 0, 0, 0});
    AppendNumber(rows, swordId);
    AppendNumber(rows, swordIndex, 2);
    rows.push_back(0);
    AppendNumber(rows, 1);
    AppendNumber(rows, 1);
    rows.insert(rows.end(), {100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0});
    AppendNumber(rows, twoHandId);
    AppendNumber(rows, twoHandIndex, 2);
    rows.push_back(0);
    AppendNumber(rows, 0);
    AppendNumber(rows, 1);
    rows.insert(rows.end(), {100, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0});
    return rows;
}

bool Load(std::uint16_t port, SOCKET auth, MonsterViewer& viewer, bool worn)
{
    const bool scriptedAuth = auth != INVALID_SOCKET;
    if (!NegotiateClient(viewer.client, port, viewer.row)) {
        return false;
    }
    viewer.requestRow = viewer.row;
    if (!CheckStep(viewer.Send(2, LoginCredentials("shieldacct", scriptedAuth ? "fixturepass" : "secret")),
                   "log in to the owned shield and two-hand equipment fixture")) {
        return false;
    }
    if (scriptedAuth) {
        const auto login = ReadFrame(auth);
        viewer.sessionId = login.size() >= 7 ? ReadNumber(login, 3) : 0;
        if (!CheckStep(viewer.sessionId && login[2] == 1 && SendFrame(auth, LoginResultFrame(viewer.sessionId, 1, uid)),
                       "approve the shield and two-hand equipment fixture account")) {
            return false;
        }
    }
    Bytes roster;
    AppendNumber(roster, pid);
    AppendText(roster, "ShieldFixture");
    roster.insert(roster.end(), {0, 2, 0, 0, 0, 0, 60, 1, 1, 1, 5, 0, 0, static_cast<std::uint8_t>(worn ? 2 : 1)});
    if (worn) {
        AppendNumber(roster, itemIndex, 2);
    }
    AppendNumber(roster, swordIndex, 2);
    Bytes selection;
    AppendNumber(selection, pid);
    AppendNumber(selection, 0);
    std::vector<Bytes> notices;
    if (worn) {
        notices.push_back(RecoveryNotice(15, 6));
    }
    notices.push_back(RecoveryNotice(9, 1016));
    notices.push_back(RecoveryNotice(17, 1000));
    FixtureActivationVitals vitals;
    return CheckCharacterRoster(INVALID_SOCKET, viewer.client.value, viewer.row, viewer.sessionId, uid, roster, nullptr,
                                scriptedAuth ? expiration : 0) &&
        CheckStep(viewer.Send(10, selection), "select the owned shield and two-hand equipment character") &&
        CheckActivationSnapshots(viewer.client.value, viewer.row, Bytes{0}, Bytes{0}, Inventory(worn), ownerX, false,
                                 ownerY, &vitals, &notices, worn ? 6 : 0, 1, 0) &&
        CheckStep(vitals.hp == (worn ? 80 : 149) && vitals.maxHp == 149 && vitals.mp == 157 && vitals.maxMp == 157,
                  "retain the measured shield vitals through the ordinary Data character load");
}

bool Enter(MonsterViewer& viewer, bool worn)
{
    std::array<std::uint16_t, 7> appearance{};
    appearance[1] = worn ? itemIndex : 0;
    return CheckStep(viewer.Send(11, Bytes{1, 0, 0, 0, 0}), "enter the owned shield arena at its persisted position") &&
        CheckSelfScene(viewer.client.value, viewer.row, false, viewer.worldId, viewer.name, ownerX,
                       &liveAppearance, swordIndex, 0, ownerY, &appearance);
}

bool Wear(MonsterViewer& viewer, bool worn)
{
    Bytes request;
    AppendNumber(request, itemId);
    Bytes appearance;
    AppendNumber(appearance, viewer.worldId);
    AppendNumber(appearance, itemId);
    AppendNumber(appearance, itemIndex, 2);
    return CheckStep(viewer.Send(worn ? 65 : 66, request) &&
                     viewer.Read() == RecoveryNotice(15, worn ? 6 : 0) &&
                     viewer.Read() == Frame(worn ? 5 : 6, appearance),
                     "apply the exact shield and two-hand equipment property and appearance transition");
}

bool SwordWear(MonsterViewer& viewer, bool worn, bool twoHand)
{
    const auto id = twoHand ? twoHandId : swordId;
    const auto index = twoHand ? twoHandIndex : swordIndex;
    Bytes request;
    AppendNumber(request, id);
    Bytes appearance;
    AppendNumber(appearance, viewer.worldId);
    AppendNumber(appearance, id);
    AppendNumber(appearance, index, 2);
    return CheckStep(viewer.Send(worn ? 65 : 66, request) &&
                     viewer.Read() == RecoveryNotice(9, worn ? 1016 : 16) &&
                     viewer.Read() == RecoveryNotice(17, worn ? 1000 : 0xffff) &&
                     viewer.Read() == Frame(worn ? 5 : 6, appearance),
                     "apply the exact sword or sword2h effects and common appearance transition");
}

bool Conflict(MonsterViewer& viewer, std::uint32_t iid, bool occupiedWeapon)
{
    Bytes request;
    AppendNumber(request, iid);
    if (!viewer.Send(65, request)) {
        return false;
    }
    if (occupiedWeapon && !CheckStep(viewer.Read() == Frame(67, Bytes{10}),
                                    "give occupied weapon denial before checking the shield conflict")) {
        return false;
    }
    return CheckStep(viewer.Send(27, {}) && viewer.Read() == Frame(93, Bytes{1}),
                     "keep the conflicting shield or sword2h request otherwise quiet");
}
bool Logout(MonsterViewer& viewer, SOCKET auth, mainsvrt::CClientListener& listener)
{
    return CheckStep(shutdown(viewer.client.value, SD_SEND) == 0, "disconnect the owned shield character normally") &&
        (auth == INVALID_SOCKET || CheckAuthLogout(auth, viewer.sessionId, "release the shield and two-hand equipment account", uid)) &&
        CheckStep(SocketEnded(viewer.client.value) && listener.WorldPopulation() == 0,
                  "finish the owned shield save and retire its world resident");
}
} // namespace shield_live

bool DriveLiveShieldTwoHand(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener,
                     mainsvrt::CIOWaitLoop& waitLoop, HANDLE wake,
                     const std::function<bool()>& finishEquipmentBeforeReload)
{
    using namespace shield_live;
    MonsterViewer owner{"ShieldFixture", "shieldacct", pid, uid, true, 2, swordIndex};
    owner.x = ownerX;
    owner.y = ownerY;
    owner.z = 0;
    fixtureWaitClock.Pause();
    ArenaMonster monster{monsterIndex, monsterX, ownerY, 133};
    if (!Load(port, auth, owner, false) || !Enter(owner, false)) {
        return false;
    }
    auto entered = owner.Read();
    const bool generatedEarlier = entered.size() >= 3 && entered[2] == 51;
    if (generatedEarlier) {
        if (!CheckStep(CheckArenaMonsterCreate(entered, monster), "bind the shield attacker generated by an earlier fixture clock")) {
            return false;
        }
        entered = owner.Read();
    }
    if (!CheckStep(entered == Frame(28, Bytes{0}), "enter the owned shield fixture after any existing actor announcement")) {
        return false;
    }
    // Ordinary requests demonstrate both conflict directions without an automatic replacement.
    if (!Wear(owner, true) || !Conflict(owner, twoHandId, true) ||
        !SwordWear(owner, false, false) || !Conflict(owner, twoHandId, false) ||
        !Wear(owner, false) || !SwordWear(owner, true, true) || !Conflict(owner, shield_live::itemId, false) ||
        !SwordWear(owner, false, true) || !SwordWear(owner, true, false)) {
        return false;
    }
    const auto timerOrigin = fixtureWaitClock.Read();
    const DWORD beforeGeneration = fixtureChatTick.load();
    const DWORD attackStart = (std::max)(beforeGeneration + 1000, monsterExperienceStartTick);
    if (!AdvanceFixtureTimers(waitLoop, wake, timerOrigin + 1100, beforeGeneration) ||
        !AdvanceFixtureTimers(waitLoop, wake, timerOrigin + 2102, attackStart)) {
        return false;
    }
    if (!generatedEarlier && !CheckStep(CheckArenaMonsterCreate(owner.Read(), monster), "generate the adjacent shield and two-hand equipment attacker")) {
        return false;
    }
    Bytes attack{1};
    AppendNumber(attack, monster.id);
    fixtureChatTick.store(attackStart - 1);
    listener.SeedHandshake(3);
    if (!CheckStep(owner.Send(15, attack), "provoke the shield attacker once with the weak owned sword")) {
        return false;
    }
    const auto trigger = owner.Read();
    if (!CheckStep(trigger.size() == 16 && trigger[2] == 62 && ReadNumber(trigger, 3) == owner.worldId &&
                   ReadNumber(trigger, 7) == monster.id && mainsvrt::protocol::ReadU16(trigger.data() + 11) <= 33 &&
                   mainsvrt::protocol::ReadU16(trigger.data() + 13) == 0 && trigger[15] <= 1,
                   "bind the single nonlethal weak-sword provocation")) {
        return false;
    }
    const auto monsterHp = 133 - mainsvrt::protocol::ReadU16(trigger.data() + 11);
    const auto hit = [&](DWORD tick, std::uint8_t damage) {
        listener.SeedHandshake(3);
        return VisitFixtureMonsterAi(waitLoop, wake, tick) &&
            CheckStep(owner.Read() == ArenaAttackResult(monster.id, owner.worldId, damage),
                      "measure incoming damage from actual equipped shield defense");
    };
    if (!hit(attackStart, 25) || !Wear(owner, true) ||
        !hit(attackStart + 900, 19) || !Wear(owner, false) ||
        !hit(attackStart + 1800, 25) || !Wear(owner, true) ||
        !Logout(owner, auth, listener) || !finishEquipmentBeforeReload()) {
        return false;
    }
    MonsterViewer returned{"ShieldFixture", "shieldacct", pid, uid, true, 2, swordIndex};
    returned.x = ownerX;
    returned.y = ownerY;
    returned.z = 0;
    if (!Load(port, auth, returned, true) || !Enter(returned, true)) {
        return false;
    }
    const auto resident = returned.Read();
    // The selected target is released on logout; the monster retains its last east-facing attack orientation.
    if (!CheckStep(returned.worldId != owner.worldId &&
                   resident == FixtureMonsterCreate(monsterIndex, monster.id, monsterX, monsterHp, 1, 0x2000, ownerY, 133) &&
                   returned.Read() == Frame(28, Bytes{0}),
                   "reload equipped shield on a fresh world ID beside the same surviving attacker")) {
        return false;
    }
    return Wear(returned, false) && Logout(returned, auth, listener);
}
