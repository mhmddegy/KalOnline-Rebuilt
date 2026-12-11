#pragma once

namespace item_operation57_live {
using namespace item_operation57_session;
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& owner,bool reloaded){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(owner.client,port,owner.row))return false;owner.requestRow=owner.row;
    if(!CheckStep(owner.Send(2,LoginCredentials("op57acct",scripted?"fixturepass":"secret")),"log in item operation57 account"))return false;
    if(scripted){const auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(owner.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)),"approve item operation57 account"))return false;}
    auto roster=CharacterRecord(pid,"Op57Fixture",0,2);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(owner.Send(10,select)&&owner.Read()==Frame(4,item_operation57_session::Load(reloaded).clientRows)&&
                  owner.Read()==player_trade_live::Snapshot(),"load exact operation57 inventory and full neutral properties"))return false;
    const auto position=owner.Read();return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&
        ReadNumber(position,5)==x&&ReadNumber(position,9)==y&&owner.Read()==Frame(22,Bytes{0,0}),"load exact operation57 coordinates and bounded calendar");
}
bool Logout(MonsterViewer& owner,SOCKET auth){return CheckStep(shutdown(owner.client.value,SD_SEND)==0,"retire operation57 transport")&&
    (auth==INVALID_SOCKET||CheckAuthLogout(auth,owner.sessionId,"release operation57 Auth account",uid))&&
    CheckStep(SocketEnded(owner.client.value),"finish operation57 transport retirement");}
} // namespace item_operation57_live

bool DriveLiveItemOperation57(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool()>& finishBeforeReload){
    namespace op=item_operation57_session;
    fixtureWaitClock.Pause();MonsterViewer owner{"Op57Fixture","op57acct",op::pid,op::uid,false,2};owner.x=op::x;owner.y=op::y;owner.z=0;
    if(!item_operation57_live::Load(port,auth,owner,false)||!op::Enter(owner)||
       !op::Operate(owner,INVALID_SOCKET)||!item_operation57_live::Logout(owner,auth)||!finishBeforeReload())return false;
    MonsterViewer reload{"Op57Fixture","op57acct",op::pid,op::uid,false,2};reload.x=op::x;reload.y=op::y;reload.z=0;
    return item_operation57_live::Load(port,auth,reload,true)&&item_operation57_live::Logout(reload,auth)&&
        CheckStep(listener.WorldPopulation()==0,"loaded-only operation57 reload adds no second full save");
}
