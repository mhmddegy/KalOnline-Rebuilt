#pragma once

namespace block_live {
constexpr std::uint32_t uid=9044,pid=8125,itemId=5450,swordId=5452;
constexpr std::uint16_t itemIndex=60038,swordIndex=60002,monsterIndex=60039;
constexpr std::uint32_t ownerX=10240,ownerY=7168,monsterX=10208;

Bytes Inventory(bool worn) {
    Bytes rows{2};
    AppendNumber(rows,itemId);AppendNumber(rows,itemIndex,2);rows.push_back(0);
    AppendNumber(rows,worn?1:0);AppendNumber(rows,1);
    rows.insert(rows.end(),{4,3,197,0,0,0,0,0,0,0,0});
    AppendNumber(rows,swordId);AppendNumber(rows,swordIndex,2);rows.push_back(0);
    AppendNumber(rows,1);AppendNumber(rows,1);
    rows.insert(rows.end(),{100,100,0,0,0,0,0,0,0,0,0});
    return rows;
}

Bytes Snapshot(bool reload) {
    Bytes body{1,0,0,0,0,60,1,1,1,5};
    for(const auto value:{reload?627:652,652,389,389,1016,1,reload?6:0})AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);
    for(const auto value:{41,62,0xfffc,0xfffd,0,reload?2:3})AppendNumber(body,value,2);
    body.insert(body.end(),5,0);AppendNumber(body,reload?4:0);
    return Frame(66,body);
}

bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool reload) {
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials("blockacct",scripted?"fixturepass":"secret")),"log in to the owned learned-block account"))return false;
    if(scripted) {
        const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve learned-block account"))return false;
    }
    auto roster=CharacterRecord(pid,"BlockFixture",0,31);roster.resize(roster.size()-8);
    roster.insert(roster.end(),{60,1,1,1,5,0,0,static_cast<std::uint8_t>(reload?2:1)});
    if(reload)AppendNumber(roster,itemIndex,2);AppendNumber(roster,swordIndex,2);
    Bytes selected;AppendNumber(selected,pid);AppendNumber(selected,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(viewer.Send(10,selected),"select the learned-block character"))return false;
    if(reload&&!CheckStep(viewer.Read()==Frame(16,Bytes{1,6,2})&&viewer.Read()==RecoveryNotice(15,6),
                         "apply persisted rank2 and worn shield before inventory"))return false;
    if(!CheckStep(viewer.Read()==RecoveryNotice(9,1016)&&viewer.Read()==RecoveryNotice(17,1000)&&
                  viewer.Read()==Frame(4,Inventory(reload))&&viewer.Read()==Snapshot(reload),
                  "load full learned-block inventory and measured HP/SU/rage snapshot"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
                     ReadNumber(position,5)==ownerX&&ReadNumber(position,9)==ownerY&&viewer.Read()==Frame(22,Bytes{0,0}),
                     "retain learned-block coordinates and map state");
}

bool Enter(MonsterViewer& viewer,bool worn) {
    std::array<std::uint16_t,7> appearance{};appearance[1]=worn?itemIndex:0;
    return viewer.Send(11,Bytes{1,0,0,0,0})&&CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,
        ownerX,&liveAppearance,swordIndex,0,ownerY,&appearance);
}

bool Wear(MonsterViewer& viewer,bool worn) {
    Bytes request;AppendNumber(request,itemId);
    Bytes event;AppendNumber(event,viewer.worldId);AppendNumber(event,itemId);AppendNumber(event,itemIndex,2);
    return CheckStep(viewer.Send(worn?65:66,request)&&viewer.Read()==RecoveryNotice(15,worn?6:0)&&viewer.Read()==Frame(worn?5:6,event),
                     "change owned shield defense and appearance in order");
}

bool Learn(MonsterViewer& viewer) {
    return CheckStep(viewer.Send(41,Bytes{6})&&viewer.Read()==Frame(81,Bytes{6,1})&&viewer.Send(42,Bytes{6})&&
                     viewer.Read()==RecoveryNotice(24,2)&&viewer.Read()==Frame(81,Bytes{6,2}),
                     "learn blocking rank1 for free then upgrade rank2 for one skill point");
}

bool Provoke(MonsterViewer& viewer,mainsvrt::CClientListener& listener,std::uint32_t monster,std::uint32_t rage) {
    listener.SeedHandshake(13); // Hit roll76, ordinary level31 weak-sword damage41.
    Bytes request{1};AppendNumber(request,monster);
    Bytes rageBody{35};AppendNumber(rageBody,rage);
    if(!viewer.Send(15,request))return false;
    const auto first=viewer.Read();
    const bool isRage=first.size()==8&&first[2]==69&&first[3]==35;
    const auto attack=isRage?viewer.Read():first;
    const bool matched=isRage&&first==Frame(69,rageBody)&&attack==ArenaAttackResult(viewer.worldId,monster,41);
    if(!matched){
        std::fprintf(stderr,"Blocking controlled provocation seed13, expected damage41/rage%u; first:",static_cast<unsigned>(rage));
        for(const auto byte:first)std::fprintf(stderr,"%02X",static_cast<unsigned>(byte));
        std::fprintf(stderr,"; attack:");
        for(const auto byte:attack)std::fprintf(stderr,"%02X",static_cast<unsigned>(byte));
        std::fputc('\n',stderr);
    }
    return CheckStep(matched,"provoke once and preserve the exact four-point private rage credit");
}

