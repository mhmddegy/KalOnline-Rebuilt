#pragma once

namespace dice_event_live {
constexpr std::uint32_t uid=9480,pid=8649,foreignUid=9481,foreignPid=8650,x=19456,y=7168;
constexpr std::uint32_t tokenId=981090,walletId=981091,foreignId=981099,ownReadback=0x7fff3000u,otherReadback=0x7fff3001u,fence=0x7fff3002u;
using player_combat_live::Id;
struct Result{std::uint32_t tokens=100,money=100;unsigned rounds=0,wins=0;std::vector<std::string> records;};
Bytes Inventory(const Result& r){Bytes body{2};for(const auto n:{0u,1u}){AppendNumber(body,n?walletId:tokenId);AppendNumber(body,n?31:649,2);body.push_back(0);AppendNumber(body,0);AppendNumber(body,n?r.money:r.tokens);}return Frame(4,body);}
Bytes Snapshot(){Bytes body{0,0,0,0,0,60,1,1,1,5};for(const auto n:{288,288,221,221,16,1,0})AppendNumber(body,n,2);body.push_back(0);body.insert(body.end(),8,0);
    for(const auto n:{27,41,0xfffc,0xfffd,0,0})AppendNumber(body,n,2);body.insert(body.end(),9,0);return Frame(66,body);}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign,const Result& result){
    const auto& p=profile.properties;if(profile.name!=(foreign?"DiceForeign":"DiceFixture")||profile.characterClass||profile.face!=(foreign?6:4)||profile.hair!=(foreign?8:7)||profile.guildId||profile.guildAssociated||profile.guildTrailer.id||profile.guildTrailer.hasSnapshot||p.level!=(foreign?2:10)||p.specialty||p.contribution||
       p.combatRole!=(foreign?255:0)||p.experience!=(foreign?17u:0u)||p.rage!=(foreign?9u:0u)||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||p.currentHp!=(foreign?77u:288u)||p.currentMp!=(foreign?88u:221u)||p.propertyPoints||p.skillPoints!=(foreign?5:0)||p.killed||p.map||p.x!=(foreign?x+32:x)||p.y!=y||p.z||!profile.stateMarkers.Empty()||!profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty())return false;
    if(foreign){if(profile.inventory.size()!=1)return false;const auto& item=profile.inventory.front();return item.id==foreignId&&item.index==649&&item.quantity==19&&item.info==200&&item.prefix==7;}
    if(profile.inventory.size()!=2)return false;for(const auto& item:profile.inventory){if(item.id==tokenId){if(item.index!=649||item.quantity!=result.tokens||item.info||item.prefix||!item.stackable)return false;}
        else if(item.id==walletId){if(item.index!=31||item.quantity!=result.money||item.info||item.prefix||!item.currency)return false;}else return false;}return true;
}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const Result& result){
    const bool scripted=auth!=INVALID_SOCKET;if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!viewer.Send(2,LoginCredentials("respecacct",scripted?"fixturepass":"secret")))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,uid)),"approve dice event account"))return false;}
    auto roster=CharacterRecord(pid,"DiceFixture",0,10);roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});auto select=Id(pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,uid,roster,nullptr,scripted?expiration:0)||!viewer.Send(10,select)||
       !CheckStep(viewer.Read()==Inventory(result)&&viewer.Read()==Snapshot(),"dice event full stacks and property snapshot"))return false;
    const auto pos=viewer.Read();return CheckStep(pos.size()==13&&pos[2]==27&&ReadNumber(pos,5)==x&&ReadNumber(pos,9)==y&&viewer.Read()==Frame(22,Bytes{0,0}),"dice event saved position");
}
bool SaveResult(const Result& r){std::ofstream out("dice-event-sql-result.txt",std::ios::trunc);out<<r.rounds<<'|'<<r.wins<<'|'<<r.tokens<<'|'<<r.money<<'\n';for(const auto& row:r.records)out<<row<<'\n';return static_cast<bool>(out);}
} // namespace dice_event_live

bool DriveLiveDiceEvent(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,dice_event_live::Result& result,const std::function<bool()>& readback){
    namespace dice=dice_event_live;fixtureWaitClock.Pause();MonsterViewer viewer{"DiceFixture","respecacct",dice::pid,dice::uid,false,10};viewer.x=dice::x;viewer.y=dice::y;viewer.z=0;
    if(!dice::Load(port,auth,viewer,result))return false;const SceneAppearance appearance{0,4,7};
    if(!viewer.Send(11,Bytes{1,0,0,0,0})||!CheckSelfScene(viewer.client.value,viewer.row,false,viewer.worldId,viewer.name,viewer.x,&appearance,0,0,dice::y)||
       !CheckStep(viewer.Read()==Frame(28,Bytes{0}),"dice event ordinary entry"))return false;
    const auto deadline=GetTickCount64()+16000;bool lost=false;
    for(unsigned attempt=0;attempt<20&&GetTickCount64()<deadline;++attempt){const auto choice=static_cast<std::uint8_t>(attempt%4);constexpr std::uint8_t stake=2;
        if(!viewer.Send(68,Bytes{1,choice,stake}))return false;result.tokens-=stake;auto debit=dice::Id(dice::tokenId);AppendNumber(debit,result.tokens);debit.push_back(9);
        if(!CheckStep(viewer.Read()==Frame(9,debit),"dice token reason9 debit"))return false;
        auto frame=viewer.Read();Bytes reward;if(frame.size()==12&&frame[2]==9){reward=frame;frame=viewer.Read();}
        if(!CheckStep(frame.size()==8&&frame[2]==68&&frame[3]==43&&frame[4]==26&&frame[6]>=1&&frame[6]<=6&&frame[7]>=1&&frame[7]<=6,"dice result exact fields"))return false;
        const unsigned sum=frame[6]+frame[7];const unsigned multiplier=choice==0?(sum<=6?500:0):choice==1?(sum>=7?500:0):choice==2?(sum==7?3000:0):((sum==2||sum==12)?10000:0);
        const auto payout=stake*multiplier;const bool won=payout!=0;if(!CheckStep(frame[5]==static_cast<std::uint8_t>(won)&&(!reward.empty())==won,"dice outcome matches dice and payout presence"))return false;
        if(won){result.money+=payout;++result.wins;auto credit=dice::Id(dice::walletId);AppendNumber(credit,result.money);credit.push_back(24);
            if(!CheckStep(reward==Frame(9,credit),"dice reason24 Money payout"))return false;}else lost=true;
        ++result.rounds;result.records.push_back(std::to_string(choice)+"|2|"+std::to_string(frame[6])+"|"+std::to_string(frame[7])+"|"+std::to_string(payout));
        if(attempt>=3&&result.wins&&lost)break;
    }
    if(!CheckStep(result.rounds>=4&&result.wins&&lost,"bounded dice observed all choices, win and loss")||!dice::SaveResult(result)||!readback()||
       !player_combat_live::Logout(viewer,auth)||!readback())return false;
    MonsterViewer reloaded{"DiceFixture","respecacct",dice::pid,dice::uid,false,10};reloaded.x=dice::x;reloaded.y=dice::y;reloaded.z=0;
    return dice::Load(port,auth,reloaded,result)&&player_combat_live::Logout(reloaded,auth)&&CheckStep(listener.WorldPopulation()==0,"dice event cold selection");
}
