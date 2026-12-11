#pragma once

namespace party_exp_session {
constexpr std::uint32_t leaderX=25600,memberX=25632,y=7168,monsterX=25568;
constexpr std::uint16_t swordIndex=60080,monsterIndex=60081;
constexpr std::uint32_t swordIid=5580;
Bytes Id(std::uint32_t value){Bytes b;AppendNumber(b,value);return b;}
unsigned MaximumHp(unsigned level){return 52*level/3+115;}
unsigned MaximumMp(unsigned level){return 8*level+141;}
Bytes MemberHp(const MonsterViewer& v,unsigned hp,unsigned maximum){auto b=Id(v.worldId);b.push_back(7);AppendNumber(b,hp);AppendNumber(b,maximum);return Frame(85,b);}
Bytes MemberLevel(const MonsterViewer& v,unsigned level){auto b=Id(v.worldId);b.push_back(26);AppendNumber(b,level);return Frame(85,b);}
Bytes Experience(std::uint64_t balance,std::uint64_t gain){Bytes b{25};AppendFixtureQword(b,balance);AppendFixtureQword(b,gain);return Frame(69,b);}
Bytes Row(const MonsterViewer& v,unsigned hp=0xffffffffu){auto b=Id(v.worldId);AppendText(b,v.name);b.insert(b.end(),{0,v.level});AppendNumber(b,hp==0xffffffffu?MaximumHp(v.level):hp,2);AppendNumber(b,MaximumHp(v.level),2);return b;}
Bytes Roster(std::initializer_list<const MonsterViewer*> members){Bytes b{static_cast<std::uint8_t>(members.size())};for(auto v:members){auto row=Row(*v);b.insert(b.end(),row.begin(),row.end());}return Frame(84,b);}
Bytes Joined(const MonsterViewer& v){Bytes b{29};auto row=Row(v);b.insert(b.end(),row.begin(),row.end());return Frame(68,b);}
Bytes Name(unsigned mode,const MonsterViewer& v){Bytes b{static_cast<std::uint8_t>(mode)};AppendText(b,v.name);return Frame(68,b);}
Bytes Positions(std::initializer_list<const MonsterViewer*> members){Bytes b{static_cast<std::uint8_t>(members.size())};for(auto v:members){AppendNumber(b,v->worldId);AppendNumber(b,v->x);AppendNumber(b,v->y);}return Frame(83,b);}
Bytes Scene(const MonsterViewer& v,std::uint32_t state,unsigned direction=1){return PlayerScene(v.worldId,v.name,liveAppearance,v.x,0,state,false,static_cast<std::uint16_t>(direction),v.Weapon(),v.y);}
Bytes Removed(const MonsterViewer& v){return Frame(55,Id(v.worldId));}
Bytes Left(const MonsterViewer& v){Bytes b{32};AppendNumber(b,v.worldId);return Frame(68,b);}
Bytes Save(const MonsterViewer& v,unsigned level,std::uint64_t balance,unsigned hp,unsigned mp,unsigned pu,unsigned su,bool changed,unsigned rage=0){
    auto b=Id(v.pid);b.insert(b.end(),{static_cast<std::uint8_t>(level),0,0,0});AppendFixtureQword(b,balance);b.insert(b.end(),{0,60,1,1,1,5});
    for(auto n:{hp,mp,pu,su})AppendNumber(b,n,2);b.insert(b.end(),{0,0});AppendNumber(b,v.x);AppendNumber(b,v.y);AppendNumber(b,0);AppendNumber(b,rage);b.push_back(changed?1:0);return Frame(2,b);
}
Bytes Read(const MonsterViewer& v,std::initializer_list<const MonsterViewer*> members){
    for(;;){auto f=v.Read();if(f.size()<3||f[2]!=83)return f;
        if(!CheckStep(f==Positions(members),"party EXP periodic positions match exact current membership and coordinates"))return {};}
}
bool Expect(const MonsterViewer& v,const Bytes& expected,std::initializer_list<const MonsterViewer*> members,const char* message){
    const auto actual=Read(v,members);if(actual!=expected){std::fprintf(stderr,"Party EXP %s actual:",v.name);for(auto n:actual)std::fprintf(stderr,"%02X",n);std::fprintf(stderr," expected:");for(auto n:expected)std::fprintf(stderr,"%02X",n);std::fputc('\n',stderr);}return CheckStep(actual==expected,message);
}
bool Quiet(MonsterViewer& v,std::initializer_list<const MonsterViewer*> members){return CheckStep(v.Send(27,{}),"fence party EXP participant")&&Expect(v,Frame(93,Bytes{1}),members,"party EXP participant has no extra gameplay frame");}
bool Pair(MonsterViewer& a,MonsterViewer& b){
    Bytes answer{1};AppendNumber(answer,a.worldId);
    return CheckStep(a.Send(44,Id(b.worldId)),"invite ordinary party EXP member")&&Expect(b,Frame(82,Id(a.worldId)),{},"party EXP invitation")&&Expect(a,Name(28,b),{},"party EXP inviter acknowledgment")&&
        CheckStep(b.Send(45,answer),"accept ordinary party EXP invitation")&&Expect(a,Roster({&a}),{&a,&b},"party EXP first leader roster")&&Expect(a,Joined(b),{&a,&b},"party EXP member admission")&&
        Expect(b,Frame(67,Bytes{29}),{&a,&b},"party EXP member joined")&&Expect(b,Roster({&a,&b}),{&a,&b},"party EXP exact membership roster");
}
WorldFixtureLoad LoadSword(std::uint32_t iid=swordIid,std::uint16_t index=swordIndex){WorldFixtureLoad fixture;AppendWorldFixtureSword(fixture,iid,index,FixtureWear::Equipped);fixture.verifyEquipment=true;Bytes physical{27};AppendNumber(physical,121,2);AppendNumber(physical,121,2);fixture.activationNotices={RecoveryNotice(9,1016),Frame(69,physical),RecoveryNotice(17,1000)};fixture.defense=0;fixture.dodge=1;fixture.absorption=0;return fixture;}
bool Enter(std::uint16_t port,SOCKET auth,SOCKET db,MonsterViewer& v,std::initializer_list<const MonsterViewer*> peers,std::uint32_t iid=0){
    const WorldFixtureStats stats{static_cast<std::uint16_t>(MaximumHp(v.level)),static_cast<std::uint16_t>(MaximumMp(v.level)),60,5};
    FixtureActivationVitals vitals;
    if(!LoadScriptedWorldViewer(port,auth,db,v,stats,v.armed?LoadSword(iid?iid:(v.pid==8162?5581u:swordIid),v.Weapon()):WorldFixtureLoad{}, {},&vitals)||
       !CheckStep(vitals.hp==stats.hp&&vitals.maxHp==stats.hp&&vitals.mp==stats.mp&&vitals.maxMp==stats.mp,"party EXP exact initial health and mana snapshot")||
       !CheckStep(v.Send(11,Bytes{1,0,0,0,0}),"enter ordinary party EXP world")||
       !CheckSelfScene(v.client.value,v.row,false,v.worldId,v.name,v.x,&liveAppearance,v.Weapon(),0,v.y))return false;
    for(auto peer:peers)if(!Expect(v,Scene(*peer,0x2000),{},"party EXP existing scene"))return false;
    if(!Expect(v,Frame(28,Bytes{0}),{},"party EXP entered acknowledgment"))return false;
    auto lookup=Id(v.worldId);AppendNumber(lookup,v.pid);if(!CheckStep(ReadFrame(db)==Frame(70,lookup),"party EXP saved-position lookup"))return false;
    for(auto peer:peers)if(!Expect(*peer,Scene(v,0),{},"party EXP entrant visibility"))return false;
    return true;
}
bool OwnerPromotion(MonsterViewer& v,MonsterViewer& a,MonsterViewer& b,unsigned award=27,unsigned balance=3){
    Bytes physical{27};AppendNumber(physical,v.armed?122:22,2);AppendNumber(physical,v.armed?122:34,2);
    auto effect=Id(v.worldId);effect.push_back(3);
    return Expect(v,Frame(69,Bytes{26,3}),{&a,&b},"party EXP owner level3")&&Expect(v,Frame(69,Bytes{5,167,0,167,0}),{&a,&b},"party EXP owner full HP")&&
        Expect(v,Frame(69,Bytes{6,165,0,165,0}),{&a,&b},"party EXP owner full MP")&&Expect(v,Frame(69,physical),{&a,&b},"party EXP owner physical attack")&&
        Expect(v,Frame(73,effect),{&a,&b},"party EXP owner promotion sight effect")&&Expect(v,MemberHp(v,167,167),{&a,&b},"party EXP owner party HP DWORDs")&&
        Expect(v,MemberLevel(v,3),{&a,&b},"party EXP owner party level DWORD")&&Expect(v,RecoveryNotice(23,5),{&a,&b},"party EXP owner property points")&&
        Expect(v,RecoveryNotice(24,1),{&a,&b},"party EXP owner skill point")&&Expect(v,Experience(balance,award),{&a,&b},"party EXP full QWORD balance and award");
}
bool OtherPromotion(MonsterViewer& viewer,const MonsterViewer& promoted,MonsterViewer& a,MonsterViewer& b){
    auto effect=Id(promoted.worldId);effect.push_back(3);
    return Expect(viewer,Frame(73,effect),{&a,&b},"party EXP other member promotion sight effect")&&Expect(viewer,MemberHp(promoted,167,167),{&a,&b},"party EXP other member party HP")&&
        Expect(viewer,MemberLevel(promoted,3),{&a,&b},"party EXP other member party level");
}
std::vector<Bytes> PromotionFrames(const MonsterViewer& v,bool owner){
    auto effect=Id(v.worldId);effect.push_back(3);
    std::vector<Bytes> frames;
    if(owner){Bytes physical{27};AppendNumber(physical,v.armed?122:22,2);AppendNumber(physical,v.armed?122:34,2);
        frames={Frame(69,Bytes{26,3}),Frame(69,Bytes{5,167,0,167,0}),Frame(69,Bytes{6,165,0,165,0}),Frame(69,physical)};}
    frames.push_back(Frame(73,effect));frames.push_back(MemberHp(v,167,167));frames.push_back(MemberLevel(v,3));
    if(owner){frames.push_back(RecoveryNotice(23,5));frames.push_back(RecoveryNotice(24,1));frames.push_back(Experience(3,27));}
    return frames;
}
std::vector<Bytes> SettlementFrames(const MonsterViewer& viewer,const MonsterViewer& first,const MonsterViewer& second,std::uint32_t monster,std::uint32_t attacker){
    auto frames=PromotionFrames(first,viewer.worldId==first.worldId);auto next=PromotionFrames(second,viewer.worldId==second.worldId);frames.insert(frames.end(),next.begin(),next.end());
    auto death=Id(monster);death.push_back(9);frames.push_back(Frame(61,death));auto result=Id(attacker);AppendNumber(result,monster);result.insert(result.end(),{1,0,0,0,1});frames.push_back(Frame(62,result));return frames;
}
bool Settle(MonsterViewer& a,MonsterViewer& b,std::uint32_t monster,SOCKET db=INVALID_SOCKET){
    auto kill=Id(monster);kill.push_back(0);
    if(!Expect(a,upper_fixture::Rage(0),{&a,&b},"party EXP ordinary clamped loss Rage0")||!Expect(a,Frame(64,kill),{&a,&b},"party EXP killer private64"))return false;
    std::vector<Bytes> aFrames,bFrames;
    for(auto pair:{std::make_pair(&a,&aFrames),std::make_pair(&b,&bFrames)}){
        for(unsigned i=0;i<40;++i){auto frame=Read(*pair.first,{&a,&b});if(frame.size()<3)return false;pair.second->push_back(frame);if(frame[2]==62)break;}
    }
    const bool firstA=aFrames==SettlementFrames(a,a,b,monster,a.worldId)&&bFrames==SettlementFrames(b,a,b,monster,a.worldId);
    const bool firstB=aFrames==SettlementFrames(a,b,a,monster,a.worldId)&&bFrames==SettlementFrames(b,b,a,monster,a.worldId);
    if(!CheckStep(firstA!=firstB,"party EXP validates one complete pointer-order candidate on both client streams")){
        for(const auto& pair:{std::make_pair(&a,&aFrames),std::make_pair(&b,&bFrames)})for(const auto& frame:*pair.second){std::fprintf(stderr,"Party EXP %s settlement:",pair.first->name);for(auto n:frame)std::fprintf(stderr,"%02X",n);std::fputc('\n',stderr);}return false;}
    std::fprintf(stderr,"TEST party EXP atomic recipient order %s,%s\n",firstA?a.name:b.name,firstA?b.name:a.name);
    if(db!=INVALID_SOCKET){const auto& first=firstA?a:b;const auto& second=firstA?b:a;
        return CheckStep(ReadFrame(db)==Save(first,3,3,167,165,5,1,true)&&ReadFrame(db)==Save(second,3,3,167,165,5,1,true),"party EXP full mode1 saves preserve the realized atomic recipient order");}
    return true;
}
bool Retire(SOCKET auth,SOCKET db,MonsterViewer& v,MonsterViewer* peer,unsigned level,std::uint64_t balance,unsigned hp,unsigned mp,unsigned pu,unsigned su){
    if(!Quiet(v,peer?std::initializer_list<const MonsterViewer*>{peer,&v}:std::initializer_list<const MonsterViewer*>{})||
       !CheckStep(shutdown(v.client.value,SD_SEND)==0&&ReadFrame(db)==Save(v,level,balance,hp,mp,pu,su,false),"party EXP exact ordinary retirement save"))return false;
    if(peer&&(!Expect(*peer,Left(v),{peer,&v},"retirement removes party EXP slot")||!Expect(*peer,Frame(67,Bytes{36}),{},"retirement dissolves singleton party")||!Expect(*peer,Removed(v),{},"retirement removes visible party EXP actor")))return false;
    return CheckAuthLogout(auth,v.sessionId,"release party EXP account",v.uid)&&CheckStep(SocketEnded(v.client.value),"finish party EXP account transport");
}
} // namespace party_exp_session

