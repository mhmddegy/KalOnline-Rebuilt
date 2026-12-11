#pragma once

// Strict real-peer counterpart of the four retained Original gear observations.
// This SQL flow keeps both targets unworn between independent two-cycle tests.
namespace gear_prefix_live {
constexpr std::uint32_t uid=9300,pid=8381,observerUid=9301,observerPid=8382;
constexpr std::uint32_t foreignUid=9302,foreignPid=8383,x=106496,y=7168;
constexpr std::uint32_t ownReadback=0x7fff1700u,otherReadback=0x7fff1701u,fence=0x7fff1702u;
using item_operation57_session::Id;

Bytes Literal(const char* text)
{
    Bytes result;
    const auto nibble=[](char c){return static_cast<unsigned>(c<='9'?c-'0':c-'A'+10);};
    while(*text){result.push_back(static_cast<std::uint8_t>(16*nibble(text[0])+nibble(text[1])));text+=2;}
    return result;
}

bool Expect(MonsterViewer& viewer,const Bytes& expected,const char* label)
{
    const auto actual=viewer.Read();
    if(actual!=expected){
        std::fprintf(stderr,"Gear prefix %s for %s expected:",label,viewer.name);
        for(const auto value:expected)std::fprintf(stderr,"%02X",static_cast<unsigned>(value));
        std::fprintf(stderr," actual:");
        for(const auto value:actual)std::fprintf(stderr,"%02X",static_cast<unsigned>(value));
        std::fputc('\n',stderr);
    }
    return CheckStep(actual==expected,label);
}

Bytes Gear(bool armor,bool database=false,bool foreign=false)
{
    const auto iid=foreign?900239u:armor?900201u:900200u;
    const auto index=static_cast<std::uint16_t>(armor?60481:60480);
    Bytes row;
    if(database){AppendNumber(row,index,2);AppendNumber(row,iid);}
    else{AppendNumber(row,iid);AppendNumber(row,index,2);}
    row.push_back(7);AppendNumber(row,foreign?200:136);AppendNumber(row,1);
    row.insert(row.end(),{13,12,static_cast<std::uint8_t>(foreign?222:145),1,2,3,4,1,6,
        static_cast<std::uint8_t>(armor&&!database?0:7),static_cast<std::uint8_t>(armor&&!database?0:8)});
    return row;
}

WorldFixtureLoad Load()
{
    WorldFixtureLoad load;
    for(const bool armor:{false,true}){
        const auto database=Gear(armor,true),client=Gear(armor);
        load.databaseRows.insert(load.databaseRows.end(),database.begin(),database.end());++load.databaseRows.front();
        load.clientRows.insert(load.clientRows.end(),client.begin(),client.end());++load.clientRows.front();
    }
    return load;
}

bool MatchesReadback(const mainsvrt::CharacterProfile& profile,bool foreign)
{
    const auto& p=profile.properties;
    if(profile.name!=(foreign?"GearPfxForeign":"GearPfxFixture") || profile.characterClass || profile.face || profile.hair ||
        p.level!=2 || p.specialty || p.combatRole!=(foreign?255:0) || p.currentHp!=(foreign?77u:149u) ||
        p.currentMp!=(foreign?88u:157u) || p.propertyPoints || p.skillPoints!=(foreign?5:0) ||
        p.experience!=(foreign?17u:0u) || p.rage!=(foreign?9u:0u) || p.contribution || p.killed || p.map ||
        p.x!=(foreign?x+64:x) || p.y!=y || p.z || p.strength!=60 || p.health!=1 || p.intelligence!=1 ||
        p.wisdom!=1 || p.dexterity!=5 || profile.GeneralState() || profile.transientState ||
        !profile.stateMarkers.Empty() || !profile.storage.empty() || !profile.skills.empty() || !profile.questFlags.empty() ||
        !profile.questProgress.empty() || profile.blocking || profile.weapon.itemId || profile.weapon.twoHandedItemId ||
        profile.currencyItemId || profile.modifiersActive || !profile.armorModifierCorrections.empty() ||
        profile.inventory.size()!=(foreign?1u:2u) || profile.ornament.occupancy ||
        std::any_of(profile.armor.itemIds.begin(),profile.armor.itemIds.end(),[](std::uint32_t iid){return iid!=0;}))return false;
    Bytes rows;
    if(foreign){rows={1};const auto row=Gear(false,false,true);rows.insert(rows.end(),row.begin(),row.end());}
    else rows=Load().clientRows;
    Bytes encoded(mainsvrt::protocol::maxInventoryPacketSize);
    const auto size=mainsvrt::protocol::EncodeCharacterInventory(profile.inventory,encoded.data(),encoded.size());encoded.resize(size);
    if(encoded!=Frame(4,rows))return false;
    for(const auto& item:profile.inventory){
        const bool armor=!foreign&&item.id==900201;
        if(item.id!=(foreign?900239u:armor?900201u:900200u) || item.index!=(armor?60481:60480) ||
            item.ornament || item.currency || item.stackable || item.awaitingClaimReadback || !item.prefixResolved ||
            item.prefix!=7 || item.info!=(foreign?200u:136u) || item.quantity!=1 || item.version!=(foreign?222:145) ||
            item.weapon.present==armor || item.armor.present!=armor)return false;
        if(armor){const auto& a=item.armor;
            if(a.maximumEndurance!=13 || a.currentEndurance!=12 || a.extraAttack!=1 || a.extraMagic!=2 ||
                a.extraDefense!=3 || a.extraHit!=4 || a.extraDodge!=1 || a.protection!=6 || a.correctedModifiers)return false;
        }else{const auto& w=item.weapon;
            if(w.maximumEndurance!=13 || w.currentEndurance!=12 || w.extraAttack!=1 || w.extraMagic!=2 ||
                w.extraDefense!=3 || w.extraHit!=4 || w.extraDodge!=1 || w.protection!=6 || w.upgradeLevel!=7 || w.upgradeRate!=8)return false;
        }
    }
    return true;
}

bool LoadViewer(std::uint16_t port,SOCKET auth,MonsterViewer& viewer,bool owner)
{
    const bool scripted=auth!=INVALID_SOCKET;
    if(!NegotiateClient(viewer.client,port,viewer.row))return false;
    viewer.requestRow=viewer.row;
    if(!CheckStep(viewer.Send(2,LoginCredentials(owner?"gearpfxacct":"gearpfxpeer",scripted?"fixturepass":"secret")),
        "log in gear prefix participant"))return false;
    if(scripted){const auto login=ReadFrame(auth);viewer.sessionId=login.size()>=7?ReadNumber(login,3):0;
        if(!CheckStep(viewer.sessionId&&login[2]==1&&SendFrame(auth,LoginResultFrame(viewer.sessionId,1,viewer.uid)),
            "approve gear prefix participant"))return false;}
    auto roster=CharacterRecord(viewer.pid,viewer.name,0,2);
    roster.resize(roster.size()-8);roster.insert(roster.end(),{60,1,1,1,5,0,0,0});
    auto selection=Id(viewer.pid);AppendNumber(selection,0);
    if(!CheckCharacterRoster(INVALID_SOCKET,viewer.client.value,viewer.row,viewer.sessionId,viewer.uid,roster,nullptr,scripted?expiration:0) ||
        !viewer.Send(10,selection))return false;
    if(!Expect(viewer,Frame(4,owner?Load().clientRows:Bytes{0}),"load exact26-byte gear rows") ||
        !Expect(viewer,player_trade_live::Snapshot(),"neutral full57-byte properties"))return false;
    const auto position=viewer.Read();
    return CheckStep(position.size()==13 && position[2]==27 && position[3]<60 && position[4]<24 &&
        ReadNumber(position,5)==viewer.x && ReadNumber(position,9)==viewer.y && viewer.Read()==Frame(22,Bytes{0,0}),
        "load gear prefix calendar and map");
}

std::vector<Bytes> Notices(bool armor,bool wear)
{
    if(!armor){
        if(wear)return {Literal("060045091300"),Literal("0800451B1C002C00"),Literal("0800451CFEFF0100"),Literal("06004511F401"),
            Literal("0B0045004115001E002F00"),Literal("0800451B1F003000"),Literal("0800451C00000300"),Literal("060045091900")};
        return {Literal("060045091600"),Literal("0800451B18002500"),Literal("0800451CFEFFFFFF"),Literal("06004511FFFF"),
            Literal("0B0045003C140016002200"),Literal("0800451B15002100"),Literal("0800451CFCFFFDFF"),Literal("060045091000")};
    }
    if(wear)return {Literal("0600450A0300"),Literal("0600450F0300"),Literal("060045100100"),
        Literal("0B00450041120017002400"),Literal("0600450F0600"),Literal("0600450A0400")};
    return {Literal("0600450A0200"),Literal("0600450F0300"),Literal("060045100000"),
        Literal("0B0045003C100015002100"),Literal("0600450F0000"),Literal("0600450A0100")};
}

bool Wear(MonsterViewer& owner,MonsterViewer& observer,bool armor,bool wear)
{
    const std::uint32_t iid=armor?900201:900200;
    const std::uint16_t index=armor?60481:60480;
    if(!owner.Send(wear?65:66,Id(iid)))return false;
    for(const auto& expected:Notices(armor,wear)){
        if(!Expect(owner,expected,"exact Original gear definition/prefix/X modifier notice order"))return false;
    }
    auto body=Id(owner.worldId);AppendNumber(body,iid);AppendNumber(body,index,2);
    const auto equipment=Frame(wear?5:6,body);
    return Expect(owner,equipment,"gear equipment notice reaches owner") &&
        Expect(observer,equipment,"gear wear5 and unwear6 both reach sight peer") &&
        GroundViewerQuiet(owner) && GroundViewerQuiet(observer);
}

bool Operate(MonsterViewer& owner,MonsterViewer& observer)
{
    for(const bool armor:{false,true})for(unsigned cycle=0;cycle<2;++cycle){
        if(!Wear(owner,observer,armor,true) || !Wear(owner,observer,armor,false))return false;
    }
    return true;
}
} // namespace gear_prefix_live

