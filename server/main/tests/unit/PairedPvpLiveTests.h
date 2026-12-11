#pragma once

// Include after PlayerCombatLiveTests.h and the common timer/ground helpers.
// Real-peer SQL acceptance; registry visits use the existing controlled clock.
namespace paired_pvp_live {
constexpr std::uint32_t firstUid=9063,secondUid=9064,foreignUid=9472;
constexpr std::uint32_t firstPid=8144,secondPid=8145,foreignPid=8553,foreignIid=960039;
constexpr std::uint32_t firstX=19456,secondX=19488,foreignX=19520,y=7168;
constexpr std::uint32_t firstReadback=0x7fff1b00u,secondReadback=0x7fff1b01u,otherReadback=0x7fff1b02u,fence=0x7fff1b03u;
using player_combat_live::Id;
struct StageTrace {
    const char* stage="initialization";
    bool completed=false;
    void Mark(const char* next){stage=next;std::fprintf(stderr,"Paired PvP checkpoint BEGIN %s\n",stage);std::fflush(stderr);}
    ~StageTrace(){std::fprintf(stderr,"Paired PvP checkpoint %s %s\n",completed?"COMPLETE":"FAILED",stage);std::fflush(stderr);}
};
// Identical acceptance and one-byte blocking read to SocketEnded. On unexpected
// data only, inspect bytes already available without adding a read timeout/wait.
bool SocketEndedDiagnostic(SOCKET socket){
    char byte=0;const auto received=recv(socket,&byte,1,0);
    const auto error=received==SOCKET_ERROR?WSAGetLastError():0;
    std::fprintf(stderr,"Paired PvP closing recv=%d firstByte=%02X WSAError=%d\n",received,static_cast<unsigned>(static_cast<unsigned char>(byte)),error);
    if(received>0){
        u_long available=0;const auto queried=ioctlsocket(socket,FIONREAD,&available);
        std::fprintf(stderr,"Paired PvP unexpected closing bytes available=%lu query=%d\n",available,queried);
        if(queried==0&&available>=2){
            unsigned char tailHeader[2]{};
            const auto peeked=recv(socket,reinterpret_cast<char*>(tailHeader),sizeof tailHeader,MSG_PEEK);
            if(peeked==2){
                const auto length=static_cast<unsigned>(static_cast<unsigned char>(byte))|(static_cast<unsigned>(tailHeader[0])<<8);
                std::fprintf(stderr,"Paired PvP unexpected closing candidate length=%u opcode=%u\n",length,static_cast<unsigned>(tailHeader[1]));
                if(length>=3&&length-1<=available){
                    Bytes frame(length);frame.front()=static_cast<std::uint8_t>(byte);
                    const auto bodyRead=recv(socket,reinterpret_cast<char*>(frame.data()+1),static_cast<int>(length-1),MSG_PEEK);
                    std::fputs("Paired PvP unexpected closing complete available frame:",stderr);
                    for(int index=0;index<=bodyRead;++index)std::fprintf(stderr,"%02X",static_cast<unsigned>(frame[static_cast<std::size_t>(index)]));
                    std::fprintf(stderr," peekRead=%d\n",bodyRead);
                }
            }
        }
    }
    std::fflush(stderr);
    return received==0||(received==SOCKET_ERROR&&error==WSAECONNRESET);
}
std::uint32_t SwordIid(bool defeat){return defeat?5491u:5490u;}
std::uint16_t SwordIndex(bool defeat){return defeat?60066:60065;}
Bytes Inventory(bool first,bool defeat){
    Bytes rows{static_cast<std::uint8_t>(first?1:0)};
    if(first){AppendNumber(rows,SwordIid(defeat));AppendNumber(rows,SwordIndex(defeat),2);rows.push_back(0);
        AppendNumber(rows,1);AppendNumber(rows,1);rows.insert(rows.end(),{100,100,0,0,0,0,0,0,0,0,0});}
    return Frame(4,rows);
}
Bytes Snapshot(bool first,bool defeat,bool finished){
    auto frame=player_combat_live::Snapshot(first,false);
    if(first&&defeat){frame[36]=200;frame[37]=0;frame[38]=200;frame[39]=0;}
    // Header3 + role/specialty5 + base attributes5: currentHP is13..14;
    // maximumHP remains149 at15..16 after the HP0 persistent reload.
    if(!first&&defeat&&finished){frame[13]=0;frame[14]=0;}
    return frame;
}
bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* step){
    const auto actual=viewer.Read();
    if(actual!=expected){std::fprintf(stderr,"Paired PvP %s expected:",step);for(auto v:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(v));
        std::fputs(" actual:",stderr);for(auto v:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(v));std::fputc('\n',stderr);}
    return CheckStep(actual==expected,step);
}
Bytes State(const MonsterViewer& owner,std::uint32_t state){auto body=Id(owner.worldId);AppendNumber(body,state);return Frame(46,body);}
Bytes Terminal(std::uint8_t mode,const MonsterViewer& other){Bytes body{65,mode};AppendText(body,other.name);return Frame(68,body);}
Bytes Nearby(std::uint8_t mode,const MonsterViewer& first,const MonsterViewer& second){Bytes body{65,mode};AppendText(body,first.name);AppendText(body,second.name);return Frame(68,body);}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool first,bool defeat,bool finished=false){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials(first?"combataccta":"combatacctb",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve exact paired PvP account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-8);
    roster.insert(roster.end(),{60,1,1,1,5,4,7,static_cast<std::uint8_t>(first?1:0)});if(first)AppendNumber(roster,SwordIndex(defeat),2);
    auto select=Id(viewer.pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select))return false;
    if(first){Bytes physical{27};AppendNumber(physical,defeat?200:20,2);AppendNumber(physical,defeat?200:20,2);
        if(!Expect(viewer,Frame(69,Bytes{9,0xf8,3}),"paired exact loaded hit1016")||!Expect(viewer,Frame(69,physical),"paired authored physical interval")||
           !Expect(viewer,Frame(69,Bytes{17,0xe8,3}),"paired sword speed1000"))return false;}
    if(!Expect(viewer,Inventory(first,defeat),"paired complete inventory/version0")||!Expect(viewer,Snapshot(first,defeat,finished),"paired complete57-byte properties/HP0 reload"))return false;
    const auto pos=viewer.Read();return CheckStep(pos.size()==13&&pos[2]==27&&pos[3]<60&&pos[4]<24&&ReadNumber(pos,5)==viewer.x&&ReadNumber(pos,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"paired exact persisted position and map");
}
Bytes Scene(const MonsterViewer& owner,bool first,bool defeat,std::uint32_t state){
    return PlayerScene(owner.worldId,owner.name,SceneAppearance{0,4,7},owner.x,0,state,false,1,first?SwordIndex(defeat):0,y);
}
bool Enter(MonsterViewer& owner,bool first,bool defeat,MonsterViewer* peer=nullptr,std::uint32_t peerState=0x2000){
    const SceneAppearance appearance{0,4,7};
    if(!owner.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,owner.x,&appearance,first?SwordIndex(defeat):0,0,y))return false;
    return (!peer||Expect(owner,Scene(*peer,!first,defeat,peerState),"paired full existing peer scene"))&&
        Expect(owner,Frame(28,Bytes{0}),"paired ordinary entered reply")&&(!peer||Expect(*peer,Scene(owner,first,defeat,0),"paired entrant scene before entry protection"));
}
bool Request(MonsterViewer& first,MonsterViewer& second){return first.Send(80,Id(second.worldId))&&Expect(second,Frame(96,Id(first.worldId)),"paired target-only request96");}
bool Accept(MonsterViewer& first,MonsterViewer& second){
    Bytes answer{255};AppendNumber(answer,first.worldId);
    return second.Send(81,answer)&&Expect(second,State(second,128),"paired answer255 private46")&&Expect(first,State(first,128),"paired requester private46")&&
        Expect(second,Nearby(5,first,second),"paired answerer near65/5")&&Expect(first,Nearby(5,first,second),"paired requester near65/5");
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,unsigned participant,bool defeat){
    if(participant>2)return false;const bool first=participant==0,foreign=participant==2;const auto& p=profile.properties;
    const bool scalar=profile.name==(foreign?"PairForeign":first?"CombatFixtureA":"CombatFixtureB")&&!profile.characterClass&&profile.face==(foreign?6:4)&&profile.hair==(foreign?8:7)&&
        !profile.revivalId&&!profile.guildId&&!profile.guildAssociated&&!profile.guildTrailer.id&&!profile.guildTrailer.hasSnapshot&&p.level==2&&!p.specialty&&
        p.combatRole==(foreign?255:0)&&!p.contribution&&p.experience==(foreign?17u:0u)&&p.strength==60&&p.health==1&&p.intelligence==1&&p.wisdom==1&&p.dexterity==5&&
        p.currentHp==(foreign?77u:(!first&&defeat)?0u:149u)&&p.currentMp==(foreign?88u:157u)&&!p.propertyPoints&&p.skillPoints==(foreign?5:0)&&!p.killed&&!p.map&&
        p.x==(foreign?foreignX:first?firstX:secondX)&&p.y==y&&!p.z&&p.rage==(foreign?9u:0u);
    if(!scalar){std::fprintf(stderr,"Paired readback participant%u name%s HP%u MP%u role%d killed%u EXP%llu pos%u/%u/%u face%u hair%u\n",participant,profile.name.c_str(),p.currentHp,p.currentMp,p.combatRole,p.killed,static_cast<unsigned long long>(p.experience),p.x,p.y,p.z,static_cast<unsigned>(profile.face),static_cast<unsigned>(profile.hair));return false;}
    if(profile.GeneralState()||profile.transientState||!profile.stateMarkers.Empty()||profile.magicState||profile.extendedMagicState||profile.knockedOut||profile.revivalPending||profile.deleting||
       profile.pairedPvp.identifier||profile.pairedPvp.partner||profile.pairedPvp.partnerActorId||profile.pairedPvp.visits||profile.pairedPvp.terminating||
       !profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||profile.weapon.twoHandedItemId||
       profile.currencyItemId||profile.pendingMentorMoney||profile.modifiersActive||profile.ornament.occupancy||!profile.armorModifierCorrections.empty()||
       std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t id){return id!=0;})||profile.inventory.size()!=(foreign||first?1u:0u))return false;
    if(!first&&!foreign)return true;
    const auto& item=profile.inventory.front();const auto& w=item.weapon;
    return item.id==(foreign?foreignIid:SwordIid(defeat))&&item.index==(foreign?60065:SwordIndex(defeat))&&item.prefix==(foreign?7:0)&&item.prefixResolved==foreign&&
        item.info==(foreign?200u:1u)&&item.quantity==1&&item.version==(foreign?222:0)&&!item.currency&&!item.ornament&&!item.stackable&&!item.awaitingClaimReadback&&w.present&&!item.armor.present&&
        w.maximumEndurance==(foreign?13:100)&&w.currentEndurance==(foreign?12:100)&&w.extraAttack==(foreign?1:0)&&w.extraMagic==(foreign?2:0)&&w.extraDefense==(foreign?3:0)&&
        w.extraHit==(foreign?4:0)&&w.extraDodge==(foreign?1:0)&&w.protection==(foreign?6:0)&&w.upgradeLevel==(foreign?7:0)&&w.upgradeRate==(foreign?8:0);
}
} // namespace paired_pvp_live

