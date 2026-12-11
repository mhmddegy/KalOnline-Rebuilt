// Included inside the native socket fixture namespace after equipment helpers.
bool CheckPlayerBlockingBoundaries()
{
    using namespace mainsvrt;
    PlayerBlockingInput input{2,0,31,31,1,true,false,false,BlockingAttacker::Monster,0};
    unsigned calls=0;
    const auto roll=[&](unsigned value) { calls=0;return ResolvePlayerBlocking(input,[&] {++calls;return value-1;}); };
    if (!CheckStep(roll(14)&&calls==1&&!roll(15)&&calls==1,"compare inclusive monster block threshold at exactly14")) return false;
    input.attacker=BlockingAttacker::Player;
    if (!CheckStep(roll(11)&&!roll(12),"compare strict knight player threshold at exactly12")) return false;
    input.attacker=BlockingAttacker::Monster;
    input.statistic=0;if (!CheckStep(!roll(1)&&calls==0,"zero block statistic consumes no RNG")) return false;
    input.statistic=100;input.characterClass=1;if (!CheckStep(!roll(1)&&calls==0,"class1 suppresses blocking without RNG")) return false;
    input.characterClass=0;input.shield=false;
    if (!CheckStep(!roll(1)&&calls==0,"learned block requires knight shield or eligible two-hand state")) return false;
    input.twoHanded=true;input.specialty=4;
    if (!CheckStep(!roll(1)&&calls==0,"two-hand ownership also requires occupied skill20 slot")) return false;
    input.skill20Present=true;
    if (!CheckStep(roll(100),"two-hand specialty4 and present skill20 permit blocking")) return false;
    input.statistic=2;input.attackType=1;
    if (!CheckStep(roll(13)&&!roll(14),"type1 two-hand uses signed integer (block+3)/3")) return false;
    input.shield=true;input.twoHanded=false;
    if (!CheckStep(roll(17)&&!roll(18),"type1 shield adds3 without two-hand division")) return false;
    input.statistic=-4;input.twoHanded=true;
    if (!CheckStep(roll(12)&&!roll(13),"negative type1 sum truncates toward zero before category addition")) return false;
    input.statistic=-15;input.attackType=0;
    if (!CheckStep(!roll(1)&&calls==1,"negative nonzero statistic still consumes the eligible roll")) return false;
    input.characterClass=2;input.statistic=2;input.shield=false;input.twoHanded=false;input.skill20Present=false;
    if (!CheckStep(roll(16)&&!roll(17),"class2 uses its independent category bonus without shield gate")) return false;
    input.attacker=BlockingAttacker::Player;
    if (!CheckStep(roll(2)&&!roll(3),"class2 player comparison remains inclusive")) return false;
    input.attacker=BlockingAttacker::Other;
    if (!CheckStep(!roll(1)&&calls==0,"unrecognized attacker kind consumes no RNG")) return false;
    const int gaps[]={-20,-8,-5,0,1,5,20};
    for (int i=0;i<7;++i) if (!CheckStep(MonsterLevelCategory(50+gaps[i],50)==i,"map signed level gaps to all seven PE-derived categories")) return false;
    for(int rank=0;rank<=16;++rank) {
        const int offset=rank<=2?29:rank<=5?31:rank<=8?33:rank<=11?35:37;
        if (!CheckStep(!MeetsKnightBlockingUpgradeLevel(rank+offset,rank)&&
                       MeetsKnightBlockingUpgradeLevel(rank+offset+1,rank)==(rank>=1&&rank<15),
                       "honor strict knight rank-band boundaries and rank15 ceiling")) return false;
    }
    if (!CheckStep(!MeetsArcherBlockingUpgradeLevel(61,1)&&MeetsArcherBlockingUpgradeLevel(62,1)&&
                   !MeetsArcherBlockingUpgradeLevel(67,2)&&MeetsArcherBlockingUpgradeLevel(68,2)&&
                   !MeetsArcherBlockingUpgradeLevel(100,0)&&!MeetsArcherBlockingUpgradeLevel(100,3),
                   "honor archer passive20 rank-specific62/68 upgrade gates")) return false;
    CharacterProfile profile;
    profile.skills={{6,100},{6,2},{8,0},{20,0},{90,255}};
    if (!CheckStep(LearnedBlockingContribution(profile)==2,"last duplicate skill6 rank wins without summing old passive")) return false;
    profile.characterClass=2;
    if (!CheckStep(LearnedBlockingContribution(profile)==7,"present class2 skill8 rank0 contributes7")) return false;
    profile.skills.push_back({8,3});profile.skills.push_back({20,2});
    if (!CheckStep(LearnedBlockingContribution(profile)==12,"independent class2 passives add rank+7 and rank")) return false;
    profile.characterClass=1;
    return CheckStep(LearnedBlockingContribution(profile)==0,"class-qualified skill slots do not invent mage passives");
}

