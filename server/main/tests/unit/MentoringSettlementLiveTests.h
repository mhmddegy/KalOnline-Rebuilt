#pragma once

// Full connected Main -> Data settlement using a real generated monster drop.
// This fixture requires the dedicated disposable PartyLoot+MLM SQL catalog.
bool DriveLiveMentoringSettlement(std::uint16_t port, SOCKET auth, mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop, HANDLE wake,
    const std::function<bool(const party_loot_session::Result&)>& connected,
    const std::function<bool()>& beforeReload)
{
    using namespace party_loot_session;
    MonsterViewer student{"PartyLootA","plootaccta",8211,9130,true,2,60140};
    MonsterViewer mentor{"PartyLootB","plootacctb",8212,9131,false,2};
    student.x=45056; mentor.x=45088; student.y=mentor.y=7168; student.z=mentor.z=0;
    Result result; ArenaMonster monster{60142,45024,7168,1};
    if(!party_loot_live::Load(port,auth,student,false,result)||!party_loot_live::Enter(student,nullptr,&monster)||
       !party_loot_live::Load(port,auth,mentor,false,result)||!party_loot_live::Enter(mentor,&student,&monster)) return false;
    Bytes consent{2,2}; AppendNumber(consent,mentor.worldId);
    Bytes mentorResult{43,17,1}; AppendText(mentorResult,student.name);
    Bytes studentResult{43,18,0}; AppendText(studentResult,mentor.name);
    if(!CheckStep(student.Send(85,consent),"accept direct mentor relationship")||
       !Expect(mentor,Frame(68,mentorResult),{},"mentor receives acceptance")||
       !Expect(student,Frame(68,studentResult),{},"student receives acceptance")||!Pair(student,mentor)) return false;
    const bool generated=monster.id!=0;
    const auto origin=fixtureWaitClock.Read(); const DWORD before=fixtureChatTick.load();
    const auto attackStart=(std::max)(before+1000,monsterExperienceStartTick);
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,before)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,attackStart)) return false;
    if(!generated){const auto spawn=Read(student,{&student,&mentor});
        if(!CheckStep(CheckArenaMonsterCreate(spawn,monster),"mentoring money target")||
           !Expect(mentor,spawn,{&student,&mentor},"both players see money target")) return false;}
    listener.SeedHandshake(3); Bytes attack{1}; AppendNumber(attack,monster.id); std::array<Drop,2> drops{};
    if(!CheckStep(student.Send(15,attack),"kill mentoring money target")||
       !SettleLoot(student,mentor,monster.id,INVALID_SOCKET,drops,200)||
       !PickupLoot(student,mentor,INVALID_SOCKET,drops,&result,100)) return false;
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+3200,attackStart+1100)) return false;
    auto reward=Id(result.moneyB); AppendNumber(reward,105); reward.push_back(41);
    if(!Expect(mentor,Frame(9,reward),{&student,&mentor},"mentoring capped reward merges into mentor wallet")||
       !Quiet(student,{&student,&mentor})||!Quiet(mentor,{&student,&mentor})||!connected(result)||
       !party_loot_live::Logout(mentor,auth,&student)||!party_loot_live::Logout(student,auth)||!beforeReload()) return false;
    MonsterViewer coldStudent{"PartyLootA","plootaccta",8211,9130,true,3,60140};
    coldStudent.x=student.x; coldStudent.y=student.y; coldStudent.z=0;
    if(!party_loot_live::Load(port,auth,coldStudent,true,result,100)||!party_loot_live::Logout(coldStudent,auth)) return false;
    MonsterViewer cold{"PartyLootB","plootacctb",8212,9131,false,3}; cold.x=mentor.x; cold.y=mentor.y; cold.z=0;
    if(!party_loot_live::Load(port,auth,cold,true,result,105)||!party_loot_live::Enter(cold,nullptr)||
       !cold.Send(85,Bytes{4})) return false;
    // Original 0x466727..0x4667B1 walks every relation, including the
    // newly persisted type0 accumulated-reward row, before the student row.
    Bytes roster{1,2,0}; AppendNumber(roster,5); AppendText(roster,""); roster.insert(roster.end(),{0,0,0});
    roster.push_back(4); AppendNumber(roster,student.pid); AppendText(roster,student.name);
    roster.insert(roster.end(),{0,0,3});
    const auto actual=cold.Read();const auto expected=Frame(100,roster);
    if(actual!=expected){std::fprintf(stderr,"Mentoring cold roster actual:");for(const auto n:actual)std::fprintf(stderr,"%02X",n);
        std::fprintf(stderr," expected:");for(const auto n:expected)std::fprintf(stderr,"%02X",n);std::fputc('\n',stderr);}
    return CheckStep(actual==expected,"cold mentor relationship roster retains student level")&&
        party_loot_live::Logout(cold,auth)&&CheckStep(listener.WorldPopulation()==0,"mentoring settlement cold reload retired");
}
