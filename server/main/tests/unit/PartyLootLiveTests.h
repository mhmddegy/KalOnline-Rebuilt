#pragma once

namespace party_loot_live {
constexpr std::uint32_t firstUid=9130,secondUid=9131,firstPid=8211,secondPid=8212;
Bytes Inventory(bool sword,bool reloaded,const party_loot_session::Result& result,unsigned moneyAmount=19){
    Bytes body{0};
    if(sword){AppendNumber(body,5900);AppendNumber(body,60140,2);
        body.push_back(0);AppendNumber(body,1);AppendNumber(body,1);body.insert(body.end(),{100,100,0,0,0,0,0,0,0,0,0});}
    unsigned count=sword?1:0;
    if(reloaded){
        std::vector<Bytes> rows;
        if(result.generalOwner==(sword?firstPid:secondPid)){auto row=party_loot_session::Insertion(result.generalIid,60141,3);rows.emplace_back(row.begin()+3,row.end());++count;}
        auto money=party_loot_session::Insertion(sword?result.moneyA:result.moneyB,31,moneyAmount);rows.emplace_back(money.begin()+3,money.end());++count;
        for(const auto& row:rows)body.insert(body.end(),row.begin(),row.end());
    }
    body[0]=static_cast<std::uint8_t>(count);
    return Frame(4,body);
}
Bytes Snapshot(bool sword,bool reloaded){
    Bytes body{0,0,0};AppendNumber(body,0,2);body.insert(body.end(),{60,1,1,1,5});
    for(const auto value:{reloaded?167:149,reloaded?167:149,reloaded?165:157,reloaded?165:157,sword?1016:16,1,0})AppendNumber(body,value,2);
    body.push_back(0);AppendFixtureQword(body,reloaded?3:0);
    for(const auto value:{sword?(reloaded?122:121):(reloaded?22:21),sword?(reloaded?122:121):(reloaded?34:33),0xfffc,0xfffd,reloaded?5:0})AppendNumber(body,value,2);
    AppendNumber(body,reloaded?1:0,2);body.insert(body.end(),9,0);return Frame(66,body);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool reloaded,const party_loot_session::Result& result,unsigned moneyAmount=19){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(viewer.armed?"plootaccta":"plootacctb",scripted?"fixturepass":"secret")),"log in owned party EXP account"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve owned party EXP account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,reloaded?3:2);roster.resize(roster.size()-8);
    roster.insert(roster.end(),{60,1,1,1,5,0,0,static_cast<std::uint8_t>(viewer.armed?1:0)});
    if(viewer.armed)AppendNumber(roster,60140,2);
    auto request=party_exp_session::Id(viewer.pid);AppendNumber(request,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,request),"select owned party EXP participant"))return false;
    if(viewer.armed&&!CheckStep(viewer.Read()==RecoveryNotice(9,1016)&&viewer.Read()==Frame(69,Bytes{27,
        static_cast<std::uint8_t>(reloaded?122:121),0,static_cast<std::uint8_t>(reloaded?122:121),0})&&viewer.Read()==RecoveryNotice(17,1000),
        "load exact party EXP sword hit, physical pair and speed"))return false;
    if(!CheckStep(viewer.Read()==Inventory(viewer.armed,reloaded,result,moneyAmount)&&viewer.Read()==Snapshot(viewer.armed,reloaded),"load complete party EXP item and property snapshot"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==viewer.x&&
        ReadNumber(position,9)==viewer.y&&viewer.Read()==Frame(22,Bytes{0,0}),"load exact persisted party EXP position and map");
}
bool Enter(MonsterViewer& viewer,MonsterViewer* peer,ArenaMonster* monster=nullptr){
    if(!CheckStep(viewer.Send(11,Bytes{1,0,0,0,0}),"enter ordinary party EXP participant")||
       !CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&liveAppearance,viewer.Weapon(),0,viewer.y))return false;
    auto next=viewer.Read();
    if(monster&&next.size()>=3&&next[2]==51){
        const auto previousId=monster->id;
        if(!CheckStep(CheckArenaMonsterCreate(next,*monster)&&(!previousId||previousId==monster->id),"bind complete earlier generated HP1 party target during normal entry"))return false;
        next=viewer.Read();
    }else if(monster&&monster->id)return CheckStep(false,"both nearby party entrants must see the same earlier generated target");
    if(peer){if(!CheckStep(next==party_exp_session::Scene(*peer,0x2000),"load complete party EXP existing peer scene"))return false;next=viewer.Read();}
    return CheckStep(next==Frame(28,Bytes{0}),"finish ordinary party EXP entry")&&
        (!peer||CheckStep(peer->Read()==party_exp_session::Scene(viewer,0),"announce party EXP entrant before protection"));
}
bool Logout(MonsterViewer& viewer,SOCKET auth,MonsterViewer* peer=nullptr){
    if(!CheckStep(shutdown(viewer.client.value,SD_SEND)==0,"retire owned party EXP participant"))return false;
    if(peer&&(!party_exp_session::Expect(*peer,party_exp_session::Left(viewer),{peer,&viewer},"retirement removes party EXP slot")||
       !party_exp_session::Expect(*peer,Frame(67,Bytes{36}),{},"retirement dissolves singleton party")||
       !party_exp_session::Expect(*peer,party_exp_session::Removed(viewer),{},"retirement removes party EXP scene")))return false;
    return (auth==INVALID_SOCKET||CheckAuthLogout(auth,viewer.sessionId,"release party EXP account",viewer.uid))&&
        CheckStep(SocketEnded(viewer.client.value),"finish party EXP transport retirement");
}
} // namespace party_loot_live

