#pragma once
bool DriveLiveMagePlayerFire(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishKoBeforeReload,
    const std::function<bool()>& finishVictimBeforeCasterSave,
    const std::function<bool(std::uint32_t,std::uint32_t,std::uint32_t)>& finishFinalSaves){
    using namespace mage_player_session;
    fixtureWaitClock.Pause();
    MonsterViewer a{"MagePvpA","mpvpaccta",firstPid,firstUid,true,9,wandIndex};a.characterClass=1;a.x=x;a.y=y;a.z=0;
    MonsterViewer b{"MagePvpB","mpvpacctb",firstPid+1,firstUid+1,false,9};b.x=x+32;b.y=y;b.z=0;
    auto sa=Stats(true,271,213,3),sb=Stats(false,271,213,0);
    if(!Load(port,auth,INVALID_SOCKET,a,sa,false)||!Enter(a,INVALID_SOCKET)||
       !Load(port,auth,INVALID_SOCKET,b,sb,false,true)||!Enter(b,INVALID_SOCKET,&a)||!Quiet(a,b,INVALID_SOCKET))return false;
    for(const bool upgrade:{false,true}){
        if(!a.Send(upgrade?42:41,{2})||!CheckStep(a.Read()==Word(24,upgrade?1:2)&&
            a.Read()==Frame(81,Bytes{2,static_cast<std::uint8_t>(upgrade?2:1)}),"learn and upgrade Fire through normal client requests"))return false;
    }
    auto unarmed=Bytes{0};AppendNumber(unarmed,a.worldId);
    if(!b.Send(15,unarmed)||!Quiet(a,b,INVALID_SOCKET)||!Abort(a,b,b.worldId)||!Pk(a,b,true)||!Prepare(a,b))return false;
    const auto start=fixtureChatTick.load()+2000;
    if(!Cast(a,b,listener,INVALID_SOCKET,start,93,206)||!Cast(a,b,listener,INVALID_SOCKET,start+1900,93,199)||
       !OpenShop(a,b,INVALID_SOCKET)||!Cast(a,b,listener,INVALID_SOCKET,start+3800,85,192,true,true)||
       !Abort(a,b,b.worldId)||!Pk(a,b,false))return false;
    sb.hp=0;sa.mp=192;sa.skillPoints=1;
    if(!Logout(b,auth,INVALID_SOCKET,sb,0,&a,true)||!finishKoBeforeReload())return false;
    MonsterViewer reloaded{"MagePvpB","mpvpacctb",firstPid+1,firstUid+1,false,9};reloaded.x=x+32;reloaded.y=y;reloaded.z=0;
    if(!Load(port,auth,INVALID_SOCKET,reloaded,sb,false,true)||!Enter(reloaded,INVALID_SOCKET,&a,2,0,0x2000)||
       !Revive(a,reloaded,INVALID_SOCKET,true))return false;
    sb.hp=271;
    return Logout(reloaded,auth,INVALID_SOCKET,sb,0)&&finishVictimBeforeCasterSave()&&Logout(a,auth,INVALID_SOCKET,sa,3)&&
        finishFinalSaves(reloaded.x,reloaded.y,reloaded.z)&&CheckStep(listener.WorldPopulation()==0,"finish Fire KO reload and revival with no entered actors");
}
