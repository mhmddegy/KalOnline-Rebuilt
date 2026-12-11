#pragma once

namespace party_loot_session {
using namespace party_exp_session;
struct Result {std::uint32_t generalIid=0,generalOwner=0,moneyA=0,moneyB=0;};
struct Drop {std::uint32_t id,x,y,count;std::uint16_t index;Bytes frame;};
bool ReadDrops(const std::vector<Bytes>& frames,std::array<Drop,2>& drops,unsigned moneyCount=37){
    unsigned found=0;
    for(const auto& f:frames)if(f.size()>=3&&f[2]==54){
        if(f.size()!=21||found==2)return false;
        const auto dx=std::int64_t{ReadNumber(f,9)}-45024,dy=std::int64_t{ReadNumber(f,13)}-7168;
        if(dx < -16||dx>16||dy < -16||dy>16||(dx>-8&&dx<8)||(dy>-8&&dy<8))return false;
        drops[found]={ReadNumber(f,5),ReadNumber(f,9),ReadNumber(f,13),ReadNumber(f,17),static_cast<std::uint16_t>(f[3]|(f[4]<<8)),f};
        if(!drops[found].id||drops[found].index!=(found?31:60141)||drops[found].count!=(found?moneyCount:3u))return false;
        ++found;
    }
    return found==2&&drops[0].id!=drops[1].id;
}
std::vector<Bytes> Settlement(const MonsterViewer& viewer,const MonsterViewer& first,const MonsterViewer& second,
    std::uint32_t monster,std::uint32_t attacker,const std::array<Drop,2>& drops){
    auto frames=SettlementFrames(viewer,first,second,monster,attacker);
    frames.insert(frames.end()-2,{drops[0].frame,drops[1].frame});return frames;
}
Bytes Insertion(std::uint32_t iid,unsigned index,unsigned count){auto b=Id(iid);AppendNumber(b,index,2);b.push_back(0);AppendNumber(b,0);AppendNumber(b,count);return Frame(7,b);}
Bytes DataInsert(const MonsterViewer& v,std::uint32_t iid,unsigned index,unsigned count){auto b=Id(iid);AppendNumber(b,index,2);b.push_back(0);AppendNumber(b,0);AppendNumber(b,count);b.insert(b.end(),{0,0});AppendNumber(b,v.pid);b.push_back(25);return Frame(6,b);}
Bytes Pickup(const Drop& d){auto b=Id(d.id);AppendNumber(b,d.x/32);AppendNumber(b,d.y/32);return b;}
bool SettleLoot(MonsterViewer& a,MonsterViewer& b,std::uint32_t monster,SOCKET db,std::array<Drop,2>& drops,unsigned moneyCount=37){
    auto kill=Id(monster);kill.push_back(0);
    if(!Expect(a,upper_fixture::Rage(0),{&a,&b},"party loot actual loss Rage0")||!Expect(a,Frame(64,kill),{&a,&b},"party loot private kill"))return false;
    std::vector<Bytes> af,bf;
    for(auto p:{std::make_pair(&a,&af),std::make_pair(&b,&bf)})for(unsigned i=0;i<40;++i){auto f=Read(*p.first,{&a,&b});p.second->push_back(f);if(f.size()>=3&&f[2]==62)break;}
    std::array<Drop,2> other{};
    if(!CheckStep(ReadDrops(af,drops,moneyCount)&&ReadDrops(bf,other,moneyCount)&&drops[0].frame==other[0].frame&&drops[1].frame==other[1].frame,"both clients receive exact same General and Money scatter"))return false;
    const bool firstA=af==Settlement(a,a,b,monster,a.worldId,drops)&&bf==Settlement(b,a,b,monster,a.worldId,drops);
    const bool firstB=af==Settlement(a,b,a,monster,a.worldId,drops)&&bf==Settlement(b,b,a,monster,a.worldId,drops);
    if(!CheckStep(firstA!=firstB,"party loot validates full realized atomic promotion/drop/death ordering"))return false;
    return db==INVALID_SOCKET||CheckStep(ReadFrame(db)==Save(firstA?a:b,3,3,167,165,5,1,true)&&ReadFrame(db)==Save(firstA?b:a,3,3,167,165,5,1,true),"party loot exact mode1 promotion saves in realized order");
}
bool PickupLoot(MonsterViewer& a,MonsterViewer& b,SOCKET db,const std::array<Drop,2>& drops,Result* result=nullptr,unsigned moneyShare=19){
    if(!CheckStep(a.Send(32,Pickup(drops[0])),"real C2S32 authorized party General pickup"))return false;
    auto fa=Read(a,{&a,&b}),fb=Read(b,{&a,&b});
    if(!CheckStep(fa.size()>2&&fb.size()>2,"both party General distribution frames"))return false;
    auto& winner=fa[2]==7?a:b;
    const auto generalIid=ReadNumber(fa[2]==7?fa:fb,3);
    if(result){result->generalIid=generalIid;result->generalOwner=winner.pid;}
    if(db!=INVALID_SOCKET&&!CheckStep(generalIid==13,"scripted first allocated IID13"))return false;
    Bytes notice{42};AppendText(notice,winner.name);AppendNumber(notice,60141,2);
    if(!CheckStep((fa[2]==7?fa:fb)==Insertion(generalIid,60141,3)&&(fa[2]==7?fb:fa)==Frame(68,notice)&&(db==INVALID_SOCKET||ReadFrame(db)==DataInsert(winner,generalIid,60141,3)),"single chosen General recipient reason25 exact client and Data fields")||
       !Expect(a,Frame(59,Id(drops[0].id)),{&a,&b},"General removal follows distribution")||!Expect(b,Frame(59,Id(drops[0].id)),{&a,&b},"General removal on observer")||
       !CheckStep(a.Send(32,Pickup(drops[1])),"real C2S32 party Money pickup"))return false;
    for(auto pair:{std::make_pair(&a,14u),std::make_pair(&b,15u)}){
        const auto frame=Read(*pair.first,{&a,&b});const auto iid=frame.size()>=7?ReadNumber(frame,3):0;
        if(result)(pair.first==&a?result->moneyA:result->moneyB)=iid;
        if(!CheckStep(iid&&frame==Insertion(iid,31,moneyShare)&&(db==INVALID_SOCKET||iid==pair.second),"Money exact owned insertion and allocated IID")||
           (db!=INVALID_SOCKET&&!CheckStep(ReadFrame(db)==DataInsert(*pair.first,iid,31,moneyShare),"Money clones persist reason25 in slot order"))||
           !Expect(*pair.first,Frame(59,Id(drops[1].id)),{&a,&b},"Money removal follows all member credits"))return false;
    }
    return true;
}
} // namespace party_loot_session

