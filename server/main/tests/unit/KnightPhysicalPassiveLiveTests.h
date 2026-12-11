#pragma once

namespace knight_physical_passive_live {
constexpr std::uint32_t uid=9071,pid=8152,itemId=5560,x=23744,y=7168;
constexpr std::uint16_t itemIndex=60075;
bool FatalMode(){return GetEnvironmentVariableA("MAINSVRT_TEST_SQL_KNIGHT_FATAL_PASSIVE",nullptr,0)!=0;}
Bytes Id(std::uint32_t value){Bytes body;AppendNumber(body,value);return body;}
Bytes Property(std::uint8_t code,std::uint16_t value){Bytes body{code};AppendNumber(body,value,2);return Frame(69,body);}
Bytes Inventory(){
    Bytes body{1};AppendNumber(body,itemId);AppendNumber(body,itemIndex,2);body.push_back(0);
    AppendNumber(body,1);AppendNumber(body,1);body.insert(body.end(),{100,100,197,0,0,0,0,0,0,0,0});
    return Frame(4,body);
}
Bytes Snapshot(bool reloaded){
    if(FatalMode()){
        Bytes frame{0x39,0x00,0x42,0x01,0x00,0x00,0x00,0x00,0x3C,0x01,0x01,0x01,0x05,0x95,0x00,0x31,0x01,0x9D,0x00,0xE5,0x00,0xF8,0x03,0x01,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x1A,0x00,0x1D,0x00,0xFC,0xFF,0xFD,0xFF,0x00,0x00,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
        frame[46]=reloaded?1:3; return frame;
    }
    Bytes body{1,0,0};AppendNumber(body,0,2);body.insert(body.end(),{60,1,1,1,5});
    for(const auto value:{149,149,157,157,reloaded?1017:1016,1,0})AppendNumber(body,value,2);
    body.push_back(0);body.insert(body.end(),8,0);
    for(const auto value:{reloaded?22:20,reloaded?22:20,0xfffc,0xfffd,0})AppendNumber(body,value,2);
    AppendNumber(body,reloaded?1:3,2);body.insert(body.end(),9,0);return Frame(66,body);
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& owner,bool reloaded){
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(owner.client,port,owner.row))return false;
    owner.requestRow=owner.row;
    if(!CheckStep(owner.Send(2,LoginCredentials("passiveacct",scripted?"fixturepass":"secret")),"log in physical passive account"))return false;
    if(scripted){
        const auto login=ReadFrame(auth);owner.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(owner.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(owner.sessionId,1,uid)),"approve physical passive account"))return false;
    }
    Bytes roster=Id(pid);AppendText(roster,"PassiveFixture");
    roster.insert(roster.end(),{0,static_cast<std::uint8_t>(FatalMode()?11:2),0,0,0,0,60,1,1,1,5,0,0,1});AppendNumber(roster,itemIndex,2);
    Bytes selection=Id(pid);AppendNumber(selection,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,owner.client.value,owner.row,owner.sessionId,uid,roster,nullptr,scripted?expiration:0)||
       !CheckStep(owner.Send(10,selection),"select physical passive character"))return false;
    if(reloaded&&FatalMode()&&!CheckStep(owner.Read()==Frame(16,Bytes{1,12,2}),"load fatal passive rank2"))return false;
    if(reloaded&&!FatalMode()&&!CheckStep(owner.Read()==Property(9,17)&&owner.Read()==Property(12,35)&&owner.Read()==Property(11,23)&&
        owner.Read()==Frame(16,Bytes{1,2,2}),"apply loaded rank2 before raw skill rows"))return false;
    if(!CheckStep(owner.Read()==Property(9,FatalMode()?1016:(reloaded?1017:1016))&&owner.Read()==Frame(69,Bytes{27,
        static_cast<std::uint8_t>(FatalMode()?26:(reloaded?22:20)),0,static_cast<std::uint8_t>(FatalMode()?29:(reloaded?22:20)),0})&&
        owner.Read()==Property(17,1000),"activate exact equipped physical passive properties")||
       !CheckStep(owner.Read()==Inventory()&&owner.Read()==Snapshot(reloaded),"load complete physical passive item and property snapshot"))return false;
    const auto position=owner.Read();
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==x&&
        ReadNumber(position,9)==y&&owner.Read()==Frame(22,Bytes{0,0}),"load exact physical passive position and map");
}
bool Progress(MonsterViewer& owner,bool upgrade){
    const std::uint8_t rank=upgrade?2:1;
    if(FatalMode()) return CheckStep(owner.Send(upgrade?42:41,Bytes{12})&&owner.Read()==Property(24,upgrade?1:2)&&owner.Read()==Frame(81,Bytes{12,rank}),"learn or upgrade fatal passive with skill-point debit");
    return CheckStep(owner.Send(upgrade?42:41,Bytes{2})&&owner.Read()==Property(9,upgrade?1017:1016)&&
        owner.Read()==Property(12,upgrade?22:21)&&owner.Read()==Property(11,upgrade?22:21)&&
        owner.Read()==Property(24,upgrade?1:2)&&owner.Read()==Frame(81,Bytes{2,rank}),
        upgrade?"upgrade rank2: hit, maximum, minimum, paid SU and skill":"learn rank1: unchanged hit, maximum, minimum, paid SU and skill");
}
bool Logout(MonsterViewer& owner,SOCKET auth){
    return CheckStep(shutdown(owner.client.value,SD_SEND)==0,"retire physical passive transport")&&
        (auth==INVALID_SOCKET||CheckAuthLogout(auth,owner.sessionId,"release physical passive account",uid))&&
        CheckStep(SocketEnded(owner.client.value),"complete physical passive retirement");
}
} // namespace knight_physical_passive_live

