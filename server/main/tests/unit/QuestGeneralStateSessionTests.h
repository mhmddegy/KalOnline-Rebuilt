#pragma once

namespace quest_general_state_session {
Bytes Request(std::uint16_t choice) { Bytes b; AppendNumber(b, (15025u << 16) | choice); return b; }
Bytes State(const MonsterViewer& owner, std::uint32_t state)
{
    Bytes b; AppendNumber(b, owner.worldId); AppendNumber(b, state); return Frame(46, b);
}
bool Set(MonsterViewer& owner, std::uint16_t choice, std::uint32_t state, std::uint32_t page,
         const MonsterViewer* other = nullptr, bool fish = false)
{
    return CheckStep(owner.Send(51, Request(choice)), "set/clear through normal ordered C2S51") &&
        (!fish || CheckStep(owner.Read() == Frame(67, Bytes{44}), "start/reset FishTrap before its state notice")) &&
        [&]{ const auto actual=owner.Read(); if(actual!=State(owner,state)){std::fprintf(stderr,"State choice%u expected%u:",choice,state);for(auto b:actual)std::fprintf(stderr,"%02X",b);std::fputc('\n',stderr);}return CheckStep(actual == State(owner,state) && (!other || other->Read() == State(owner,state)),
                  "broadcast exact resulting general state to owner and nearby observer even on repeat"); }() && QuestPage(owner,page);
}
bool Page(MonsterViewer& owner, std::uint16_t choice, std::uint32_t page)
{
    return owner.Send(51, Request(choice)) && QuestPage(owner,page);
}
bool ModelBoundaries()
{
    using namespace mainsvrt;
    for(const auto pair:std::array<std::pair<unsigned,unsigned>,10>{{{1,241},{5,241},{6,444},{15,444},{16,240},{40,240},{41,239},{360,239},{361,237},{1000,237}}})
        if(!CheckStep(FishTrapPrototype(pair.first)==pair.second,"preserve all inclusive FishTrap prototype thresholds"))return false;
    CharacterProfile p; p.properties.currentHp=149;
    if(!CheckStep(p.CanAttack() && FishTrapInterval(0)==600000 && FishTrapInterval(1)==300000 &&
        FishTrapInterval(8)==300000 && FishTrapInterval(9)==300000 && FishTrapInterval(2)==600000,
        "keep extended magic group1/8 distinct from unrelated magic flags"))return false;
    for(const auto flag:std::array<std::uint32_t,3>{{1,2,32}}){p.generalState=flag;if(p.CanAttack())return false;}
    p.generalState=16;p.deleting=true;if(p.CanAttack())return false;p.deleting=false;if(!p.CanAttack())return false;p.magicState=0x80000;if(p.CanAttack())return false;
    const auto packed=PackQuestGeneralState(4,65537);
    return CheckStep(QuestGeneralStateMask(packed)==32 && QuestGeneralStateEnabled(packed) &&
        !QuestGeneralStateEnabled(PackQuestGeneralState(5,65536)) &&
        QuestGeneralStateMask(PackQuestGeneralState(-1,1))==0x80000000u,
        "pack whole authored DWORDs before WORD/BYTE narrowing and x86 masked shift");
}
}

