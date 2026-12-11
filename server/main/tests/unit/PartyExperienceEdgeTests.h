#pragma once

namespace party_exp_edge {
using namespace party_exp_session;
struct Outcome { unsigned level; std::uint64_t experience; unsigned points; unsigned skills; bool selected; unsigned award; unsigned rage=0; };
std::vector<Bytes> Owner(const MonsterViewer& v,const Outcome& out,bool grouped){
    std::vector<Bytes> frames;
    for(unsigned level=v.level+1;level<=out.level;++level){
        const auto hp=MaximumHp(level),mp=MaximumMp(level);
        frames.push_back(Frame(69,Bytes{26,static_cast<std::uint8_t>(level)}));
        Bytes vitals{5};AppendNumber(vitals,hp,2);AppendNumber(vitals,hp,2);frames.push_back(Frame(69,vitals));
        vitals={6};AppendNumber(vitals,mp,2);AppendNumber(vitals,mp,2);frames.push_back(Frame(69,vitals));
        Bytes physical{27};AppendNumber(physical,22+(v.armed?100:0),2);AppendNumber(physical,(level==3?34:35)+(v.armed?88:0),2);frames.push_back(Frame(69,physical));
        auto effect=Id(v.worldId);effect.push_back(3);frames.push_back(Frame(73,effect));
        if(grouped){frames.push_back(MemberHp(v,hp,hp));frames.push_back(MemberLevel(v,level));}
        frames.push_back(RecoveryNotice(23,static_cast<std::uint16_t>(5*(level-v.level))));frames.push_back(RecoveryNotice(24,static_cast<std::uint16_t>(level-v.level)));
    }
    if(out.selected)frames.push_back(Experience(out.experience,out.award));
    return frames;
}
std::vector<Bytes> Other(const MonsterViewer& v,const Outcome& out,bool grouped){
    std::vector<Bytes> frames;
    for(unsigned level=v.level+1;level<=out.level;++level){auto effect=Id(v.worldId);effect.push_back(3);frames.push_back(Frame(73,effect));
        if(grouped){frames.push_back(MemberHp(v,MaximumHp(level),MaximumHp(level)));frames.push_back(MemberLevel(v,level));}}
    return frames;
}
std::vector<Bytes> Expected(const MonsterViewer& viewer,const MonsterViewer& a,const MonsterViewer& b,const Outcome& ao,const Outcome& bo,
                            bool firstA,bool grouped,std::uint32_t monster,unsigned loss=1){
    const auto own=Owner(viewer,viewer.worldId==a.worldId?ao:bo,grouped);
    const auto other=Other(viewer.worldId==a.worldId?b:a,viewer.worldId==a.worldId?bo:ao,grouped);
    const bool ownFirst=firstA==(viewer.worldId==a.worldId);std::vector<Bytes> frames=ownFirst?own:other;
    const auto& last=ownFirst?other:own;frames.insert(frames.end(),last.begin(),last.end());
    auto death=Id(monster);death.push_back(9);frames.push_back(Frame(61,death));
    auto result=Id(a.worldId);AppendNumber(result,monster);AppendNumber(result,loss,2);result.insert(result.end(),{0,0,1});frames.push_back(Frame(62,result));return frames;
}
bool Settle(MonsterViewer& a,MonsterViewer& b,std::uint32_t monster,SOCKET db,const Outcome& ao,const Outcome& bo,bool grouped,bool reverseMembers=false,unsigned loss=1,unsigned rage=0){
    std::initializer_list<const MonsterViewer*> paired{&a,&b},reversed{&b,&a},none{};const auto& members=grouped?(reverseMembers?reversed:paired):none;
    auto kill=Id(monster);kill.push_back(0);
    if(!Expect(a,upper_fixture::Rage(rage),members,"party EXP edge exact cumulative Rage")||!Expect(a,Frame(64,kill),members,"party EXP edge private kill"))return false;
    std::vector<Bytes> af,bf;
    for(auto pair:{std::make_pair(&a,&af),std::make_pair(&b,&bf)})for(unsigned i=0;i<60;++i){auto f=Read(*pair.first,members);if(f.size()<3)return false;pair.second->push_back(f);if(f[2]==62)break;}
    const bool firstA=af==Expected(a,a,b,ao,bo,true,grouped,monster,loss)&&bf==Expected(b,a,b,ao,bo,true,grouped,monster,loss);
    const bool firstB=af==Expected(a,a,b,ao,bo,false,grouped,monster,loss)&&bf==Expected(b,a,b,ao,bo,false,grouped,monster,loss);
    if(!CheckStep(firstA||firstB,"party EXP edge complete atomic blocks and all actual award bytes")){
        for(auto pair:{std::make_pair(&a,&af),std::make_pair(&b,&bf)})for(auto& f:*pair.second){std::fprintf(stderr,"Party EXP edge %s:",pair.first->name);for(auto n:f)std::fprintf(stderr,"%02X",n);std::fputc('\n',stderr);}return false;}
    if(firstA&&firstB)std::fprintf(stderr,"TEST party EXP edge recipient order not observable (no competing promotions)\n");
    else std::fprintf(stderr,"TEST party EXP edge recipient order %s,%s\n",firstA?a.name:b.name,firstA?b.name:a.name);
    const auto saves=[&](const MonsterViewer& v,const Outcome& out){
        for(unsigned level=v.level+1;level<=out.level;++level){const unsigned remainder=level==3?(out.level==4?84:static_cast<unsigned>(out.experience)):static_cast<unsigned>(out.experience);
            if(!CheckStep(ReadFrame(db)==Save(v,level,remainder,MaximumHp(level),MaximumMp(level),5*(level-v.level),level-v.level,true,out.rage),"party EXP edge exact promotion save and realized order"))return false;}return true;};
    return (firstA?saves(a,ao)&&saves(b,bo):saves(b,bo)&&saves(a,ao))&&CheckStep(SocketsQuiet(db),"party EXP edge no unrequested Data mutation");
}
bool Move(MonsterViewer& a,MonsterViewer& b,std::uint32_t x,const Bytes& monster,bool far641){
    Bytes request=Id((15035u<<16)|(far641?2u:1u));Bytes offer{0};AppendNumber(offer,x);AppendNumber(offer,y);AppendNumber(offer,0);offer.push_back(0);
    if(!CheckStep(b.Send(51,request),"offer normal range-control relocation")||!Expect(b,Frame(70,offer),{&a,&b},"party EXP range offer")||
       !Expect(b,Frame(22,Bytes{0,0}),{&a,&b},"party EXP range map state")||!Expect(b,Frame(74,Id(far641?75402:75401)),{&a,&b},"party EXP range HTML")||
       !CheckStep(b.Send(18,Bytes{1,0,0,0,0}),"acknowledge range-control relocation"))return false;
    b.x=x;
    return Expect(a,Removed(b),{&a,&b},"range relocation removes old party actor")&&Expect(a,Scene(b,0),{&a,&b},"range relocation republishes party actor")&&
        Expect(b,monster,{&a,&b},"range relocation refreshes unchanged monster")&&Expect(b,Scene(a,0),{&a,&b},"range relocation refreshes unchanged peer");
}
bool Count(MonsterViewer& v,MonsterViewer& a,MonsterViewer& b,bool grouped){
    std::initializer_list<const MonsterViewer*> paired{&a,&b},none{};const auto& members=grouped?paired:none;
    return CheckStep(v.Send(51,Id((15035u<<16)|5u)),"read actual party membership after EXP controls")&&
        Expect(v,Frame(74,Id(grouped?75405:75406)),members,"party slot count remains separate from EXP eligibility");
}
bool Retire(MonsterViewer& v,MonsterViewer* peer,SOCKET auth,SOCKET db,const Outcome& out,bool grouped){
    std::initializer_list<const MonsterViewer*> paired{peer,&v},none{};const auto& members=grouped?paired:none;
    if(!Quiet(v,members)||!CheckStep(shutdown(v.client.value,SD_SEND)==0&&ReadFrame(db)==Save(v,out.level,out.experience,MaximumHp(out.level),MaximumMp(out.level),out.points,out.skills,false,out.rage),"party EXP edge ordinary save preserves exact individual outcome"))return false;
    if(peer){if(grouped&&(!Expect(*peer,Left(v),members,"party EXP edge retirement removes slot")||!Expect(*peer,Frame(67,Bytes{36}),{},"party EXP edge retirement dissolves singleton")))return false;
        if(!Expect(*peer,Removed(v),{},"party EXP edge visible retirement"))return false;}
    return CheckAuthLogout(auth,v.sessionId,"release party EXP edge account",v.uid)&&CheckStep(SocketEnded(v.client.value),"finish party EXP edge transport");
}
bool Run(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake){
    for(unsigned profile=1;profile<=6;++profile){
        std::fprintf(stderr,"TEST party EXP edge profile=%u\n",profile);
        MonsterViewer a{"PartyExpA","pexpaccta",8161,9080,true,2,swordIndex};a.x=leaderX;a.y=y;a.z=0;
        MonsterViewer b{"PartyExpB","pexpacctb",8162,9081,false,static_cast<std::uint8_t>(profile==1?4:profile==5?25:2)};b.x=memberX;b.y=y;b.z=0;
        if(!Enter(port,auth,db,a,{})||!Enter(port,auth,db,b,{&a})||!Pair(a,b))return false;
        const auto origin=fixtureWaitClock.Read();const DWORD tick=(profile+2)*1000000;
        if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,tick)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,tick+1000))return false;
        ArenaMonster target{monsterIndex,monsterX,y,1};const auto spawn=Read(a,{&a,&b});
        if(!CheckStep(CheckArenaMonsterCreate(spawn,target),"spawn ordinary party EXP edge target")||!Expect(b,spawn,{&a,&b},"both party EXP edge observers see exact target")||!Quiet(a,{&a,&b})||!Quiet(b,{&a,&b}))return false;
        if((profile==2||profile==3||profile==5)&&!Move(a,b,monsterX+(profile==2?640:641),spawn,profile!=2))return false;
        if(profile==4){auto state=Id(b.worldId);AppendNumber(state,1);
            if(!CheckStep(b.Send(51,Id((15035u<<16)|3u)),"apply real quest state eligibility control")||!Expect(a,Frame(46,state),{&a,&b},"party EXP observer sees state1")||
               !Expect(b,Frame(46,state),{&a,&b},"party EXP member sees state1")||!Expect(b,Frame(74,Id(75403)),{&a,&b},"party EXP state HTML"))return false;}
        bool grouped=true;
        if(profile==6){if(!CheckStep(b.Send(47,{}),"leave party before ordinary kill")||!Expect(b,Frame(67,Bytes{32}),{&a,&b},"leaving member exact notice")||
            !Expect(a,Left(b),{&a,&b},"leader exact slot removal")||!Expect(a,Frame(67,Bytes{36}),{},"surviving singleton dissolves before award"))return false;grouped=false;}
        if(!Count(a,a,b,grouped)||!Count(b,a,b,grouped))return false;
        Outcome ao{3,3,5,1,true,27},bo{3,3,5,1,true,27};
        if(profile==1){ao={2,13,0,0,true,13};bo={4,26,0,0,true,26};}
        if(profile==3||profile==4||profile==6){ao={3,26,5,1,true,50};bo={2,0,0,0,false,0};}
        if(profile==5){ao={2,0,0,0,false,0};bo={25,0,0,0,false,0};}
        listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,target.id);
        if(!CheckStep(a.Send(15,attack),"kill target through normal edge C2S15")||!Settle(a,b,target.id,db,ao,bo,grouped)||!Quiet(a,grouped?std::initializer_list<const MonsterViewer*>{&a,&b}:std::initializer_list<const MonsterViewer*>{})||
           !Quiet(b,grouped?std::initializer_list<const MonsterViewer*>{&a,&b}:std::initializer_list<const MonsterViewer*>{}))return false;
        if(profile==4){auto state=Id(b.worldId);AppendNumber(state,0);
            if(!CheckStep(b.Send(51,Id((15035u<<16)|4u)),"clear temporary member eligibility state")||!Expect(b,Frame(46,state),{&a,&b},"clear member state locally")||
               !Expect(a,Frame(46,state),{&a,&b},"clear member state in sight")||!Expect(b,Frame(74,Id(75404)),{&a,&b},"continue state-clear quest"))return false;}
        a.level=static_cast<std::uint8_t>(ao.level);b.level=static_cast<std::uint8_t>(bo.level);
        if(!Retire(b,&a,auth,db,bo,grouped)||!Retire(a,nullptr,auth,db,ao,false)||!CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"finish exact party EXP edge lifecycle"))return false;
    }
    return true;
}
bool LeaderRetirement(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake){
    MonsterViewer a{"PartyExpA","pexpaccta",8161,9080,false,25};a.x=leaderX;a.y=y;a.z=0;
    MonsterViewer b{"PartyExpB","pexpacctb",8162,9081,false,2};b.x=memberX;b.y=y;b.z=0;
    MonsterViewer c{"PartyExpC","pexpacctc",8163,9082,true,2,swordIndex};c.x=25664;c.y=y;c.z=0;
    if(!Enter(port,auth,db,a,{})||!Enter(port,auth,db,b,{&a})||!Pair(a,b)||!Enter(port,auth,db,c,{&a,&b}))return false;
    Bytes answer{1};AppendNumber(answer,a.worldId);
    if(!CheckStep(a.Send(44,Id(c.worldId)),"highest leader invites third ordinary member")||!Expect(c,Frame(82,Id(a.worldId)),{},"third member party invitation")||
       !Expect(a,Name(28,c),{&a,&b},"third invite acknowledgment")||!CheckStep(c.Send(45,answer),"third member accepts ordinary party")||
       !Expect(a,Joined(c),{&a,&b,&c},"highest leader sees third slot")||!Expect(b,Joined(c),{&a,&b,&c},"second member sees third slot")||
       !Expect(c,Frame(67,Bytes{29}),{&a,&b,&c},"third member admission")||!Expect(c,Roster({&a,&b,&c}),{&a,&b,&c},"full three-player level25/2/2 roster"))return false;
    if(!Quiet(a,{&a,&b,&c})||!CheckStep(shutdown(a.client.value,SD_SEND)==0&&ReadFrame(db)==Save(a,25,0,548,341,0,0,false),"highest leader saves unchanged profile before retirement")||
       !Expect(b,Left(a),{&a,&b,&c},"retirement removes highest leader slot")||!Expect(b,Frame(67,Bytes{35}),{&b,&c},"first surviving slot becomes actual leader")||
       !Expect(c,Left(a),{&a,&b,&c},"third member sees highest slot removal")||!Expect(b,Removed(a),{&b,&c},"new leader sees old actor removal")||
       !Expect(c,Removed(a),{&b,&c},"remaining member sees old actor removal")||!CheckAuthLogout(auth,a.sessionId,"release retired highest leader",a.uid)||!SocketEnded(a.client.value))return false;
    const auto origin=fixtureWaitClock.Read();
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,monsterExperienceStartTick)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,monsterExperienceStartTick+1000))return false;
    ArenaMonster target{monsterIndex,monsterX,y,1};const auto spawn=Read(c,{&b,&c});
    if(!CheckStep(CheckArenaMonsterCreate(spawn,target),"spawn target after highest leader retirement")||!Expect(b,spawn,{&b,&c},"surviving pair sees one ordinary target")||!Quiet(b,{&b,&c})||!Quiet(c,{&b,&c}))return false;
    for(auto* member:{&b,&c})if(!CheckStep(member->Send(51,Id((15035u<<16)|5u)),"query actual surviving party slots")||!Expect(*member,Frame(74,Id(75405)),{&b,&c},"surviving party keeps two slots"))return false;
    listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,target.id);const Outcome promoted{3,3,5,1,true,27};
    if(!CheckStep(c.Send(15,attack),"surviving member kills after cached maximum changes")||!Settle(c,b,target.id,db,promoted,promoted,true,true))return false;
    b.level=c.level=3;
    return Retire(c,&b,auth,db,promoted,true)&&Retire(b,nullptr,auth,db,promoted,false)&&CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"finish actual leader succession, EXP, saves and dissolution");
}
bool Bonuses(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,bool both){
    MonsterViewer a{"PartyExpA","pexpaccta",8161,9080,true,2,swordIndex};a.x=leaderX;a.y=y;a.z=0;
    MonsterViewer b{"PartyExpB","pexpacctb",8162,9081,false,2};b.x=memberX;b.y=y;b.z=0;
    if(!Enter(port,auth,db,a,{})||!Enter(port,auth,db,b,{&a})||!Pair(a,b))return false;
    const auto origin=fixtureWaitClock.Read();
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,monsterExperienceStartTick)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,monsterExperienceStartTick+1000))return false;
    ArenaMonster target{monsterIndex,monsterX,y,1};const auto spawn=Read(a,{&a,&b});
    if(!CheckStep(CheckArenaMonsterCreate(spawn,target),"spawn ordinary party EXP bonus target")||!Expect(b,spawn,{&a,&b},"bonus target shared scene"))return false;
    const Outcome out=both?Outcome{4,24,10,2,true,108}:Outcome{3,30,5,1,true,54};
    listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,target.id);
    if(!CheckStep(a.Send(15,attack),"normal party kill with authored Event/System mask")||!Settle(a,b,target.id,db,out,out,true))return false;
    a.level=b.level=static_cast<std::uint8_t>(out.level);
    return Retire(b,&a,auth,db,out,true)&&Retire(a,nullptr,auth,db,out,false)&&CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"finish party Event/System awards with exact snapshots and saves");
}
} // namespace party_exp_edge
