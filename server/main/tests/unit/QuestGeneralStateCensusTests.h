#pragma once

bool DriveScriptedQuestStateCensus(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener&,
                                   mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake)
{
    using namespace quest_general_state_session;
    struct ResetBias{~ResetBias(){fixtureCensusClockBias.store(0);}}resetBias;
    fixtureCensusClockBias.store(500);
    MonsterViewer owner{"QStateFixture","qstateacct",8135,9054,false,2};owner.x=2048;owner.y=2048;
    ScriptedWorldScene empty;empty.includeServiceActors=false;
    const auto census=[](std::uint32_t count){Bytes b;for(auto n:{count,0u,0u,count,count,count,0u})AppendNumber(b,n);return Frame(74,b);};
    const auto now=ReadFixtureChatTick();
    if(!LoadScriptedWorldViewer(port,auth,database,owner,arenaArmedStats)||!EnterScriptedWorldViewer(database,owner,empty)||
       !owner.Send(15,Bytes{1,0,0,0,0})||!GroundViewerQuiet(owner)||!Set(owner,14,16,74917)||!Set(owner,1,48,74900,nullptr,true)||
       !AdvanceFixtureTimers(waitLoop,wake,1000,now)||
       !CheckStep(TransformClientFrame(ReadFrame(owner.client.value),owner.row,false)==Frame(30,{})&&ReadFrame(database)==census(1),
                  "normal quest mask48 feeds exact class/total/FishTrap/shop census columns")||
       !LogoutScriptedWorldViewer(auth,database,owner,arenaArmedStats))return false;
    fixtureCensusClockBias.store(3600000);
    if(!AdvanceFixtureTimers(waitLoop,wake,1500,now)||
       !CheckStep(ReadFrame(database)==census(1)&&SocketsQuiet(database),"retired owning-registry profile retains mask48 before its one-second sweep")||
       !AdvanceFixtureTimers(waitLoop,wake,2000,now)||!SocketsQuiet(database))return false;
    fixtureCensusClockBias.store(7200000);
    return AdvanceFixtureTimers(waitLoop,wake,3000,now)&&
        CheckStep(ReadFrame(database)==census(0)&&SocketsQuiet(database),"ordinary sweep removes retired state owner before later census without FishTrap reward");
}
