#pragma once

bool DriveScriptedQuestStateCombat(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener,
                                   mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake)
{
    using namespace quest_general_state_session;
    MonsterViewer owner{"QStateFixture","qstateacct",8135,9054,true,25,60050};owner.x=1032;owner.y=1024;
    const WorldFixtureStats initial{548,341,60,5,3,0,0,1};
    const auto load=upper_fixture::Load(5464,60050,Bytes{1,3,5});
    ScriptedWorldScene empty;empty.includeServiceActors=false;
    if(!LoadScriptedWorldViewer(port,auth,database,owner,initial,load)||!EnterScriptedWorldViewer(database,owner,empty)||
       !AdvanceFixtureTimers(waitLoop,wake,1000,monsterFixtureStartTick))return false;
    ArenaMonster target{60051,1024,1024,549};const auto spawn=owner.Read();
    if(!CheckStep(CheckArenaMonsterCreate(spawn,target),"generate an otherwise eligible neutral state combat target"))return false;
    Bytes normal{1};AppendNumber(normal,target.id);
    auto tick=(std::max)(ReadFixtureChatTick()+1000u,monsterExperienceStartTick);
    fixtureChatTick.store(tick);
    if(!owner.Send(15,Bytes{1,0,0,0,0})||!upper_fixture::Quiet(owner,database)||!Set(owner,1,32,74900,nullptr,true)||!owner.Send(15,normal)||!owner.Send(16,upper_fixture::Request(target.id,3))||
       !upper_fixture::Quiet(owner,database)||!Set(owner,2,0,74901))return false;
    listener.SeedHandshake(13);
    if(!CheckStep(owner.Send(15,normal)&&owner.Read()==upper_fixture::Rage(12)&&
        owner.Read()==ArenaAttackResult(owner.worldId,target.id,121),"clearing FishTrap resumes the exact normal121 loss and Rage12"))return false;
    if(!Set(owner,1,32,74900,nullptr,true)||!owner.Send(15,normal)||!owner.Send(16,upper_fixture::Request(target.id,3))||
       !upper_fixture::Quiet(owner,database)||!Set(owner,2,0,74901)||
       !upper_fixture::Cast(owner,listener,tick+1000,target.id,161,326,28,nullptr,5,3))return false;
    auto saved=initial;saved.mp=326;saved.rage=28;
    return upper_fixture::Quiet(owner,database)&&LogoutScriptedWorldViewer(auth,database,owner,saved);
}
