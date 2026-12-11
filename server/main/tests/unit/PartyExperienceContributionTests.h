#pragma once

namespace party_exp_contribution {
using namespace party_exp_session;
using party_exp_edge::Outcome;
Bytes Result(const MonsterViewer& v,std::uint32_t monster,unsigned loss){auto b=Id(v.worldId);AppendNumber(b,monster);AppendNumber(b,loss,2);b.insert(b.end(),{0,0,1});return Frame(62,b);}
bool FirstHit(MonsterViewer& a,MonsterViewer& b,MonsterViewer* c,std::uint32_t monster,SOCKET db,mainsvrt::CClientListener& listener,bool grouped){
    std::initializer_list<const MonsterViewer*> pair{&a,&b},none{};const auto& members=grouped?pair:none;
    listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,monster);
    return CheckStep(a.Send(15,attack),"record ordinary first121 HP before party settlement")&&Expect(a,upper_fixture::Rage(12),members,"first actual damage grants only Rage12")&&
        Expect(a,Result(a,monster,121),members,"first ordinary hit has no kill or EXP")&&Expect(b,Result(a,monster,121),members,"second participant sees actual first hit")&&
        (!c||Expect(*c,Result(a,monster,121),{},"solo third sees exact first hit"))&&CheckStep(SocketsQuiet(db),"first nonlethal monster hit has no Data property/item write");
}
bool Run(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake){
    for(unsigned profile=0;profile<2;++profile){
        std::fprintf(stderr,"TEST party EXP contribution profile=%u\n",profile);
        MonsterViewer a{"PartyExpA","pexpaccta",8161,9080,true,2,swordIndex};a.x=leaderX;a.y=y;a.z=0;
        MonsterViewer b{"PartyExpB","pexpacctb",8162,9081,profile==0,2,swordIndex};b.x=memberX;b.y=y;b.z=0;
        MonsterViewer c{"PartyExpC","pexpacctc",8163,9082,true,2,swordIndex};c.x=25664;c.y=y;c.z=0;
        if(!Enter(port,auth,db,a,{})||!Enter(port,auth,db,b,{&a})||
           (profile&&(!Enter(port,auth,db,c,{&a,&b},5582)||!Pair(a,b))))return false;
        const auto origin=fixtureWaitClock.Read();const DWORD tick=monsterExperienceStartTick+profile*1000000;
        if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,tick)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,tick+1000))return false;
        ArenaMonster target{monsterIndex,monsterX,y,242};const auto spawn=Read(a,profile?std::initializer_list<const MonsterViewer*>{&a,&b}:std::initializer_list<const MonsterViewer*>{});
        if(!CheckStep(CheckArenaMonsterCreate(spawn,target),"bind authored ordinary HP242 contribution target")||
           !Expect(b,spawn,profile?std::initializer_list<const MonsterViewer*>{&a,&b}:std::initializer_list<const MonsterViewer*>{},"second contributor sees full HP242")||
           (profile&&!Expect(c,spawn,{},"solo third sees full HP242"))||!FirstHit(a,b,profile?&c:nullptr,target.id,db,listener,profile!=0))return false;
        if(!profile){
            if(!Pair(a,b))return false;
            listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,target.id);const Outcome out{3,3,5,1,true,27,12};
            if(!CheckStep(b.Send(15,attack),"new member's independent first swing kills after joining")||
               !party_exp_edge::Settle(b,a,target.id,db,out,out,true,true,121,12))return false;
            a.level=b.level=3;
            if(!party_exp_edge::Retire(b,&a,auth,db,out,true)||!party_exp_edge::Retire(a,nullptr,auth,db,out,false))return false;
        }else{
            listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,target.id);
            auto kill=Id(target.id);kill.push_back(0);
            if(!CheckStep(c.Send(15,attack),"solo third's independent swing kills mixed party ledger")||!Expect(c,upper_fixture::Rage(12),{},"solo actual damage Rage12")||!Expect(c,Frame(64,kill),{},"only solo killer gets private64"))return false;
            const Outcome co{3,1,5,1,true,25,12},ao{2,13,0,0,true,13,12},bo{2,13,0,0,true,13,0};
            for(auto* viewer:{&a,&b,&c}){
                auto expected=viewer==&c?party_exp_edge::Owner(c,co,false):party_exp_edge::Other(c,co,false);
                if(viewer!=&c)expected.push_back(Experience(13,13));
                auto death=Id(target.id);death.push_back(9);expected.push_back(Frame(61,death));expected.push_back(Result(c,target.id,121));
                for(const auto& frame:expected)if(!Expect(*viewer,frame,viewer==&c?std::initializer_list<const MonsterViewer*>{}:std::initializer_list<const MonsterViewer*>{&a,&b},"solo award precedes exact current-party group fields"))return false;
            }
            if(!CheckStep(ReadFrame(db)==Save(c,3,1,167,165,5,1,true,12)&&SocketsQuiet(db),"only solo promotion writes before normal mixed retirement"))return false;
            if(!Quiet(c,{})||!CheckStep(shutdown(c.client.value,SD_SEND)==0&&ReadFrame(db)==Save(c,3,1,167,165,5,1,false,12),"mixed solo exact retirement save")||
               !Expect(a,Removed(c),{&a,&b},"party leader sees solo retirement")||!Expect(b,Removed(c),{&a,&b},"party member sees solo retirement")||
               !CheckAuthLogout(auth,c.sessionId,"release mixed solo contributor",c.uid)||!SocketEnded(c.client.value))return false;
            if(!party_exp_edge::Retire(b,&a,auth,db,bo,true)||!party_exp_edge::Retire(a,nullptr,auth,db,ao,false))return false;
        }
        if(!CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"finish actual contribution coalescing and all owner lifecycles"))return false;
    }
    return true;
}
} // namespace party_exp_contribution
