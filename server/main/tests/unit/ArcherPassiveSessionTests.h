#pragma once

namespace archer_passive_session {
constexpr std::uint32_t uid=9170,pid=8251,iid=6300,x=65600,y=7168,monsterX=65568;
constexpr std::uint16_t bowIndex=60250,monsterIndex=60251;
Bytes Id(std::uint32_t value){Bytes b;AppendNumber(b,value);return b;}
Bytes Property(std::uint8_t code,unsigned value){Bytes b{code};AppendNumber(b,value,2);return Frame(69,b);}
unsigned Hp(unsigned level){return 52*level/3+115;}
unsigned Mp(unsigned level){return 8*level+141;}
int Minimum(unsigned level,int rank){return 19+7*static_cast<int>(level)/10+1+100+(rank<0?0:rank/2);}
int Maximum(unsigned level,int rank){return 31+static_cast<int>(level)+87+(rank<0?0:rank);}
WorldFixtureLoad Inventory(int rank,const Bytes& raw,std::uint8_t specialty=1){
    WorldFixtureLoad f;f.skills=raw;f.specialty=specialty;
    AppendWorldFixtureSword(f,iid,bowIndex,FixtureWear::Equipped);
    f.databaseRows[17]=99;f.databaseRows[18]=197;f.clientRows[17]=99;f.clientRows[18]=197;
    f.verifyEquipment=true;f.defense=0;f.dodge=1;f.absorption=0;
    if(rank>=0){f.activationNotices.push_back(Property(12,33+rank));f.activationNotices.push_back(Property(11,21+rank/2));}
    Bytes physical{27};AppendNumber(physical,Minimum(2,rank),2);AppendNumber(physical,Maximum(2,rank),2);
    f.activationNotices.push_back(Property(9,1016));f.activationNotices.push_back(Frame(69,physical));f.activationNotices.push_back(Property(17,1000));return f;
}
bool Enter(MonsterViewer& owner,SOCKET db){
    const auto appearance=owner.WorldAppearance();
    auto lookup=Id(owner.worldId);AppendNumber(lookup,owner.pid);
    if(!CheckStep(owner.Send(11,Bytes{1,0,0,0,0}),"enter class2 passive actor")||
       !CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,owner.x,&appearance,bowIndex,0,owner.y)||
       !CheckStep(owner.Read()==Frame(28,Bytes{0}),"class2 passive entered acknowledgment"))return false;
    lookup=Id(owner.worldId);AppendNumber(lookup,owner.pid);
    return CheckStep(ReadFrame(db)==Frame(70,lookup),"class2 passive real entered destination lookup");
}
bool Quiet(MonsterViewer& owner,SOCKET db){return CheckStep(owner.Send(27,{})&&owner.Read()==Frame(93,Bytes{1})&&SocketsQuiet(db),"class2 passive denied/no-op requests have no extra client or Data effect");}
bool Progress(MonsterViewer& owner,SOCKET db,bool upgrade){
    const std::uint8_t rank=upgrade?2:1;const unsigned su=upgrade?1:2;
    auto data=Id(pid);data.push_back(2);if(upgrade)data.push_back(2);AppendNumber(data,su,2);
    return CheckStep(owner.Send(upgrade?42:41,Bytes{2})&&owner.Read()==Property(12,120+rank)&&owner.Read()==Property(11,121+rank/2)&&
       owner.Read()==Property(24,su)&&owner.Read()==Frame(81,Bytes{2,rank})&&ReadFrame(db)==Frame(upgrade?10:9,data),"normal archer passive max/min before paid SU/skill and exact DB9/10");
}
Bytes Save(const MonsterViewer& owner,unsigned su,unsigned rage,unsigned specialty=1){
    auto b=Id(owner.pid);b.insert(b.end(),{owner.level,static_cast<std::uint8_t>(specialty),0,0});b.insert(b.end(),8,0);b.insert(b.end(),{0,60,1,1,1,5});
    for(auto v:{Hp(owner.level),Mp(owner.level),0u,su})AppendNumber(b,v,2);b.insert(b.end(),{0,0});AppendNumber(b,owner.x);AppendNumber(b,owner.y);AppendNumber(b,0);AppendNumber(b,rage);b.push_back(0);return Frame(2,b);
}
bool Logout(MonsterViewer& owner,SOCKET auth,SOCKET db,unsigned su,unsigned rage,unsigned specialty=1){
    return CheckStep(shutdown(owner.client.value,SD_SEND)==0&&ReadFrame(db)==Save(owner,su,rage,specialty),"class2 passive complete ordinary property save")&&
        CheckAuthLogout(auth,owner.sessionId,"release archer passive account",owner.uid)&&CheckStep(SocketEnded(owner.client.value),"finish archer passive transport");
}
bool Attack(MonsterViewer& owner,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake){
    const auto origin=fixtureWaitClock.Read();
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,monsterExperienceStartTick)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,monsterExperienceStartTick+1000))return false;
    ArenaMonster monster{monsterIndex,monsterX,y,150};
    if(!CheckStep(CheckArenaMonsterCreate(owner.Read(),monster),"full ordinary LV2 HP150 archer passive target"))return false;
    Bytes request{1};AppendNumber(request,monster.id);listener.SeedHandshake(3);
    auto result=Id(owner.worldId);AppendNumber(result,monster.id);result.insert(result.end(),{122,0,0,0,1});
    return CheckStep(owner.Send(15,request)&&owner.Read()==Frame(69,Bytes{35,12,0,0,0})&&owner.Read()==Frame(62,result),"real bow attack consumes rank2 fixed122 and actual-loss Rage12");
}
bool Load(std::uint16_t port,SOCKET auth,SOCKET db,MonsterViewer& owner,int rank,const Bytes& raw,unsigned su=3,unsigned specialty=1){
    WorldFixtureStats stats{149,157,60,5};stats.skillPoints=static_cast<std::uint16_t>(su);stats.specialty=static_cast<std::uint8_t>(specialty);
    const auto fixture=Inventory(rank,raw,static_cast<std::uint8_t>(specialty));FixtureActivationVitals vitals;
    return LoadScriptedWorldViewer(port,auth,db,owner,stats,fixture,{},&vitals)&&CheckStep(vitals.hp==149&&vitals.maxHp==149&&vitals.mp==157&&vitals.maxMp==157,"class2 passive full HP/MP unchanged")&&Enter(owner,db);
}
} // namespace archer_passive_session

