//Included after the ordinary scene, equipment, arena and injected-clock helpers.
namespace mage_fixture {

Bytes Request(unsigned target) {return upper_fixture::Request(target,2);}
Bytes Result(unsigned actor,unsigned target,unsigned loss,unsigned rank=2) {return upper_fixture::Result(actor,target,loss,rank,2);}
Bytes Magic(unsigned minimum,unsigned maximum)
{
    Bytes body{28};AppendNumber(body,minimum,2);AppendNumber(body,maximum,2);return Frame(69,body);
}
WorldFixtureStats Stats(unsigned mp=213,unsigned su=3,unsigned exp=0,unsigned rage=0)
{
    WorldFixtureStats value{271,static_cast<std::uint16_t>(mp),1,5,0,exp,1,static_cast<std::uint16_t>(su),rage};
    value.intelligence=60;return value;
}
WorldFixtureLoad Load(const Bytes& skills)
{
    WorldFixtureLoad load;AppendWorldFixtureSword(load,5590,60085,FixtureWear::Equipped);
    load.skills=skills;load.verifyEquipment=true;
    load.activationNotices={Magic(100,100),RecoveryNotice(17,1000)};
    load.defense=0;load.dodge=1;load.absorption=0;return load;
}
bool Quiet(MonsterViewer& owner,SOCKET database) {return upper_fixture::Quiet(owner,database);}
bool Progress(MonsterViewer& owner,SOCKET database,bool upgrade,unsigned index,unsigned rank,unsigned points)
{
    Bytes body;AppendNumber(body,owner.pid);body.push_back(static_cast<std::uint8_t>(index));
    if(upgrade)body.push_back(static_cast<std::uint8_t>(rank));AppendNumber(body,points,2);
    return CheckStep(owner.Send(upgrade?42:41,{static_cast<std::uint8_t>(index)}) &&
        owner.Read()==RecoveryNotice(24,static_cast<std::uint16_t>(points)) &&
        owner.Read()==Frame(81,Bytes{static_cast<std::uint8_t>(index),static_cast<std::uint8_t>(rank)}) &&
        ReadFrame(database)==Frame(upgrade?10:9,body),"learn or replace the mage rank before one-way progression persistence");
}
bool Prepare(MonsterViewer& owner,unsigned target,MonsterViewer* observer=nullptr)
{
    Bytes body{2};AppendNumber(body,target);
    Bytes notice;AppendNumber(notice,owner.worldId);notice.insert(notice.end(),{5,2});AppendNumber(notice,target);
    const auto frame=Frame(61,notice);
    return CheckStep(owner.Send(43,body)&&owner.Read()==frame&&(!observer||observer->Read()==frame),
        "broadcast exact learned Fire preparation without MP or timer debit");
}
bool Cast(MonsterViewer& owner,mainsvrt::CClientListener& listener,DWORD now,unsigned target,unsigned loss,
          unsigned mp,unsigned rage,MonsterViewer* observer=nullptr,bool lethal=false)
{
    fixtureChatTick.store(now);listener.SeedHandshake(3);
    if(!CheckStep(owner.Send(16,Request(target))&&owner.Read()==upper_fixture::Rage(rage),
        "apply magic actual loss and private Rage before MP/result"))return false;
    if(lethal && !CheckStep(owner.Read()==upper_fixture::Death(target,true) &&
        owner.Read()==upper_fixture::Experience(15,15) &&owner.Read()==upper_fixture::Death(target,false) &&
        (!observer||observer->Read()==upper_fixture::Death(target,false)),"settle unweighted magic kill and EXP before MP"))return false;
    const auto result=Result(owner.worldId,target,loss);
    return CheckStep(owner.Read()==RecoveryNotice(8,static_cast<std::uint16_t>(mp))&&owner.Read()==result&&
        (!observer||observer->Read()==result),"publish private MP then exact sight skill63 primary/secondary/flags");
}
}

