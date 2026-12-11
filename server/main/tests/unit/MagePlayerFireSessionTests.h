#pragma once

namespace mage_player_session {
constexpr std::uint32_t firstUid=9140,firstPid=8221,wandIid=6000,stockIid=6001,x=49152,y=7168;
constexpr std::uint16_t wandIndex=60170,stockIndex=60171;
Bytes Id(std::uint32_t n){Bytes b;AppendNumber(b,n);return b;}
Bytes Word(unsigned property,unsigned value){Bytes b{static_cast<std::uint8_t>(property)};AppendNumber(b,value,2);return Frame(69,b);}
WorldFixtureStats Stats(bool caster,unsigned hp=271,unsigned mp=213,unsigned su=1,bool resistance=false){
    WorldFixtureStats s{static_cast<std::uint16_t>(hp),static_cast<std::uint16_t>(mp),static_cast<std::uint8_t>(caster?1:60),5};
    s.specialty=caster?1:0;s.skillPoints=static_cast<std::uint16_t>(caster?su:0);s.intelligence=static_cast<std::uint8_t>(caster?60:(resistance?100:1));return s;
}
Bytes Wand(bool database){
    Bytes b;if(database){AppendNumber(b,wandIndex,2);AppendNumber(b,wandIid);}else{AppendNumber(b,wandIid);AppendNumber(b,wandIndex,2);}
    b.push_back(0);AppendNumber(b,1);AppendNumber(b,1);b.insert(b.end(),{100,99,197,0,0,0,0,0,0,0,0});return b;
}
WorldFixtureLoad Inventory(bool caster,bool learned,bool stock=false){
    WorldFixtureLoad v;v.verifyEquipment=true;
    if(caster){const auto db=Wand(true),client=Wand(false);v.databaseRows={1};v.clientRows={1};
        v.databaseRows.insert(v.databaseRows.end(),db.begin(),db.end());v.clientRows.insert(v.clientRows.end(),client.begin(),client.end());
        v.activationNotices={Frame(69,Bytes{28,100,0,100,0}),Word(17,1000)};if(learned)v.skills={1,2,2};}
    if(stock){AppendWorldFixtureGeneral(v,stockIid,stockIndex,3);v.databaseRows[1+17]=197;}
    return v;
}
Bytes Snapshot(bool caster,const WorldFixtureStats& s,unsigned role){
    Bytes b{s.specialty,0,static_cast<std::uint8_t>(role)};AppendNumber(b,0,2);b.insert(b.end(),{s.strength,1,s.intelligence,1,5});
    for(auto n:{s.hp,std::uint16_t{271},s.mp,std::uint16_t{213},std::uint16_t(caster?0:16),std::uint16_t{1},std::uint16_t{0}})AppendNumber(b,n,2);
    b.insert(b.end(),9,0);const auto minMagic=caster?100:(7*int(s.intelligence)-20)/12-3,maxMagic=caster?100:7*int(s.intelligence)/12-3;
    for(auto n:{caster?5:26,caster?9:40,minMagic,maxMagic,0,int(s.skillPoints)})AppendNumber(b,static_cast<std::uint16_t>(n),2);
    const auto res=static_cast<std::uint8_t>(s.intelligence/9);b.insert(b.end(),{res,res,res,0,0});AppendNumber(b,0);return Frame(66,b);
}
bool Load(std::uint16_t port,SOCKET auth,SOCKET database,MonsterViewer& v,const WorldFixtureStats& stats,
          bool learned,bool stock=false,unsigned role=0,bool markers=false){
    const bool scriptedAuth=auth!=INVALID_SOCKET,scriptedData=database!=INVALID_SOCKET;
    if(!NegotiateClient(v.client,port,v.row))return false;v.requestRow=v.row;
    if(!v.Send(2,LoginCredentials(v.login,scriptedAuth?"fixturepass":"secret")))return false;
    if(scriptedAuth){auto login=ReadFrame(auth);v.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!v.sessionId||!SendFrame(auth,LoginResultFrame(v.sessionId,1,v.uid)))return false;}
    auto roster=Id(v.pid);AppendText(roster,v.name);roster.insert(roster.end(),{v.characterClass,9,0,0,0,0,stats.strength,1,stats.intelligence,1,5,0,0,static_cast<std::uint8_t>(v.armed)});
    if(v.armed)AppendNumber(roster,wandIndex,2);
    auto selected=Id(v.pid);AppendNumber(selected,0);
    if(!CheckCharacterRoster(database,v.client.value,v.row,v.sessionId,v.uid,roster,nullptr,scriptedAuth?expiration:0)||!v.Send(10,selected))return false;
    auto inv=Inventory(v.armed,learned,stock);
    if(scriptedData){
        if(!CheckCharacterLoadRequest(ReadFrame(database),v.sessionId,v.pid,v.uid))return false;
        auto load=Id(v.sessionId);load.insert(load.end(),{1,0});AppendText(load,v.name);load.insert(load.end(),{v.characterClass,stats.specialty,9});
        load.insert(load.end(),14,0);load.insert(load.end(),{static_cast<std::uint8_t>(role),stats.strength,1,stats.intelligence,1,5});
        AppendNumber(load,stats.hp,2);AppendNumber(load,stats.mp,2);AppendNumber(load,0,2);AppendNumber(load,stats.skillPoints,2);load.insert(load.end(),{0,0});
        AppendNumber(load,v.x);AppendNumber(load,v.y);load.insert(load.end(),11,0);
        load.insert(load.end(),inv.skills.begin(),inv.skills.end());load.insert(load.end(),inv.databaseRows.begin(),inv.databaseRows.end());load.insert(load.end(),{0,0,0});
        load.push_back(markers?2:0);if(markers)for(auto type:{65u,67u}){load.push_back(static_cast<std::uint8_t>(type));AppendNumber(load,600);}AppendNumber(load,0);
        if(!SendFrame(database,Frame(4,load)))return false;
    }
    if(learned&&v.armed&&!CheckStep(v.Read()==Frame(16,{1,2,2}),"load Fire2 rank before equipment"))return false;
    if(v.armed)for(const auto& packet:inv.activationNotices)if(!CheckStep(v.Read()==packet,"load exact neutral wand properties"))return false;
    if(!CheckStep(v.Read()==Frame(4,inv.clientRows)&&v.Read()==Snapshot(v.armed,stats,role),"load full mage-player inventory and properties"))return false;
    const auto position=v.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==v.x&&ReadNumber(position,9)==v.y&&v.Read()==Frame(22,{0,0}),"load bounded mage-player calendar and point");
}
bool Enter(MonsterViewer& v,SOCKET db,MonsterViewer* peer=nullptr,unsigned selfState=0,unsigned peerState=0x2000,unsigned peerDirection=1){
    const auto appearance=v.WorldAppearance();
    if(!v.Send(11,{1,0,0,0,0})||!CheckSelfScene(v.client.value,v.row,false,v.worldId,v.name,v.x,&appearance,v.Weapon(),selfState,v.y))return false;
    if(peer&&!CheckStep(v.Read()==PlayerScene(peer->worldId,peer->name,peer->WorldAppearance(),peer->x,peer->z,peerState,false,
        static_cast<std::uint16_t>(peerDirection),peer->Weapon(),peer->y),"see complete existing mage-player peer"))return false;
    if(!CheckStep(v.Read()==Frame(28,{0}),"complete mage-player normal entry"))return false;
    if(db!=INVALID_SOCKET){auto lookup=Id(v.worldId);AppendNumber(lookup,v.pid);if(!CheckStep(ReadFrame(db)==Frame(70,lookup),"load mage-player destinations"))return false;}
    return !peer||CheckStep(peer->Read()==PlayerScene(v.worldId,v.name,v.WorldAppearance(),v.x,0,selfState,false,1,v.Weapon(),v.y),"publish new mage-player entrant");
}
bool Quiet(MonsterViewer& a,MonsterViewer& b,SOCKET db,unsigned victimPermit=1){return GroundViewerQuiet(a)&&b.Send(27,{})&&CheckStep(b.Read()==Frame(93,Bytes{static_cast<std::uint8_t>(victimPermit)}),"exact victim damage exit permission")&&(db==INVALID_SOCKET||SocketsQuiet(db));}
bool Pk(MonsterViewer& a,MonsterViewer& b,bool enabled){
    if(!a.Send(51,Id((15050u<<16)|(enabled?1u:2u))))return false;
    auto packet=Id(a.worldId);AppendNumber(packet,enabled?256:0);
    return CheckStep(a.Read()==Frame(46,packet)&&b.Read()==Frame(46,packet)&&a.Read()==Frame(74,Id(enabled?75701:75702)),"produce exact authored PK state without guessing permission");
}
Bytes Request(std::uint32_t target){Bytes b{2,0};AppendNumber(b,target);return b;}
bool Abort(MonsterViewer& a,MonsterViewer& b,std::uint32_t target){auto packet=Id(a.worldId);packet.push_back(0);return a.Send(16,Request(target))&&
    CheckStep(a.Read()==Frame(61,packet)&&b.Read()==Frame(61,packet),"Fire abort preserves MP/deadlines before eligibility");}