bool DriveScriptedArcherPassive(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,bool loaded,bool guards){
    using namespace archer_passive_session;
    if(loaded){
        for(const auto rank:{0,255,2}){
            MonsterViewer owner{"APassiveFixture","apassacct",pid,uid,true,2,bowIndex};owner.characterClass=2;owner.x=x;owner.y=y;owner.z=0;
            const auto rows=rank==2?Bytes{3,2,4,3,1,2,2}:Bytes{1,2,static_cast<std::uint8_t>(rank)};
            if(!Load(port,auth,db,owner,rank,rows)||!Quiet(owner,db))return false;
            if(rank==2&&!Attack(owner,listener,waitLoop,wake))return false;
            if(!Logout(owner,auth,db,3,rank==2?12:0))return false;
        }
        return true;
    }
    if(guards){
        for(unsigned mode=0;mode<3;++mode){
            MonsterViewer owner{"APassiveFixture","apassacct",pid,uid,true,2,bowIndex};owner.characterClass=2;owner.x=x;owner.y=y;owner.z=0;
            const unsigned su=mode==0?0:3,specialty=mode==1?0:1;const Bytes prerequisite=mode==2?Bytes{1,3,1}:Bytes{1,3,2};
            if(!Load(port,auth,db,owner,-1,prerequisite,su,specialty)||!CheckStep(owner.Send(41,Bytes{2})&&owner.Send(42,Bytes{2}),"probe archer SU/specialty/prerequisite controls")||
               !Quiet(owner,db)||!Logout(owner,auth,db,su,0,specialty))return false;
        }
        return true;
    }
    MonsterViewer owner{"APassiveFixture","apassacct",pid,uid,true,2,bowIndex};owner.characterClass=2;owner.x=x;owner.y=y;owner.z=0;
    if(!Load(port,auth,db,owner,-1,Bytes{0})||!CheckStep(owner.Send(42,Bytes{2}),"upgrade missing archer slot is quiet")||!Quiet(owner,db)||!Progress(owner,db,false)||!Progress(owner,db,true)||
       !CheckStep(owner.Send(41,Bytes{2})&&owner.Send(42,Bytes{2}),"duplicate learn and LV2 rank3 denial")||!Quiet(owner,db))return false;
    Bytes prepare{2};AppendNumber(prepare,0x12345678);Bytes execute{2,1};AppendNumber(execute,0);
    return CheckStep(owner.Send(43,prepare)&&owner.Send(16,execute),"passive cannot fabricate an active preparation or cast")&&Quiet(owner,db)&&Attack(owner,listener,waitLoop,wake)&&
        CheckStep(SocketsQuiet(db),"nonlethal passive bow attack adds no Data/MP/item mutation")&&Logout(owner,auth,db,1,12);
}