bool DriveLiveGearPrefixes(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,
    const std::function<bool()>& finishBeforeReload)
{
    namespace gear=gear_prefix_live;
    fixtureWaitClock.Pause();
    MonsterViewer owner{"GearPfxFixture","gearpfxacct",gear::pid,gear::uid,false,2};owner.x=gear::x;owner.y=gear::y;owner.z=0;
    MonsterViewer observer{"GearPfxOther","gearpfxpeer",gear::observerPid,gear::observerUid,false,2};observer.x=gear::x+32;observer.y=gear::y;observer.z=0;
    if(!gear::LoadViewer(port,auth,owner,true) || !player_trade_live::Enter(owner,nullptr) ||
        !gear::LoadViewer(port,auth,observer,false) || !player_trade_live::Enter(observer,&owner) || !gear::Operate(owner,observer) ||
        !player_trade_live::Logout(observer,auth,&owner) || !player_trade_live::Logout(owner,auth) || !finishBeforeReload())return false;
    MonsterViewer reload{"GearPfxFixture","gearpfxacct",gear::pid,gear::uid,false,2};reload.x=gear::x;reload.y=gear::y;reload.z=0;
    return gear::LoadViewer(port,auth,reload,true) && player_trade_live::Logout(reload,auth) &&
        CheckStep(listener.WorldPopulation()==0,"gear prefix loaded-only reload adds no third entered save");
}