bool DriveScriptedQuestGeneralState(std::uint16_t port, SOCKET auth, SOCKET database,
                                    mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake)
{
    using namespace quest_general_state_session;
    if(!ModelBoundaries())return false;
    fixtureWaitClock.Pause();
    MonsterViewer owner{"QStateFixture","qstateacct",8135,9054,false,2};owner.x=2048;owner.y=2048;
    MonsterViewer other{"QStateOther","qstateother",8136,9055,false,2};other.x=2080;other.y=2048;
    ScriptedWorldScene empty;empty.includeServiceActors=false;
    auto beside=empty;beside.incumbent=&owner;
    if(!LoadScriptedWorldViewer(port,auth,database,owner,arenaArmedStats)||
       !CheckStep(owner.Send(51,Request(1)),"ignore general state quest before entry")||
       !EnterScriptedWorldViewer(database,owner,empty)||
       !LoadScriptedWorldViewer(port,auth,database,other,arenaArmedStats)||!EnterScriptedWorldViewer(database,other,beside))return false;
    // The request dispatcher clears protection before target/weapon/state eligibility.
    if(!owner.Send(15,Bytes{1,0,0,0,0})||!GroundViewerQuiet(owner)||
       !Set(owner,1,32,74900,&other,true)||!Set(owner,1,32,74900,&other,true)||!Page(owner,3,74902))return false;
    Bytes correction;AppendNumber(correction,owner.worldId);AppendNumber(correction,owner.x);AppendNumber(correction,owner.y);
    AppendNumber(correction,owner.z);AppendNumber(correction,1,2);
    if(!CheckStep(owner.Send(20,Bytes{1,0,0})&&owner.Read()==Frame(33,correction)&&GroundViewerQuiet(other),
                  "FishTrap corrects movement without moving/echoing or clearing any additional bits")||
       !Set(owner,2,0,74901,&other)||!Set(owner,2,0,74901,&other)||!Page(owner,13,74915)||
       !Set(owner,6,32,74907,&other,true)||!Set(owner,7,0,74908,&other)||
       !Set(owner,8,0x80000000u,74909,&other)||!Page(owner,9,74910)||!Set(owner,10,0,74912,&other)||
       !Set(owner,4,256,74904,&other))return false;
    Bytes special;AppendNumber(special,0x17710003);
    if(!CheckStep(owner.Send(51,special)&&owner.Read()==Frame(95,Bytes{9}),"direct flag100 special key bypasses registry")||
       !Set(owner,5,0,74905,&other)||!CheckStep(owner.Send(51,special),"clear restores registry interpretation")||!QuestPage(owner,74906)||
       !Set(owner,11,4096,74913,&other)||!owner.Send(20,Bytes{1,0,0})||!GroundViewerQuiet(owner)||!GroundViewerQuiet(other)||
       !Set(owner,12,0,74914,&other))return false;
    // A new scene entrant receives complete current bits, rather than only subsequent46 notices.
    if(!Set(owner,14,16,74917,&other)||!Set(owner,1,48,74900,&other,true))return false;
    if(!LogoutScriptedWorldViewer(auth,database,other,arenaArmedStats,&owner))return false;
    MonsterViewer entrant{"QStateNew","qstatenew",8137,9056,false,2};entrant.x=2112;entrant.y=2048;
    auto newly=empty;newly.incumbent=&owner;newly.incumbentState=48;
    if(!LoadScriptedWorldViewer(port,auth,database,entrant,arenaArmedStats)||
       !EnterScriptedWorldViewer(database,entrant,newly))return false;
    if(!LogoutScriptedWorldViewer(auth,database,entrant,arenaArmedStats,&owner)||
       !Set(owner,2,16,74901)||!Set(owner,15,0,74918))return false;
    // Native clock visits exercise a real600-second timer through normal entry without a production delay hook.
    auto now=ReadFixtureChatTick();
    auto timer=fixtureWaitClock.Read();
    if(!Set(owner,1,32,74900,nullptr,true)||
       !AdvanceFixtureTimers(waitLoop,wake,timer+1100,now+599999)||!GroundViewerQuiet(owner)||!SocketsQuiet(database))return false;
    listener.SeedHandshake(13);mainsvrt::CServerRandom expected;expected.Seed(13);
    const auto index=mainsvrt::FishTrapPrototype(1+expected.Next()%1000);
    std::uint32_t iid=0;
    if(!AdvanceFixtureTimers(waitLoop,wake,timer+2202,now+600000)||
       !ReadNewMerchantItem(owner,database,index,1,2,iid)||!CheckStep(owner.Read()==Frame(67,Bytes{44}),"reward precedes recurring reset notice")||
       !Page(owner,3,74902))return false;
    now+=600000;timer=fixtureWaitClock.Read();listener.SeedHandshake(13);
    if(!AdvanceFixtureTimers(waitLoop,wake,timer+1100,now+600000)||
       !ReadMerchantQuantity(owner,database,iid,index,2,1,2)||owner.Read()!=Frame(67,Bytes{44})||
       !Set(owner,2,0,74901)||!AdvanceFixtureTimers(waitLoop,wake,timer+2202,now+1200000)||
       !GroundViewerQuiet(owner)||!SocketsQuiet(database))return false;
    // Raw unsigned deadline comparison deliberately preserves the original wrap behavior.
    fixtureChatTick.store(0xffffff00u);timer=fixtureWaitClock.Read();
    if(!Set(owner,1,32,74900,nullptr,true))return false;
    listener.SeedHandshake(13);
    if(!AdvanceFixtureTimers(waitLoop,wake,timer+1100,0xffffff01u)||
       !ReadMerchantQuantity(owner,database,iid,index,3,1,2)||owner.Read()!=Frame(67,Bytes{44}))return false;
    listener.SeedHandshake(13);
    if(!AdvanceFixtureTimers(waitLoop,wake,timer+2202,0xffffff02u)||
       !ReadMerchantQuantity(owner,database,iid,index,4,1,2)||owner.Read()!=Frame(67,Bytes{44})||
       !Set(owner,2,0,74901)||!LogoutScriptedWorldViewer(auth,database,owner,arenaArmedStats))return false;
    MonsterViewer full{"QStateFixture","qstateacct",8135,9054,false,2};full.x=2048;full.y=2048;
    WorldFixtureLoad fullLoad;
    for(unsigned slot=0;slot<60;++slot)AppendWorldFixtureGeneral(fullLoad,20000+slot,60020,1);
    fixtureChatTick.store(10000);
    if(!LoadScriptedWorldViewer(port,auth,database,full,arenaArmedStats,fullLoad)||!EnterScriptedWorldViewer(database,full,empty)||
       !full.Send(15,Bytes{1,0,0,0,0})||!GroundViewerQuiet(full)||!Set(full,1,32,74900,nullptr,true))return false;
    listener.SeedHandshake(13);timer=fixtureWaitClock.Read();
    std::uint32_t capacityReward=0;
    return AdvanceFixtureTimers(waitLoop,wake,timer+1100,610000)&&ReadNewMerchantItem(full,database,index,1,2,capacityReward)&&
        CheckStep(full.Read()==Frame(67,Bytes{44}),"reason2 inserts slot61 before resetting its recurring timer")&&
        Set(full,2,0,74901)&&LogoutScriptedWorldViewer(auth,database,full,arenaArmedStats);
}

bool DriveScriptedQuestStateNoItems(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener&,
                                   mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake)
{
    using namespace quest_general_state_session;
    MonsterViewer owner{"QStateFixture","qstateacct",8135,9054,false,2};owner.x=2048;owner.y=2048;
    ScriptedWorldScene empty;empty.includeServiceActors=false;
    fixtureWaitClock.Pause();const auto now=ReadFixtureChatTick();const auto timer=fixtureWaitClock.Read();
    return LoadScriptedWorldViewer(port,auth,database,owner,arenaArmedStats)&&EnterScriptedWorldViewer(database,owner,empty)&&
        owner.Send(15,Bytes{1,0,0,0,0})&&GroundViewerQuiet(owner)&&Set(owner,1,32,74900,nullptr,true)&&
        AdvanceFixtureTimers(waitLoop,wake,timer+1100,now+600000)&&
        CheckStep(owner.Read()==Frame(67,Bytes{44})&&SocketsQuiet(database),"missing factory prototype still resets timer with67 and no item/Data")&&
        Page(owner,3,74902)&&Set(owner,2,0,74901)&&LogoutScriptedWorldViewer(auth,database,owner,arenaArmedStats);
}