bool DriveScriptedPartyLoot(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake){
    using namespace party_loot_session;
    if(!CheckStep(mainsvrt::PartyMoneyShare(37,2)==19&&mainsvrt::PartyMoneyShare(37,1)==37&&mainsvrt::PartyMoneyShare(0x7fffffffu,2)==-1073741824&&
       mainsvrt::PartyLootWithinRange(45056+640,7168,45056,7168)&&!mainsvrt::PartyLootWithinRange(45056+641,7168,45056,7168),"party loot signed arithmetic and inclusive range boundaries"))return false;
    MonsterViewer a{"PartyLootA","plootaccta",8211,9130,true,2,60140};a.x=45056;a.y=7168;a.z=0;
    MonsterViewer b{"PartyLootB","plootacctb",8212,9131,false,2};b.x=45088;b.y=7168;b.z=0;
    if(!Enter(port,auth,db,a,{},5900)||!Enter(port,auth,db,b,{&a})||!Pair(a,b))return false;
    const auto origin=fixtureWaitClock.Read();
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,monsterExperienceStartTick)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,monsterExperienceStartTick+1000))return false;
    ArenaMonster monster{60142,45024,7168,1};const auto spawn=Read(a,{&a,&b});
    if(!CheckStep(CheckArenaMonsterCreate(spawn,monster),"normal generator creates party loot monster")||!Expect(b,spawn,{&a,&b},"party loot target visible to both"))return false;
    listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,monster.id);std::array<Drop,2> drops{};
    if(!CheckStep(a.Send(15,attack),"real equipped attack kills party loot target")||!SettleLoot(a,b,monster.id,db,drops)||!PickupLoot(a,b,db,drops)||
       !CheckStep(listener.CurrencyChange()==38,"party ceiling credits38 for original37"))return false;
    a.level=b.level=3;
    return Retire(auth,db,b,&a,3,3,167,165,5,1)&&Retire(auth,db,a,nullptr,3,3,167,165,5,1)&&CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"party loot complete normal retirement and no extra writes");
}