bool DriveMageFire(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,FixtureWorld world)
{
    using namespace mage_fixture;
    const bool timing=world==FixtureWorld::MageFireTiming,resist=world==FixtureWorld::MageFireResist;
    MonsterViewer owner{fixtureCharacterName,"fixtureacct",characterId,accountId,true,9,60085};
    owner.characterClass=1;owner.x=1032;owner.y=1024;
    const auto load=Load(timing?Bytes{3,2,2,14,1,14,4}:Bytes{0});
    if(!LoadScriptedWorldViewer(port,auth,database,owner,Stats(),load) ||
        !CheckStep(owner.Send(41,{2})&&owner.Send(43,{2,0,0,0,0}),"keep mage progression and preparation quiet before entry"))return false;
    ScriptedWorldScene scene;scene.includeServiceActors=false;
    if(!EnterScriptedWorldViewer(database,owner,scene)||!Quiet(owner,database))return false;
    MonsterViewer observer{rosterCharacterName,"fixtureroster",rosterCharacterId,rosterAccountId,false,9};
    observer.x=1040;observer.y=1024;
    scene.incumbent=&owner;scene.incumbentWeapon=60085;
    if(!LoadScriptedWorldViewer(port,auth,database,observer,Stats(),{})||
        !EnterScriptedWorldViewer(database,observer,scene))return false;
    if(!timing && (!CheckStep(owner.Send(43,{2,0,0,0,0})&&owner.Send(16,Request(0x7fffffffu)),
            "ignore unlearned mage execution/preparation")||!Quiet(owner,database)||
        !Progress(owner,database,false,2,1,2)||!Progress(owner,database,true,2,2,1)||
        !CheckStep(owner.Send(41,{2})&&owner.Send(42,{2}),"reject duplicate learn and level9 rank3")||!Quiet(owner,database)))return false;
    if(!AdvanceFixtureTimers(waitLoop,wake,1000,monsterFixtureStartTick))return false;
    ArenaMonster monster{60086,1024,1024,272};const auto create=owner.Read();
    if(!CheckStep(CheckArenaMonsterCreate(create,monster)&&observer.Read()==create,"generate actual level9 mage targetHP272"))return false;
    if(!Prepare(owner,monster.id,&observer)||!SocketsQuiet(database))return false;
    if(!timing) {
        if(!CheckManualEquipmentChange(owner,database,false,5590,60085,{Magic(30,32),RecoveryNotice(17,65535)},&observer)||
            !CheckStep(owner.Send(16,Request(monster.id)),"reject magic without occupied weapon slot"))return false;
        Bytes abort;AppendNumber(abort,owner.worldId);abort.push_back(0);
        if(!CheckStep(owner.Read()==Frame(61,abort)&&observer.Read()==Frame(61,abort),"abort before debit/deadline for missing wand")||
            !CheckManualEquipmentChange(owner,database,true,5590,60085,{Magic(100,100),RecoveryNotice(17,1000)},&observer))return false;
    }
    const auto start=monsterFixtureStartTick;
    if(world==FixtureWorld::MageFireFunds) {
        if(!Cast(owner,listener,start,monster.id,128,13,12,&observer))return false;
        fixtureChatTick.store(start+1900);
        Bytes abort;AppendNumber(abort,owner.worldId);abort.push_back(0);
        if(!CheckStep(owner.Send(16,Request(monster.id))&&owner.Read()==Frame(61,abort)&&observer.Read()==Frame(61,abort),
            "insufficient MP aborts before RNG, damage, MP or deadline mutation")||!Quiet(owner,database)||!Quiet(observer,database))return false;
        return LogoutScriptedWorldViewer(auth,database,owner,Stats(13,1,0,12),&observer)&&
            LogoutScriptedWorldViewer(auth,database,observer,Stats());
    }
    if(timing) {
        if(!Cast(owner,listener,start,monster.id,128,206,12,&observer)||
            !Progress(owner,database,true,14,5,2)||
            !Prepare(owner,monster.id,&observer)||
            !Cast(owner,listener,start+820,monster.id,61,199,18,&observer)||
            !Cast(owner,listener,start+2395,monster.id,83,192,26,&observer,true))return false;
    } else {
        const unsigned loss=resist?102:128;
        if(!Cast(owner,listener,start,monster.id,loss,206,loss/10,&observer)||
            !Cast(owner,listener,start+1900,monster.id,loss,199,2*(loss/10),&observer)||
            !Cast(owner,listener,start+3800,monster.id,272-2*loss,192,2*(loss/10)+(272-2*loss)/10,&observer,true))return false;
    }
    const auto rage=timing||resist?26u:25u;
    return Quiet(owner,database)&&Quiet(observer,database)&&
        LogoutScriptedWorldViewer(auth,database,owner,Stats(192,timing?2:1,15,rage),&observer)&&
        LogoutScriptedWorldViewer(auth,database,observer,Stats());
}
