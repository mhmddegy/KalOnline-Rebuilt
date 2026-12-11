#pragma once

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>

// Source preparation only. Include after PlayerTradeLiveTests.h. Root wiring
// must choose ReadCookingTick only for this mode and retain natural wait time.
namespace cooking_live {
constexpr std::uint32_t uid=9360,pid=8441,observerUid=9361,observerPid=8442,foreignUid=9362,foreignPid=8443;
constexpr std::uint32_t firstIid=900700,walletIid=900704,foreignIid=900739;
constexpr std::uint32_t ownReadback=0x7fff2400u,observerReadback=0x7fff2401u,otherReadback=0x7fff2402u,fence=0x7fff2403u;
constexpr std::uint32_t x=18432,y=7168;
constexpr SceneAppearance appearance{0,4,7};
using player_trade_live::Id;

DWORD WINAPI ReadCookingTick(){return GetTickCount();}
bool Mode0(const std::string& profile){return profile=="mode0-single";}
bool ValidProfile(const std::string& profile){return Mode0(profile)||profile=="mode1-free";}
void Capture(const char* direction,const char* stage,const Bytes& bytes)
{
    std::ofstream stream("cooking-live-wire.txt",std::ios::app);
    stream<<GetTickCount64()<<' '<<direction<<' '<<stage<<' ';
    constexpr char hex[]="0123456789ABCDEF";
    for(const auto value:bytes)stream<<hex[value>>4]<<hex[value&15];
    stream<<'\n';
}
Bytes Read(MonsterViewer& viewer,const char* stage){auto frame=viewer.Read();Capture("S2C",stage,frame);return frame;}
bool Send(MonsterViewer& viewer,std::uint8_t opcode,const Bytes& body,const char* stage)
{
    Capture("C2S",stage,Frame(opcode,body));return viewer.Send(opcode,body);
}
Bytes Request(const std::string& profile)
{
    Bytes body{static_cast<std::uint8_t>(Mode0(profile)?0:1)};
    for(unsigned column=0;column<(Mode0(profile)?7u:3u);++column)AppendNumber(body,column?0:1,2);
    return body;
}
Bytes Quantity(std::uint32_t iid,std::uint32_t quantity)
{
    auto body=Id(iid);AppendNumber(body,quantity);body.push_back(16);return Frame(9,body);
}
Bytes Item(std::uint32_t iid,std::uint16_t index,std::uint32_t quantity,std::uint32_t info=0)
{
    auto body=Id(iid);AppendNumber(body,index,2);body.push_back(0);AppendNumber(body,info);AppendNumber(body,quantity);return body;
}
Bytes Inventory(const std::string& profile,bool finished,std::uint32_t fresh,bool observer=false)
{
    if(observer)return Frame(4,Bytes{0});
    Bytes body{static_cast<std::uint8_t>((Mode0(profile)?2:4)+(finished?1:0))};
    const auto add=[&](std::uint32_t iid,std::uint16_t index,std::uint32_t quantity){const auto row=Item(iid,index,quantity);body.insert(body.end(),row.begin(),row.end());};
    add(firstIid,Mode0(profile)?239:443,finished?2:Mode0(profile)?3:6);
    if(!Mode0(profile)){add(firstIid+1,444,finished?2:3);add(firstIid+2,445,finished?2:3);}
    add(walletIid,31,finished&&Mode0(profile)?4990:5000);
    if(finished)add(fresh,Mode0(profile)?266:446,Mode0(profile)?5:1);
    return Frame(4,body);
}
const char* RecipeDefinitions()
{
    // Append to normal fixture definitions, which already supply Money31.
    return "(item (name 11) (index 239) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 240) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 241) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 266) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 267) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 268) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 269) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 270) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 271) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 272) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 443) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 444) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 445) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 446) (class general etc) (plural 1) (country 1))\n"
        "(item (name 11) (index 447) (class general etc) (plural 1) (country 1))\n";
}
bool MatchesProfile(const mainsvrt::CharacterProfile& profile,unsigned participant,const std::string& mode,bool finished,std::uint32_t fresh)
{
    if(participant>2||!ValidProfile(mode))return false;
    const bool observer=participant==1,foreign=participant==2;
    const auto& p=profile.properties;
    const auto fail=[&]{
        std::fprintf(stderr,"Cooking readback mismatch participant%u mode%s finished%d fresh%u name[%s] inv%zu wallet%u state%u HP%u MP%u xy%u,%u face%u hair%u\n",
            participant,mode.c_str(),finished,fresh,profile.name.c_str(),profile.inventory.size(),profile.currencyItemId,profile.GeneralState(),p.currentHp,p.currentMp,p.x,p.y,profile.face,profile.hair);
        for(const auto& item:profile.inventory)std::fprintf(stderr," item%u index%u prefix%d resolved%d info%u num%u version%u plural%d money%d\n",item.id,item.index,item.prefix,item.prefixResolved,item.info,item.quantity,item.version,item.stackable,item.currency);
        return false;
    };
    if(profile.name!=(foreign?"CookingForeign":observer?"CookingOther":"CookingOwner")||profile.characterClass||profile.face!=4||profile.hair!=7||profile.revivalId||
       profile.guildId||profile.guildAssociated||profile.guild.guildId||profile.guildTrailer.id||profile.guildTrailer.hasSnapshot||p.level!=2||p.specialty||
       p.contribution||p.experience!=(foreign?17u:0u)||p.combatRole!=(foreign?255:0)||p.strength!=60||p.health!=1||p.intelligence!=1||p.wisdom!=1||p.dexterity!=5||
       p.currentHp!=(foreign?77u:149u)||p.currentMp!=(foreign?88u:157u)||p.propertyPoints||p.skillPoints!=(foreign?5:0)||p.killed||p.map||
       p.x!=(foreign?x+64:observer?x+32:x)||p.y!=y||p.z||p.rage!=(foreign?9u:0u)||profile.GeneralState()||profile.magicState||profile.extendedMagicState||profile.transientState||
       !profile.stateMarkers.Empty()||!profile.skills.empty()||!profile.storage.empty()||!profile.questFlags.empty()||!profile.questProgress.empty()||profile.blocking||profile.weapon.itemId||
       profile.modifiersActive||profile.ornament.occupancy||profile.knockedOut||profile.revivalPending||profile.deleting||profile.pendingMentorMoney||
       profile.sharedActivityDeadline||profile.cooking.mode||std::any_of(profile.cooking.amounts.begin(),profile.cooking.amounts.end(),[](std::uint32_t value){return value!=0;})||
       !std::all_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t value){return value==0;}))return fail();
    const auto expectedCount=foreign?1u:observer?0u:(Mode0(mode)?2u:4u)+(finished?1u:0u);
    if(profile.inventory.size()!=expectedCount||profile.currencyItemId!=(foreign||observer?0u:walletIid))return fail();
    for(const auto& item:profile.inventory){
        std::uint16_t index=0;std::uint32_t quantity=0;
        if(foreign){if(item.id!=foreignIid)return fail();index=239;quantity=7;}
        else if(item.id==walletIid){index=31;quantity=finished&&Mode0(mode)?4990:5000;}
        else if(item.id==firstIid){index=Mode0(mode)?239:443;quantity=finished?2:Mode0(mode)?3:6;}
        else if(!Mode0(mode)&&(item.id==firstIid+1||item.id==firstIid+2)){index=item.id==firstIid+1?444:445;quantity=finished?2:3;}
        else if(finished&&fresh>foreignIid&&item.id==fresh){index=Mode0(mode)?266:446;quantity=Mode0(mode)?5:1;}
        else return fail();
        // SQL retains the ignored rich extension bytes. The loaded General/Money
        // DTO projects only its Version; undefined prefix99 projects null/byte0.
        if(item.index!=index||item.quantity!=quantity||item.prefix||item.prefixResolved||item.info!=(foreign?136u:0u)||item.version!=(foreign?222:0)||!item.stackable||
           item.currency!=(index==31)||item.weapon.present||item.armor.present||item.ornament||item.awaitingClaimReadback)return fail();
    }
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);
    encoded.resize(mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size()));
    const auto expected=foreign?Frame(4,Bytes{1}):Inventory(mode,finished,fresh,observer);
    if(foreign){auto body=Bytes{1};const auto row=Item(foreignIid,239,7,136);body.insert(body.end(),row.begin(),row.end());if(encoded!=Frame(4,body))return fail();}
    else if(encoded!=expected)return fail();
    return true;
}
bool MatchesReadback(const mainsvrt::CharacterProfile& profile,unsigned participant,const std::string& mode,std::uint32_t fresh)
{return MatchesProfile(profile,participant,mode,true,fresh);}
bool MatchesSelection(const mainsvrt::CharacterProfile& profile,unsigned ordinal,const std::string& mode,std::uint32_t fresh)
{return ordinal<3&&MatchesProfile(profile,ordinal==1?1:0,mode,ordinal==2,fresh);}
bool Load(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,const std::string& mode,bool finished,std::uint32_t fresh,bool observer=false)
{
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;viewer.requestRow=viewer.row;
    if(!Send(viewer,2,LoginCredentials(observer?"cookpeer":"cookacct",scripted?"fixturepass":"secret"),"login"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),"approve cooking account"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);roster.resize(roster.size()-14);roster.insert(roster.end(),{0,2});AppendNumber(roster,0);roster.insert(roster.end(),{60,1,1,1,5,4,7,0});
    auto select=Id(viewer.pid);AppendNumber(select,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0)||!Send(viewer,10,select,"select")||
       !CheckStep(Read(viewer,"inventory")==Inventory(mode,finished,fresh,observer)&&Read(viewer,"snapshot")==player_trade_live::Snapshot(),"cooking exact inventory and neutral57-byte properties"))return false;
    const auto position=Read(viewer,"loaded position");
    return CheckStep(position.size()==13&&position[2]==27&&position[3]<60&&position[4]<24&&ReadNumber(position,5)==viewer.x&&ReadNumber(position,9)==y&&Read(viewer,"map")==Frame(22,Bytes{0,0}),"cooking loaded coordinates and bounded calendar fields");
}
bool Enter(MonsterViewer& viewer,MonsterViewer* peer=nullptr)
{
    if(!Send(viewer,11,Bytes{1,0,0,0,0},"enter"))return false;
    const auto self=Read(viewer,"self");viewer.worldId=self.size()>=7?ReadNumber(self,3):0;
    if(!CheckStep(viewer.worldId&&self==PlayerScene(viewer.worldId,viewer.name,appearance,viewer.x,0,0,true,1,0,y),"cooking bound complete self scene"))return false;
    if(peer&&!CheckStep(Read(viewer,"existing peer")==PlayerScene(peer->worldId,peer->name,appearance,peer->x,0,0x2000,false,1,0,y),"cooking existing protected peer scene"))return false;
    return CheckStep(Read(viewer,"entered")==Frame(28,Bytes{0}),"cooking normal entry")&&(!peer||CheckStep(Read(*peer,"new entrant")==PlayerScene(viewer.worldId,viewer.name,appearance,viewer.x,0,0,false,1,0,y),"cooking observer entry sight"));
}
struct NaturalClockScope {NaturalClockScope(){fixtureWaitClock.Resume();}~NaturalClockScope(){fixtureWaitClock.Pause();}};
struct ReceiveBudget {
    SOCKET socket;int old=0;bool valid=false;
    explicit ReceiveBudget(SOCKET value):socket(value){int length=sizeof old;const int budget=15000;valid=getsockopt(socket,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<char*>(&old),&length)==0&&setsockopt(socket,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char*>(&budget),sizeof budget)==0;}
    ~ReceiveBudget(){if(valid)setsockopt(socket,SOL_SOCKET,SO_RCVTIMEO,reinterpret_cast<const char*>(&old),sizeof old);}
};
bool Operate(MonsterViewer& owner,MonsterViewer& observer,const std::string& mode,std::uint32_t& fresh)
{
    if(!Send(owner,15,Bytes{1,0,0,0,0},"clear entry protection")||!GroundViewerQuiet(owner))return false;
    const auto requestTick=GetTickCount64();Capture("TIME","request",{});
    if(!Send(owner,73,Request(mode),"cooking73"))return false;
    auto state=Id(owner.worldId);AppendNumber(state,64);
    if(!CheckStep(Read(owner,"start64")==Frame(46,state)&&Read(observer,"start64")==Frame(46,state)&&Read(owner,"private49")==Frame(67,Bytes{49}),"cooking owner/observer64 before private49")||!GroundViewerQuiet(owner))return false;
    {
        ReceiveBudget budget(owner.client.value);if(!budget.valid)return false;
        const auto first=Read(owner,"first debit");const auto firstTick=GetTickCount64();
        std::ofstream("cooking-live-timing.txt",std::ios::app)<<"request="<<requestTick<<" firstDebit="<<firstTick<<" delta="<<(firstTick-requestTick)<<'\n';
        if(!CheckStep(firstTick-requestTick>=10000&&first==Quantity(firstIid,2),"natural10000ms cooking deadline before first reason16 debit"))return false;
    }
    if(!Mode0(mode)&&!CheckStep(Read(owner,"second debit")==Quantity(firstIid+1,2)&&Read(owner,"third debit")==Quantity(firstIid+2,2),"cooking ordered444/445 debits"))return false;
    if(!CheckStep(Read(owner,"wallet debit")==Quantity(walletIid,Mode0(mode)?4990:5000),"cooking real wallet9 including zero-fee callback"))return false;
    const auto reward=Read(owner,"reward");fresh=reward.size()>=7?ReadNumber(reward,3):0;
    if(!CheckStep(fresh>foreignIid&&reward==Frame(7,Item(fresh,Mode0(mode)?266:446,Mode0(mode)?5:1)),"cooking bind sole fresh General reward IID/row"))return false;
    state=Id(owner.worldId);AppendNumber(state,0);
    if(!CheckStep(Read(owner,"clear64")==Frame(46,state)&&Read(observer,"clear64")==Frame(46,state),"cooking clears64 after reward on both recipients")||!GroundViewerQuiet(owner)||!GroundViewerQuiet(observer))return false;
    std::printf("TEST cooking reward IID%u profile%s\n",fresh,mode.c_str());return true;
}
} // namespace cooking_live