bool DriveLearnedBlocking(std::uint16_t port, SOCKET auth, SOCKET database, mainsvrt::CClientListener& listener, mainsvrt::CIOWaitLoop& waitLoop, HANDLE wake)
{
    constexpr WorldFixtureStats initial{652,389,60,5,0,0,1,3};
    constexpr WorldFixtureStats finalStats{627,389,60,5,0,0,1,2};
    WorldFixtureLoad carried;
    AppendArmorFixture(carried,5450,60038,0,0,0,0);
    AppendWorldFixtureSword(carried,5452,60002,FixtureWear::Equipped);
    carried.verifyEquipment=true;carried.activationNotices={RecoveryNotice(17,1000)};
    carried.defense=0;carried.dodge=1;carried.absorption=0;
    MonsterViewer owner{fixtureCharacterName,"fixtureacct",characterId,accountId,true,31};
    if (!LoadScriptedWorldViewer(port,auth,database,owner,initial,carried)||
        !CheckStep(owner.Send(41,{6})&&owner.Send(42,{6}),"ignore blocking progression before normal entry")||
        !EnterScriptedWorldViewer(database,owner)) return false;
    const auto quiet=[&] {
        return owner.Send(27,{})&&CheckStep(owner.Read()==Frame(93,Bytes{1})&&SocketsQuiet(database),"keep rejected blocking requests quiet");
    };
    const auto advance=[&](bool upgrade,unsigned rank,unsigned points) {
        Bytes update;AppendNumber(update,owner.pid);update.push_back(6);
        if(upgrade)update.push_back(static_cast<std::uint8_t>(rank));
        AppendNumber(update,points,2);
        return CheckStep(owner.Send(upgrade?42:41,{6})&&(!upgrade||owner.Read()==RecoveryNotice(24,static_cast<std::uint16_t>(points)))&&
                         owner.Read()==Frame(81,Bytes{6,static_cast<std::uint8_t>(rank)})&&
                         ReadFrame(database)==Frame(upgrade?10:9,update),"learn and replace blocking rank through C2S41/42 with exact Data writes");
    };
    if(!quiet()||!advance(false,1,3)||!advance(true,2,2)||
       !CheckStep(owner.Send(41,{6})&&owner.Send(42,{6})&&owner.Send(42,{83}),"probe duplicate learn and too-low-level next upgrade")||!quiet()||
       !CheckManualEquipmentChange(owner,database,true,5450,60038,{RecoveryNotice(15,6)}))return false;
    if(!AdvanceFixtureTimers(waitLoop,wake,1000,monsterFixtureStartTick)) return false;
    const auto spawn=owner.Read();const auto monsterId=spawn.size()==46?ReadNumber(spawn,5):0;
    if(!CheckStep(monsterId&&spawn==FixtureMonsterCreate(60001,monsterId,128,653,1),"generate same-level learned blocking attacker"))return false;
    fixtureChatTick.store(monsterFixtureStartTick-1);listener.SeedHandshake(9);
    Bytes provoke{1};AppendNumber(provoke,monsterId);
    Bytes miss;AppendNumber(miss,owner.worldId);AppendNumber(miss,monsterId);miss.insert(miss.end(),5,0);
    if(!CheckStep(owner.Send(15,provoke)&&owner.Read()==Frame(62,miss),"provoke ordinary learned blocking attacker without damaging it"))return false;
    const auto swing=[&](DWORD tick,bool block) {
        listener.SeedHandshake(block?26:3);
        if(!VisitFixtureMonsterAi(waitLoop,wake,tick))return false;
        Bytes payload;AppendNumber(payload,monsterId);AppendNumber(payload,owner.worldId);AppendNumber(payload,block?0:25,2);
        payload.insert(payload.end(),{0,0,static_cast<std::uint8_t>(block?4:1)});
        return CheckStep(owner.Read()==Frame(62,payload)&&SocketsQuiet(database),"emit block flag4 with zero HP debit or uncovered25 damage");
    };
    if(!swing(monsterFixtureStartTick,true)||!CheckManualEquipmentChange(owner,database,false,5450,60038,{RecoveryNotice(15,0)})||
       !swing(monsterFixtureStartTick+900,false)||!CheckManualEquipmentChange(owner,database,true,5450,60038,{RecoveryNotice(15,6)})||
       !swing(monsterFixtureStartTick+1800,true)||!LogoutScriptedWorldViewer(auth,database,owner,finalStats))return false;
    if(!VisitFixtureMonsterAi(waitLoop,wake,monsterFixtureStartTick+1800))return false;
    // Raw duplicate order is retained; only the final effective rank contributes on reactivation.
    WorldFixtureLoad restored;AppendArmorFixture(restored,5450,60038,1);
    AppendWorldFixtureSword(restored,5452,60002,FixtureWear::Equipped);
    restored.skills={2,6,100,6,2};restored.verifyEquipment=true;
    restored.activationNotices={RecoveryNotice(15,6),RecoveryNotice(17,1000)};restored.defense=6;restored.dodge=1;restored.absorption=0;
    MonsterViewer reloaded{fixtureCharacterName,"fixtureacct",characterId,accountId,true,31};
    const auto retained=FixtureMonsterCreate(60001,monsterId,128,653,1,0xe000);
    ScriptedWorldScene scene;scene.nearMonster=&retained;std::array<std::uint16_t,7> slots{};slots[1]=60038;scene.selfArmor=&slots;
    fixtureChatTick.store(monsterFixtureStartTick+1800);
    if(!LoadScriptedWorldViewer(port,auth,database,reloaded,finalStats,restored)||!EnterScriptedWorldViewer(database,reloaded,scene))return false;
    listener.SeedHandshake(9);Bytes request{1};AppendNumber(request,monsterId);
    Bytes secondMiss;AppendNumber(secondMiss,reloaded.worldId);AppendNumber(secondMiss,monsterId);secondMiss.insert(secondMiss.end(),5,0);
    if(!CheckStep(reloaded.Send(15,request)&&reloaded.Read()==Frame(62,secondMiss),"re-provoke the retained attacker after learned-rank reload"))return false;
    listener.SeedHandshake(26);if(!VisitFixtureMonsterAi(waitLoop,wake,monsterFixtureStartTick+2700))return false;
    Bytes block;AppendNumber(block,monsterId);AppendNumber(block,reloaded.worldId);block.insert(block.end(),{0,0,0,0,4});
    const auto restoredBlock=reloaded.Read();
    if(restoredBlock!=Frame(62,block)) { for(auto byte:restoredBlock) std::fprintf(stderr,"%02X",byte); std::fprintf(stderr,"\n"); }
    return CheckStep(restoredBlock==Frame(62,block),"restore learned blocking after normal load")&&
        CheckManualEquipmentChange(reloaded,database,false,5450,60038,{RecoveryNotice(15,0)})&&
        LogoutScriptedWorldViewer(auth,database,reloaded,finalStats);
}
