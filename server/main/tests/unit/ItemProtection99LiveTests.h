#pragma once

namespace item_protection99_live {
using namespace item_protection99_session;
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& owner,bool reload){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(owner.client,port,owner.row))return false;owner.requestRow=owner.row;
    if(!CheckStep(owner.Send(2,LoginCredentials("protectacct",scripted?"fixturepass":"secret")),"log in protection99 owner"))return false;
    if(scripted){const auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(owner.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)),"approve protection99 owner"))return false;}
    auto roster=CharacterRecord(pid,"ProtectFixture",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(owner.Send(10,select)&&owner.Read()==Frame(4,item_protection99_session::Load(reload).clientRows)&&
                  owner.Read()==player_trade_live::Snapshot(),"load exact protection99 rows and full neutral properties"))return false;
    const auto position=owner.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&owner.Read()==Frame(22,Bytes{0,0}),"load exact protection99 map/calendar");
}
bool Logout(MonsterViewer& owner,SOCKET auth){return CheckStep(shutdown(owner.client.value,SD_SEND)==0,"retire protection99 transport")&&
    (auth==INVALID_SOCKET||CheckAuthLogout(auth,owner.sessionId,"release protection99 Auth account",uid))&&
    CheckStep(SocketEnded(owner.client.value),"finish protection99 transport retirement");}
} // namespace item_protection99_live

bool DriveLiveItemProtection99(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& finishBeforeReload){
    namespace protect=item_protection99_session;
    fixtureWaitClock.Pause();MonsterViewer owner{"ProtectFixture","protectacct",protect::pid,protect::uid,false,2};owner.x=protect::x;owner.y=protect::y;owner.z=0;
    if(!item_protection99_live::Load(port,auth,owner,false)||!item_operation57_session::Enter(owner)||
       !protect::Operate(owner,INVALID_SOCKET)||!item_protection99_live::Logout(owner,auth)||!finishBeforeReload())return false;
    MonsterViewer reload{"ProtectFixture","protectacct",protect::pid,protect::uid,false,2};reload.x=protect::x;reload.y=protect::y;reload.z=0;
    return item_protection99_live::Load(port,auth,reload,true)&&item_protection99_live::Logout(reload,auth)&&
        CheckStep(listener.WorldPopulation()==0,"protection99 loaded-only reload adds no second save");
}