bool DriveLiveCooking(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool(std::uint32_t)>& finishBeforeReload,const std::string& profile)
{
    namespace cooking=cooking_live;
    if(!CheckStep(cooking::ValidProfile(profile),"select one independently authored cooking recipe"))return false;
    cooking::NaturalClockScope natural;
    MonsterViewer owner{"CookingOwner","cookacct",cooking::pid,cooking::uid,false,2};owner.x=cooking::x;owner.y=cooking::y;owner.z=0;
    MonsterViewer observer{"CookingOther","cookpeer",cooking::observerPid,cooking::observerUid,false,2};observer.x=cooking::x+32;observer.y=cooking::y;observer.z=0;
    std::uint32_t fresh=0;
    if(!cooking::Load(port,auth,owner,profile,false,0)||!cooking::Enter(owner)||!cooking::Load(port,auth,observer,profile,false,0,true)||!cooking::Enter(observer,&owner)||
       !cooking::Operate(owner,observer,profile,fresh)||!player_trade_live::Logout(owner,auth,&observer)||!player_trade_live::Logout(observer,auth)||!finishBeforeReload(fresh))return false;
    MonsterViewer reload{"CookingOwner","cookacct",cooking::pid,cooking::uid,false,2};reload.x=cooking::x;reload.y=cooking::y;reload.z=0;
    return cooking::Load(port,auth,reload,profile,true,fresh)&&player_trade_live::Logout(reload,auth)&&CheckStep(listener.WorldPopulation()==0,"cooking loaded-only reload adds no extra entered save or world");
}