bool DriveScriptedPartyExperience(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,
                                  mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake)
{
    using namespace party_exp_session;
    MonsterViewer a{"PartyExpA","pexpaccta",8161,9080,true,2,swordIndex};a.x=leaderX;a.y=y;a.z=0;
    MonsterViewer b{"PartyExpB","pexpacctb",8162,9081,false,2};b.x=memberX;b.y=y;b.z=0;
    if(!Enter(port,auth,db,a,{})||!Enter(port,auth,db,b,{&a})||!Pair(a,b))return false;
    const auto origin=fixtureWaitClock.Read();
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,monsterExperienceStartTick)||
       !AdvanceFixtureTimers(waitLoop,wake,origin+2102,monsterExperienceStartTick+1000))return false;
    ArenaMonster monster{monsterIndex,monsterX,y,1};
    const auto spawn=Read(a,{&a,&b});
    if(!CheckStep(CheckArenaMonsterCreate(spawn,monster),"spawn authored HP1 ordinary party EXP monster")||!Expect(b,spawn,{&a,&b},"both party EXP members see exact ordinary monster"))return false;
    listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,monster.id);
    auto kill=Id(monster.id);kill.push_back(0);
    if(!CheckStep(a.Send(15,attack),"kill ordinary monster through normal C2S15")||!Settle(a,b,monster.id,db)||
       !Quiet(a,{&a,&b})||!Quiet(b,{&a,&b})||!CheckStep(SocketsQuiet(db),"party EXP kill adds no item or point Data command"))return false;
    a.level=b.level=3;
    return Retire(auth,db,b,&a,3,3,167,165,5,1)&&Retire(auth,db,a,nullptr,3,3,167,165,5,1)&&
        CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"party EXP complete join kill promotions saves and membership retirement");
}