bool DriveLivePairedPvp(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,mainsvrt::CIOWaitLoop& waitLoop,HANDLE wake,
    const std::function<bool()>& finishBeforeReload,const std::string& profile){
    namespace pair=paired_pvp_live;const bool defeat=profile=="defeat";
    pair::StageTrace trace;
    if(!CheckStep(defeat||profile=="lifecycle","choose independent paired PvP SQL profile"))return false;
    fixtureWaitClock.Pause();ULONGLONG wait=fixtureWaitClock.Read();DWORD tick=fixtureChatTick.load();
    const auto advance=[&](DWORD elapsed){wait+=elapsed;tick+=elapsed;return AdvanceFixtureTimers(waitLoop,wake,wait,tick);};
    MonsterViewer first{"CombatFixtureA","combataccta",pair::firstPid,pair::firstUid,false,2};first.x=pair::firstX;first.y=pair::y;first.z=0;
    MonsterViewer second{"CombatFixtureB","combatacctb",pair::secondPid,pair::secondUid,false,2};second.x=pair::secondX;second.y=pair::y;second.z=0;
    trace.Mark("load and enter both actors; quiet nonPK attacks; attack-clock barrier");
    if(!pair::Load(port,auth,first,true,defeat)||!pair::Enter(first,true,defeat)||!pair::Load(port,auth,second,false,defeat)||!pair::Enter(second,false,defeat,&first)||
       !player_combat_live::Attack(first,second)||!player_combat_live::Fence(first,1)||!player_combat_live::Fence(second,1)||
       !player_combat_live::Attack(second,first)||!player_combat_live::Fence(first,1)||!player_combat_live::Fence(second,1)||!advance(1100))return false;
    if(!defeat){
        trace.Mark("request and decline; both quiet fences");
        Bytes no{0};AppendNumber(no,first.worldId);
        if(!pair::Request(first,second)||!second.Send(81,no))return false;
        Bytes declined{64};AppendText(declined,second.name);
        if(!pair::Expect(first,Frame(68,declined),"paired decline only requester64")||!player_combat_live::Fence(first,1)||!player_combat_live::Fence(second,1))return false;
    }
    trace.Mark("fresh request and answer255; both private46 and nearby5");
    if(!pair::Request(first,second)||!pair::Accept(first,second))return false;
    if(!defeat){
        for(const auto remaining:{3,2,1}){
            trace.Mark(remaining==3?"countdown3":remaining==2?"countdown2":"countdown1");
            Bytes a{65,0},b{65,0};AppendText(a,second.name);a.push_back(static_cast<std::uint8_t>(remaining));AppendText(b,first.name);b.push_back(static_cast<std::uint8_t>(remaining));
            if(!advance(1001)||!pair::Expect(first,Frame(68,a),"paired first countdown3/2/1")||!pair::Expect(second,Frame(68,b),"paired second countdown3/2/1"))return false;
        }
        Bytes a{65,1},b{65,1};AppendNumber(a,second.worldId);AppendNumber(b,first.worldId);
        trace.Mark("paired start and requester quiet fence");
        if(!advance(1001)||!pair::Expect(first,Frame(68,a),"paired first start")||!pair::Expect(second,Frame(68,b),"paired second start")||!player_combat_live::Fence(first,1))return false;
        trace.Mark("requester FIN and strict closing SocketEnded");
        if(!CheckStep(shutdown(first.client.value,SD_SEND)==0,"paired requester FIN")||!pair::SocketEndedDiagnostic(first.client.value))return false;
        trace.Mark("requester Auth retirement and survivor terminal/removal/quiet46");
        if((auth!=INVALID_SOCKET&&!CheckAuthLogout(auth,first.sessionId,"paired requester account retired",first.uid))||
           !pair::Expect(second,pair::Terminal(2,first),"paired survivor terminal2")||!pair::Expect(second,pair::Nearby(6,first,second),"paired survivor nearby6")||
           !pair::Expect(second,Frame(55,pair::Id(first.worldId)),"paired retired requester scene55")||!advance(1001)||
           !pair::Expect(second,pair::State(second,0),"paired next-visit survivor quiet46 slot3")||!player_combat_live::Fence(second,1))return false;
        // The lifecycle's persisted scalar state is unchanged on both reads.
        // Drain/read the first save before the ordinary entered reselection,
        // then repeat after all three saves before the final loaded-only check.
        trace.Mark("first full save fence and all three persisted diagnostic readbacks");
        if(!finishBeforeReload())return false;
        MonsterViewer again{"CombatFixtureA","combataccta",pair::firstPid,pair::firstUid,false,2};again.x=pair::firstX;again.y=pair::y;again.z=0;
        trace.Mark("ordinary entered requester reselection and both remaining retirements");
        if(!pair::Load(port,auth,again,true,false)||!pair::Enter(again,true,false,&second,0)||!player_combat_live::Fence(again,1)||!player_combat_live::Fence(second,1)||
           !player_combat_live::Logout(again,auth,&second)||!player_combat_live::Logout(second,auth))return false;
    }else{
        trace.Mark("prestart lethal attack, exact terminal/death/revive and retirement");
        Bytes death=pair::Id(second.worldId);death.push_back(9);
        Bytes result=pair::Id(first.worldId);AppendNumber(result,second.worldId);AppendNumber(result,149,2);AppendNumber(result,0,2);result.push_back(1);
        if(!player_combat_live::Attack(first,second)||
           !pair::Expect(second,pair::Terminal(3,first),"paired prestart victim terminal3")||!pair::Expect(second,pair::Nearby(6,second,first),"paired victim nearby6")||
           !pair::Expect(second,pair::State(second,2),"paired victim private KO2")||!pair::Expect(second,Frame(61,death),"paired victim death9")||!pair::Expect(second,Frame(62,result),"paired victim full62 clipped149")||
           !pair::Expect(first,pair::Terminal(2,second),"paired attacker terminal2 without PK95")||!pair::Expect(first,pair::Nearby(6,second,first),"paired attacker nearby6")||
           !pair::Expect(first,Frame(61,death),"paired attacker sees death9")||!pair::Expect(first,Frame(62,result),"paired attacker full62 clipped149")||
           !advance(1001)||!pair::Expect(first,pair::State(first,0),"paired attacker next-visit quiet46")||!second.Send(37,{})||
           !pair::Expect(second,pair::State(second,0),"paired special37 clearsKO without refillingHP")||!pair::Expect(first,pair::State(second,0),"paired special37 ordinary sight46")||
           !player_combat_live::Fence(second,0)||!player_combat_live::Fence(first,1)||!player_combat_live::Logout(second,auth,&first)||!player_combat_live::Logout(first,auth))return false;
    }
    trace.Mark("final save fences and full owned/foreign diagnostic readbacks");
    if(!finishBeforeReload())return false;
    const bool reloadFirst=!defeat;
    MonsterViewer reload{reloadFirst?"CombatFixtureA":"CombatFixtureB",reloadFirst?"combataccta":"combatacctb",reloadFirst?pair::firstPid:pair::secondPid,reloadFirst?pair::firstUid:pair::secondUid,false,2};
    reload.x=reloadFirst?pair::firstX:pair::secondX;reload.y=pair::y;reload.z=0;
    trace.Mark("actual loaded-only persistent reload, Auth retirement and no extra entered save");
    const bool verified=pair::Load(port,auth,reload,reloadFirst,defeat,true)&&player_combat_live::Logout(reload,auth)&&
        CheckStep(listener.WorldPopulation()==0,"paired final loaded-only reload adds no entered save or marker");
    trace.completed=verified;return verified;
}