bool Visit(MonsterViewer& viewer,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,
           DWORD tick,std::uint32_t monster,bool blocked) {
    listener.SeedHandshake(blocked?26:3);
    Bytes result;AppendNumber(result,monster);AppendNumber(result,viewer.worldId);
    AppendNumber(result,blocked?0:25,2);result.insert(result.end(),{0,0,static_cast<std::uint8_t>(blocked?4:1)});
    return VisitFixtureMonsterAi(waitLoop,wake,tick)&&CheckStep(viewer.Read()==Frame(62,result),
        blocked?"block the normal rank2 incoming attack with zero HP loss":"take exactly25 damage without eligible blocking equipment");
}

bool Logout(MonsterViewer& viewer,SOCKET auth,mainsvrt::CClientListener& listener) {
    return CheckStep(shutdown(viewer.client.value,SD_SEND)==0&&
        (auth==INVALID_SOCKET||CheckAuthLogout(auth,viewer.sessionId,"release learned blocking account",uid))&&
        SocketEnded(viewer.client.value)&&listener.WorldPopulation()==0,"save and retire the learned-block resident");
}
} // namespace block_live

bool DriveLiveLearnedBlocking(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,const std::function<bool()>& finishProgressionBeforeCombat,
    const std::function<bool()>& finishBeforeReload) {
    MonsterViewer owner{"BlockFixture","blockacct",block_live::pid,block_live::uid,true,31,block_live::swordIndex};
    owner.x=block_live::ownerX;owner.y=block_live::ownerY;owner.z=0;
    fixtureWaitClock.Pause();
    if(!block_live::Load(port,auth,owner,false)||!block_live::Enter(owner,false))return false;
    ArenaMonster monster{block_live::monsterIndex,block_live::monsterX,block_live::ownerY,653};
    auto entered=owner.Read();const bool generated=entered.size()>=3&&entered[2]==51;
    if(generated){
        const bool bound=CheckArenaMonsterCreate(entered,monster);
        if(!bound){
            std::fprintf(stderr,"Blocking earlier generation frame:");
            for(const auto byte:entered)std::fprintf(stderr,"%02X",static_cast<unsigned>(byte));
            std::fputc('\n',stderr);
        }
        if(!CheckStep(bound,"bind a blocking monster generated by an earlier fixture"))return false;
        entered=owner.Read();
    }
    if(!CheckStep(entered==Frame(28,Bytes{0}),"enter the learned-block arena")||!block_live::Learn(owner)||!finishProgressionBeforeCombat()||!block_live::Wear(owner,true))return false;
    const auto origin=fixtureWaitClock.Read();const DWORD before=fixtureChatTick.load();
    const DWORD attackStart=(std::max)(before+1000,monsterExperienceStartTick);
    if(!AdvanceFixtureTimers(waitLoop,wake,origin+1100,before)||
       !AdvanceFixtureTimers(waitLoop,wake,origin+2102,attackStart)||
       (!generated&&!CheckStep(CheckArenaMonsterCreate(owner.Read(),monster),"generate a level31 fixed25 attacker")))return false;
    // Generation already advanced the player callback to attackStart; do not rewind the attack clock.
    fixtureChatTick.store(attackStart);
    if(!block_live::Provoke(owner,listener,monster.id,4)||
       !block_live::Visit(owner,listener,waitLoop,wake,attackStart,monster.id,true)||
       !CheckStep(owner.Send(27,{})&&owner.Read()==Frame(93,Bytes{1}),"keep block-only exit permission unchanged")||
       !block_live::Wear(owner,false)||
       !block_live::Visit(owner,listener,waitLoop,wake,attackStart+900,monster.id,false)||
       !block_live::Wear(owner,true)||
       !block_live::Visit(owner,listener,waitLoop,wake,attackStart+1800,monster.id,true)||
       !block_live::Logout(owner,auth,listener)||
       !VisitFixtureMonsterAi(waitLoop,wake,attackStart+1800)||!finishBeforeReload())return false;
    MonsterViewer returned{"BlockFixture","blockacct",block_live::pid,block_live::uid,true,31,block_live::swordIndex};
    returned.x=block_live::ownerX;returned.y=block_live::ownerY;returned.z=0;
    if(!block_live::Load(port,auth,returned,true)||!block_live::Enter(returned,true)||
       !CheckStep(returned.worldId!=owner.worldId&&returned.Read()==FixtureMonsterCreate(block_live::monsterIndex,monster.id,
            block_live::monsterX,612,1,0x2000,block_live::ownerY,653)&&returned.Read()==Frame(28,Bytes{0}),
            "reenter with persisted rank2, SU2 and worn shield beside the same surviving monster"))return false;
    fixtureChatTick.store(attackStart+2699);
    return block_live::Provoke(returned,listener,monster.id,8)&&
        block_live::Visit(returned,listener,waitLoop,wake,attackStart+2700,monster.id,true)&&
        block_live::Wear(returned,false)&&block_live::Logout(returned,auth,listener);
}