bool Prepare(MonsterViewer& a,MonsterViewer& b){auto request=Bytes{2};AppendNumber(request,b.worldId);auto packet=Id(a.worldId);packet.insert(packet.end(),{5,2});AppendNumber(packet,b.worldId);
    return a.Send(43,request)&&CheckStep(a.Read()==Frame(61,packet)&&b.Read()==Frame(61,packet),"normal learned Fire preparation");}
Bytes Save(const MonsterViewer& v,const WorldFixtureStats& s,unsigned role){
    auto b=Id(v.pid);b.insert(b.end(),{9,s.specialty,0,0});b.insert(b.end(),8,0);b.insert(b.end(),{static_cast<std::uint8_t>(role),s.strength,1,s.intelligence,1,5});
    AppendNumber(b,s.hp,2);AppendNumber(b,s.mp,2);AppendNumber(b,0,2);AppendNumber(b,s.skillPoints,2);b.insert(b.end(),{0,0});AppendNumber(b,v.x);AppendNumber(b,v.y);AppendNumber(b,v.z);AppendNumber(b,0);b.push_back(0);return Frame(2,b);
}
Bytes Marker(const MonsterViewer& v,unsigned type,unsigned mode){auto b=Id(v.pid);b.push_back(static_cast<std::uint8_t>(type));AppendNumber(b,mode==1?0:600);b.push_back(static_cast<std::uint8_t>(mode));return Frame(25,b);}
bool Logout(MonsterViewer& v,SOCKET auth,SOCKET db,const WorldFixtureStats& stats,unsigned role,MonsterViewer* peer=nullptr,bool ko=false,bool loadedOnly=false){
    if(!CheckStep(shutdown(v.client.value,SD_SEND)==0,"retire mage-player transport"))return false;
    if(db!=INVALID_SOCKET&&!loadedOnly){
        if(ko)for(auto type:{65u,67u})if(!CheckStep(ReadFrame(db)==Marker(v,type,0),"insert65/67 before KO save"))return false;
        if(!CheckStep(ReadFrame(db)==Save(v,stats,role),"exact full mage-player save"))return false;
        if(ko)for(auto type:{67u,65u})if(!CheckStep(ReadFrame(db)==Marker(v,type,2),"save67/65 head order after KO full save"))return false;
    }
    return (!peer||CheckStep(peer->Read()==Frame(55,Id(v.worldId)),"remove retired mage-player peer"))&&
        (auth==INVALID_SOCKET||CheckAuthLogout(auth,v.sessionId,"mage-player Auth logout",v.uid))&&CheckStep(SocketEnded(v.client.value),"mage-player socket retired");
}
}