bool DriveLiveKnightPhysicalPassive(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishBeforeSave,const std::function<bool()>& finishAfterSave){
    MonsterViewer owner{"PassiveFixture","passiveacct",knight_physical_passive_live::pid,knight_physical_passive_live::uid,false,2};
    owner.x=knight_physical_passive_live::x;owner.y=knight_physical_passive_live::y;owner.z=0;
    if(!knight_physical_passive_live::Load(port,auth,owner,false)||
       !CheckStep(owner.Send(11,Bytes{1,0,0,0,0}),"enter physical passive character normally")||
       !CheckSelfScene(owner.client.value,owner.row,false,owner.worldId,owner.name,owner.x,&liveAppearance,
           knight_physical_passive_live::itemIndex,0,owner.y)||
       !CheckStep(owner.Read()==Frame(28,Bytes{0}),"complete neutral physical passive world entry")||
       !knight_physical_passive_live::Progress(owner,false)||!knight_physical_passive_live::Progress(owner,true)||
       !CheckStep(owner.Send(41,Bytes{knight_physical_passive_live::FatalMode()?std::uint8_t{12}:std::uint8_t{2}})&&owner.Send(42,Bytes{knight_physical_passive_live::FatalMode()?std::uint8_t{12}:std::uint8_t{2}}),"probe duplicate learn and LV2 rank3 denial")||
       !GroundViewerQuiet(owner)||!finishBeforeSave()||!knight_physical_passive_live::Logout(owner,auth)||!finishAfterSave())return false;
    MonsterViewer reloaded{"PassiveFixture","passiveacct",knight_physical_passive_live::pid,knight_physical_passive_live::uid,false,2};
    reloaded.x=knight_physical_passive_live::x;reloaded.y=knight_physical_passive_live::y;reloaded.z=0;
    return knight_physical_passive_live::Load(port,auth,reloaded,true)&&knight_physical_passive_live::Logout(reloaded,auth)&&
        CheckStep(listener.WorldPopulation()==0,"finish physical passive loaded-only selection reload");
}
