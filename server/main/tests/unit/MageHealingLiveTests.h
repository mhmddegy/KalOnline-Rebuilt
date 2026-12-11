#pragma once

// Real Data fixture: actors and equipment are provided by MageHealingSqlFixture.ps1.
namespace mage_healing_session {
using namespace mage_player_session;

bool Load(std::uint16_t port, SOCKET auth, MonsterViewer& v, const WorldFixtureStats& stats) {
    const bool scriptedAuth = auth != INVALID_SOCKET;
    if (!NegotiateClient(v.client, port, v.row)) return false;
    v.requestRow = v.row;
    if (!v.Send(2, LoginCredentials(v.login, scriptedAuth ? "fixturepass" : "secret"))) return false;
    if (scriptedAuth) {
        const auto login = ReadFrame(auth);
        v.sessionId = login.size() >= 7 ? ReadNumber(login, 3) : 0;
        if (!v.sessionId || !SendFrame(auth, LoginResultFrame(v.sessionId, 1, v.uid))) return false;
    }
    auto roster = Id(v.pid); AppendText(roster, v.name);
    roster.insert(roster.end(), {v.characterClass,9,0,0,0,0,stats.strength,1,stats.intelligence,1,5,0,0,static_cast<std::uint8_t>(v.armed)});
    if (v.armed) AppendNumber(roster, wandIndex, 2);
    auto selected = Id(v.pid); AppendNumber(selected, 0);
    if (!CheckCharacterRoster(INVALID_SOCKET, v.client.value, v.row, v.sessionId, v.uid, roster, nullptr, scriptedAuth ? expiration : 0) || !v.Send(10, selected)) return false;
    const auto inv = Inventory(v.armed, false);
    if (v.armed && !CheckStep(v.Read() == Frame(16, {2,8,1,10,1}), "load both learned healing skills")) return false;
    if (v.armed) for (const auto& packet : inv.activationNotices)
        if (!CheckStep(v.Read() == packet, "load exact neutral wand properties")) return false;
    if (!CheckStep(v.Read() == Frame(4, inv.clientRows) && v.Read() == Snapshot(v.armed, stats, 0), "load healing inventory and complete properties")) return false;
    const auto position = v.Read();
    return CheckStep(position.size() == 13 && position[2] == 27 && position[3] < 60 && position[4] < 24 &&
        ReadNumber(position, 5) == v.x && ReadNumber(position, 9) == v.y && v.Read() == Frame(22, {0,0}), "load healing actor position");
}

bool Prepare(MonsterViewer& caster, MonsterViewer& peer, unsigned skill, std::uint32_t target) {
    Bytes request{static_cast<std::uint8_t>(skill)}; AppendNumber(request, target);
    auto action = Id(caster.worldId); action.insert(action.end(), {5, static_cast<std::uint8_t>(skill)}); AppendNumber(action, target);
    return caster.Send(43, request) && CheckStep(caster.Read() == Frame(61, action) && peer.Read() == Frame(61, action), "broadcast healing preparation");
}

bool Drive(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener, const std::function<bool()>& readback) {
    fixtureWaitClock.Pause();
    MonsterViewer caster{"MagePvpA", "mpvpaccta", firstPid, firstUid, true, 9, wandIndex};
    caster.characterClass = 1; caster.x = x; caster.y = y; caster.z = 0;
    MonsterViewer peer{"MagePvpB", "mpvpacctb", firstPid+1, firstUid+1, false, 9};
    peer.characterClass = 0; peer.x = x+32; peer.y = y; peer.z = 0;
    auto cs = Stats(true, 200, 213, 1), ps = Stats(false, 200, 213, 0);
    if (!Load(port,auth,caster,cs) || !Enter(caster,INVALID_SOCKET) || !Load(port,auth,peer,ps) ||
        !Enter(peer,INVALID_SOCKET,&caster) || !Quiet(caster,peer,INVALID_SOCKET) ||
        !Prepare(caster,peer,8,caster.worldId) || !Prepare(caster,peer,10,peer.worldId)) return false;
    auto self = Bytes{8}; AppendNumber(self,caster.worldId); AppendNumber(self,caster.worldId); self.insert(self.end(),{0,1});
    if (!caster.Send(16,{8}) || !CheckStep(caster.Read()==Word(7,271) && caster.Read()==Word(8,201) &&
        caster.Read()==Frame(63,self) && peer.Read()==Frame(63,self), "self healing caps HP and debits MP")) return false;
    auto request = Bytes{10,0}; AppendNumber(request,peer.worldId);
    auto result = Bytes{10}; AppendNumber(result,caster.worldId); AppendNumber(result,peer.worldId); result.insert(result.end(),{0,1});
    if (!caster.Send(16,request) || !CheckStep(peer.Read()==Word(7,271) && caster.Read()==Word(8,191) &&
        caster.Read()==Frame(63,result) && peer.Read()==Frame(63,result), "target healing caps HP and debits MP")) return false;
    cs.hp=271; cs.mp=191; ps.hp=271;
    if (!Logout(peer,auth,INVALID_SOCKET,ps,0,&caster) || !Logout(caster,auth,INVALID_SOCKET,cs,0) || !readback()) return false;
    MonsterViewer reCaster{"MagePvpA", "mpvpaccta", firstPid, firstUid, true, 9, wandIndex};
    reCaster.characterClass=1; reCaster.x=x; reCaster.y=y; reCaster.z=0;
    MonsterViewer rePeer{"MagePvpB", "mpvpacctb", firstPid+1, firstUid+1, false, 9};
    rePeer.characterClass=0; rePeer.x=x+32; rePeer.y=y; rePeer.z=0;
    return Load(port,auth,reCaster,cs) && Logout(reCaster,auth,INVALID_SOCKET,cs,0,nullptr,false,true) &&
        Load(port,auth,rePeer,ps) && Logout(rePeer,auth,INVALID_SOCKET,ps,0,nullptr,false,true) &&
        CheckStep(listener.WorldPopulation()==0, "both healing actors cold reloaded and retired");
}
}