namespace mage_player_session {
bool OpenShop(MonsterViewer& a,MonsterViewer& b,SOCKET db){
    Bytes title{2};AppendText(title,"Mage stall");Bytes stock{0};AppendNumber(stock,stockIid);AppendNumber(stock,3);AppendNumber(stock,9);
    if(!b.Send(58,title)||!b.Send(58,stock)||!Quiet(a,b,db,0)||!b.Send(67,{7}))return false;
    auto open=Id(b.worldId);open.insert(open.end(),{11,7});AppendText(open,"Mage stall");
    return CheckStep(a.Read()==Frame(61,open)&&b.Read()==Frame(61,open),"open actual stock shop immediately before lethal Fire");
}
bool Cast(MonsterViewer& a,MonsterViewer& b,mainsvrt::CClientListener& listener,SOCKET db,std::uint32_t tick,
          unsigned loss,unsigned mp,bool lethal=false,bool shop=false){
    fixtureChatTick.store(tick);listener.SeedHandshake(3);
    if(!a.Send(16,Request(b.worldId)))return false;
    if(lethal){
        auto killed=Bytes{3};AppendNumber(killed,a.worldId);
        if(!CheckStep(b.Read()==Frame(95,killed),"private PK victim notification precedes public death and caster debit"))return false;
        if(shop){auto close=Id(b.worldId);close.insert(close.end(),{11,0,0});
            if(!CheckStep(a.Read()==Frame(61,close)&&b.Read()==Frame(61,close),"Fire KO closes actual shop before death"))return false;}
        auto death=Id(b.worldId);death.push_back(9);
        if(!CheckStep(a.Read()==Frame(61,death)&&b.Read()==Frame(61,death),"player Fire death precedes MP and result"))return false;
    }
    auto result=Bytes{2};AppendNumber(result,a.worldId);AppendNumber(result,b.worldId);result.insert(result.end(),{1,2});
    AppendNumber(result,loss,2);AppendNumber(result,0,2);result.push_back(loss?1:0);
    return CheckStep(a.Read()==Word(8,mp)&&a.Read()==Frame(63,result)&&b.Read()==Frame(63,result)&&
        (db==INVALID_SOCKET||SocketsQuiet(db)),"caster MP then complete matching Fire result, no monster Rage or combat Data write");
}
bool Revive(MonsterViewer& a,MonsterViewer& b,SOCKET db,bool loadedMarkers){
    if(!b.Send(37,{})||!CheckStep(b.Read()==Word(7,271)&&b.Read()==Word(8,213)&&
        b.Read()==Frame(69,Bytes{25,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}),"LV9 revival HP/MP then zero-balance experience notice"))return false;
    const auto offer=b.Read();
    const auto rx=offer.size()==17?ReadNumber(offer,4):0,ry=offer.size()==17?ReadNumber(offer,8):0;
    if(!CheckStep(offer.size()==17&&offer[2]==70&&offer[3]==0&&ReadNumber(offer,12)==16168&&offer[16]==0&&
        rx>=257298&&rx<=257362&&ry>=259358&&ry<=259422&&b.Read()==Frame(22,{0,0}),"bind actual bounded revival destination"))return false;
    if(db!=INVALID_SOCKET&&loadedMarkers)for(auto type:{67u,65u})if(!CheckStep(ReadFrame(db)==Marker(b,type,1),"remove loaded67 then65 before revival travel"))return false;
    if(!b.Send(18,{1,23,0,0,0})||!CheckStep(a.Read()==Frame(55,Id(b.worldId))&&
        b.Read()==Frame(46,[&]{auto body=Id(b.worldId);AppendNumber(body,0);return body;}()),"actual ACK removes old sight and clears KO/pending"))return false;
    b.x=rx;b.y=ry;b.z=23;return true;
}
}

