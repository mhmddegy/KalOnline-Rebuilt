#pragma once

namespace cocoon_sql_session {
Bytes Id(std::uint32_t value) { Bytes b; AppendNumber(b,value); return b; }
Bytes Property(unsigned property,int attribute,std::initializer_list<unsigned> words) {
    Bytes b{static_cast<std::uint8_t>(property)};
    if(attribute>=0)b.push_back(static_cast<std::uint8_t>(attribute));
    for(const auto word:words)AppendNumber(b,word,2);
    return Frame(69,b);
}
Bytes Inventory(bool worn) {
    Bytes b{1}; AppendNumber(b,6000); AppendNumber(b,60190,2); b.push_back(0);
    AppendNumber(b,worn?33:32); AppendNumber(b,1234); b.push_back(11); b.insert(b.end(),10,0);
    return Frame(4,b);
}
Bytes Snapshot(bool worn) {
    Bytes b{1,0,0,0,0};
    if(worn)b.insert(b.end(),{66,4,1,1,7}); else b.insert(b.end(),{60,1,1,1,5});
    for(const auto word:{808u,worn?811u:808u,461u,461u,worn?18u:16u,worn?2u:1u,0u})AppendNumber(b,word,2);
    b.insert(b.end(),9,0);
    for(const auto word:{worn?50u:48u,worn?74u:71u,65532u,65533u,0u,0u})AppendNumber(b,word,2);
    // Grade11 grants health4, so all five health-derived resistances remain zero.
    b.insert(b.end(),{0,0,0,0,0}); AppendNumber(b,200000);
    return Frame(66,b);
}
bool WearNotices(MonsterViewer& v) {
    return CheckStep(v.Read()==Property(0,66,{18,50,74})&&v.Read()==Property(1,4,{808,811,0})&&
        v.Read()==Property(4,7,{18,2,50,74}),"complete grade11 wear projection");
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& v,bool worn) {
    const bool scriptedAuth=auth!=INVALID_SOCKET;
    if(!NegotiateClient(v.client,port,v.row))return false;v.requestRow=v.row;
    if(!v.Send(2,LoginCredentials(v.login,scriptedAuth?"fixturepass":"secret")))return false;
    if(scriptedAuth){const auto login=ReadFrame(auth);v.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!v.sessionId||!SendFrame(auth,LoginResultFrame(v.sessionId,1,v.uid)))return false;}
    auto roster=Id(v.pid);AppendText(roster,v.name);roster.insert(roster.end(),{0,40,0,0,0,0,60,1,1,1,5,4,7,static_cast<std::uint8_t>(worn)});
    if(worn)AppendNumber(roster,60190,2);
    auto selected=Id(v.pid);AppendNumber(selected,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,v.client.value,v.row,v.sessionId,v.uid,roster,nullptr,scriptedAuth?expiration:0)||!v.Send(10,selected))return false;
    if(worn&&!WearNotices(v))return false;
    const auto inventory=v.Read();
    if(!CheckStep(inventory==Inventory(worn),"load exact cocoon item")){
        std::fputs("Cocoon inventory actual:",stderr);
        for(const auto byte:inventory)std::fprintf(stderr,"%02X",byte);
        std::fputc('\n',stderr);return false;
    }
    const auto snapshot=v.Read();
    if(!CheckStep(snapshot==Snapshot(worn),"load exact cocoon properties")){
        std::fputs("Cocoon properties actual:",stderr);
        for(const auto byte:snapshot)std::fprintf(stderr,"%02X",byte);
        std::fputs("\nCocoon properties expected:",stderr);
        for(const auto byte:Snapshot(worn))std::fprintf(stderr,"%02X",byte);
        std::fputc('\n',stderr);return false;
    }
    const auto position=v.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==49152&&ReadNumber(position,9)==7168&&v.Read()==Frame(22,{0,0}),"load cocoon position");
}
bool Logout(MonsterViewer& v,SOCKET auth) {
    return CheckStep(shutdown(v.client.value,SD_SEND)==0,"retire cocoon client")&&
        (auth==INVALID_SOCKET||CheckAuthLogout(auth,v.sessionId,"cocoon Auth logout",v.uid))&&CheckStep(SocketEnded(v.client.value),"cocoon socket retired");
}
bool Drive(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& drain) {
    fixtureWaitClock.Pause();
    MonsterViewer owner{"MagePvpA","mpvpaccta",8221,9140,false,40};owner.x=49152;owner.y=7168;owner.z=0;
    if(!Load(port,auth,owner,false))return false;
    const SceneAppearance appearance{0,4,7};
    if(!owner.Send(11,{1,0,0,0,0})||!CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,49152,&appearance,0,0,7168))return false;
    const auto entry=owner.Read();
    if(!CheckStep(entry==Frame(28,{0}),"enter cocoon world")){
        std::fputs("Cocoon entry actual:",stderr);
        for(const auto byte:entry)std::fprintf(stderr,"%02X",byte);
        std::fputc('\n',stderr);return false;
    }
    // The original cocoon parity case sends an unarmed attack request here.
    // It clears entry protection before the later general-state projection.
    if(!owner.Send(15,{0,0,0,0,0}))return false;
    if(!owner.Send(65,Id(6000))||!WearNotices(owner))return false;
    auto wear=Id(owner.worldId);AppendNumber(wear,6000);AppendNumber(wear,60190,2);
    if(!CheckStep(owner.Read()==Frame(5,wear),"wear owned cocoon")||!owner.Send(82,{0,1}))return false;
    auto prep=Id(owner.worldId);prep.insert(prep.end(),{12,1});
    if(!CheckStep(owner.Read()==Frame(61,prep),"prepare tier1 cocoon")||!owner.Send(82,{1,1}))return false;
    auto move=Id(owner.worldId);move.push_back(32);AppendNumber(move,30,2);
    auto active=Id(owner.worldId);active.insert(active.end(),{13,1});
    if(!CheckStep(owner.Read()==Frame(72,move)&&owner.Read()==Frame(61,active),"activate cocoon form")||!owner.Send(82,{2,255}))return false;
    move=Id(owner.worldId);move.push_back(32);AppendNumber(move,0,2);
    auto state=Id(owner.worldId);AppendNumber(state,0);
    const auto exitFirst=owner.Read();
    if(!CheckStep(exitFirst==Frame(72,move),"exit cocoon movement")){
        std::fputs("Cocoon exit first actual:",stderr);
        for(const auto byte:exitFirst)std::fprintf(stderr,"%02X",byte);
        std::fputc('\n',stderr);return false;
    }
    const auto exitSecond=owner.Read();
    if(!CheckStep(exitSecond==Frame(46,state),"exit cocoon state")){
        std::fputs("Cocoon exit second actual:",stderr);
        for(const auto byte:exitSecond)std::fprintf(stderr,"%02X",byte);
        std::fputc('\n',stderr);return false;
    }
    if(!Logout(owner,auth)||!drain())return false;
    MonsterViewer reload{"MagePvpA","mpvpaccta",8221,9140,false,40};reload.x=49152;reload.y=7168;reload.z=0;
    return Load(port,auth,reload,true)&&Logout(reload,auth)&&CheckStep(listener.WorldPopulation()==0,"cold load worn cocoon without world placement");
}
}