bool DriveLivePartyLoot(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,const std::function<bool(const party_loot_session::Result&)>& connected,
    const std::function<bool()>& beforeReload){
    using namespace party_loot_session;
    MonsterViewer a{"PartyLootA","plootaccta",8211,9130,true,2,60140};a.x=45056;a.y=7168;a.z=0;
    MonsterViewer b{"PartyLootB","plootacctb",8212,9131,false,2};b.x=45088;b.y=7168;b.z=0;
    Result result;ArenaMonster monster{60142,45024,7168,1};
    if(!party_loot_live::Load(port,auth,a,false,result)||!party_loot_live::Enter(a,nullptr,&monster)||
       !party_loot_live::Load(port,auth,b,false,result)||!party_loot_live::Enter(b,&a,&monster)||!Pair(a,b))return false;
    const bool generated=monster.id!=0;const auto origin=fixtureWaitClock.Read();const DWORD before=fixtureChatTick.load();const auto attackStart=(std::max)(before+1000,monsterExperienceStartTick);
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,before)||!AdvanceFixtureTimers(waitLoop,wake,origin+2102,attackStart))return false;
    if(!generated){const auto spawn=Read(a,{&a,&b});if(!CheckStep(CheckArenaMonsterCreate(spawn,monster),"live party loot full HP1 target")||!Expect(b,spawn,{&a,&b},"live party target agrees"))return false;}
    listener.SeedHandshake(3);Bytes attack{1};AppendNumber(attack,monster.id);std::array<Drop,2> drops{};
    if(!CheckStep(a.Send(15,attack),"normal live kill for party loot")||!SettleLoot(a,b,monster.id,INVALID_SOCKET,drops)||!PickupLoot(a,b,INVALID_SOCKET,drops,&result)||
       !Quiet(a,{&a,&b})||!Quiet(b,{&a,&b})||!connected(result)||!party_loot_live::Logout(b,auth,&a)||!party_loot_live::Logout(a,auth)||!beforeReload())return false;
    MonsterViewer ra{"PartyLootA","plootaccta",8211,9130,true,3,60140};ra.x=a.x;ra.y=a.y;ra.z=0;
    MonsterViewer rb{"PartyLootB","plootacctb",8212,9131,false,3};rb.x=b.x;rb.y=b.y;rb.z=0;
    return party_loot_live::Load(port,auth,ra,true,result)&&party_loot_live::Logout(ra,auth)&&party_loot_live::Load(port,auth,rb,true,result)&&party_loot_live::Logout(rb,auth)&&
        CheckStep(listener.WorldPopulation()==0,"party loot loaded-only reload retirement does not add saves");
}