bool DriveMagePlayerFire(std::uint16_t port,SOCKET auth,SOCKET db,mainsvrt::CClientListener& listener,FixtureWorld world){
    using namespace mage_player_session;
    fixtureWaitClock.Pause();
    const bool normal=world==FixtureWorld::MagePlayerFire,resistance=world==FixtureWorld::MagePlayerFireResistance,
        paced=world==FixtureWorld::MagePlayerFirePaced,funds=world==FixtureWorld::MagePlayerFireFunds,
        revive=world==FixtureWorld::MagePlayerFireRevive,shop=world==FixtureWorld::MagePlayerFireShop;
    const bool lethal=world==FixtureWorld::MagePlayerFireLethal||revive||shop;
    MonsterViewer a{"MagePvpA","mpvpaccta",firstPid,firstUid,true,9,wandIndex};a.characterClass=1;a.x=x;a.y=y;a.z=0;
    MonsterViewer b{"MagePvpB","mpvpacctb",firstPid+1,firstUid+1,false,9};b.characterClass=resistance?1:0;b.x=x+32;b.y=y;b.z=0;
    auto sa=Stats(true,271,213,normal?3:1),sb=Stats(false,271,213,0,resistance);
    if(!Load(port,auth,db,a,sa,!normal)||!a.Send(16,{2,0,0,0,0,0})||!Enter(a,db)||
       !Load(port,auth,db,b,sb,false,shop)||!Enter(b,db,&a)||!Quiet(a,b,db))return false;
    if(normal){
        if(!mage_fixture::Progress(a,db,false,2,1,2)||!mage_fixture::Progress(a,db,true,2,2,1))return false;
        sa.skillPoints=1;
    }
    auto unarmed=Bytes{0};AppendNumber(unarmed,a.worldId);
    if(!b.Send(15,unarmed)||!Quiet(a,b,db)||!Abort(a,b,b.worldId)||!Quiet(a,b,db)||!Pk(a,b,true)||!Prepare(a,b))return false;
    const auto start=fixtureChatTick.load()+2000;
    if(!Cast(a,b,listener,db,start,resistance?83:93,funds?13:206))return false;
    sa.mp=static_cast<std::uint16_t>(funds?13:206);sb.hp=static_cast<std::uint16_t>(resistance?188:178);
    if(paced){
        if(!Cast(a,b,listener,db,start,0,199)||!Cast(a,b,listener,db,start+1900,93,192))return false;
        sa.mp=192;sb.hp=85;
    }else if(funds){if(!Abort(a,b,b.worldId)||!Quiet(a,b,db,0))return false;}
    else if(lethal){
        if(!Cast(a,b,listener,db,start+1900,93,199))return false;
        if(shop&&!OpenShop(a,b,db))return false;
        if(!Cast(a,b,listener,db,start+3800,85,192,true,shop)||!Abort(a,b,b.worldId)||!Quiet(a,b,db,0))return false;
        sa.mp=192;sb.hp=0;
        if(shop){
            auto request=Bytes{0};AppendNumber(request,b.worldId);auto expected=Bytes{0};AppendNumber(expected,b.worldId);expected.insert(expected.end(),5,0);
            if(!a.Send(70,request)||!CheckStep(a.Read()==Frame(13,expected),"KO removes actual shop stock cache"))return false;
        }
    }
    if(!Pk(a,b,false))return false;
    if(lethal){
        if(revive){if(!Revive(a,b,db,false))return false;sb.hp=271;sb.mp=213;
            return Logout(b,auth,db,sb,0)&&Logout(a,auth,db,sa,3);}
        return Logout(b,auth,db,sb,0,&a,true)&&Logout(a,auth,db,sa,3);
    }
    if(!Logout(a,auth,db,sa,3,&b)||!Logout(b,auth,db,sb,0))return false;
    MonsterViewer reloaded{"MagePvpA","mpvpaccta",firstPid,firstUid,true,9,wandIndex};reloaded.characterClass=1;reloaded.x=x;reloaded.y=y;reloaded.z=0;
    return Load(port,auth,db,reloaded,sa,true,false,3)&&Logout(reloaded,auth,db,sa,3,nullptr,false,true)&&
        CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(db),"finish player Fire loaded-only role and MP reload");
}
