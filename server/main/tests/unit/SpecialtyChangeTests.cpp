#include "mainsvrt/world/SpecialtyChange.h"
#include "mainsvrt/world/OwnedItemConsumption.h"
#include "mainsvrt/protocol/SpecialtyChange.h"
#include "mainsvrt/net/ClientHandshake.h"
#include <algorithm>
#include <cstdio>
namespace {
using namespace mainsvrt;
bool Check(bool value,const char* text){if(!value)std::fprintf(stderr,"Specialty59: %s\n",text);return value;}
protocol::InventoryItem Scroll(std::uint32_t id,std::uint32_t quantity,bool plural=true)
{protocol::InventoryItem item{};item.id=id;item.index=657;item.quantity=quantity;item.stackable=plural;return item;}
}
bool RunSpecialtyChangeTests()
{
    using namespace mainsvrt;
    for(unsigned selector=0;selector<256;++selector) {
        if(!Check(CanChangeSpecialty(50,7,0,static_cast<std::uint8_t>(selector))==(selector<2),"class0 exact0/1 domain")||
           !Check(CanChangeSpecialty(50,7,1,static_cast<std::uint8_t>(selector))==(selector>=4),"class1 full4..255 domain")||
           !Check(CanChangeSpecialty(50,7,2,static_cast<std::uint8_t>(selector))==(selector==2||selector==3),"class2 exact2/3 domain"))return false;
    }
    if(!Check(!CanChangeSpecialty(49,7,2,2)&&!CanChangeSpecialty(-1,7,2,2)&&!CanChangeSpecialty(50,6,2,2)&&
        CanChangeSpecialty(50,0xffffffffu,2,2),"signed level and unsigned oldspecialty raw jump directions"))return false;
    std::vector<protocol::InventoryItem> inventory{Scroll(2,1),Scroll(0xffffffffu,2),Scroll(0x80000000u,0),Scroll(1,0xffffffffu)};
    SpecialtyChangeSelection selected;
    if(!Check(SelectSpecialtyChange(50,7,2,2,inventory,selected)&&selected.itemId==0xffffffffu&&selected.specialty==7&&selected.databaseMask==8,"repeat same specialty still selects657 in signedIID order"))return false;
    if(!Check(SelectSpecialtyChange(50,7,2,3,inventory,selected)&&selected.specialty==11&&selected.databaseMask==16,"odd live11 and independentDataMask16"))return false;
    inventory={Scroll(9,2,false)};
    if(!Check(SelectSpecialtyChange(50,11,1,255,inventory,selected)&&PlanOwnedItemConsumption(inventory[0],1)==OwnedItemConsumption::Quiet,"nonplural partialcallback quiet still permits specialty flow"))return false;
    inventory.clear();
    if(!Check(!SelectSpecialtyChange(50,11,2,2,inventory,selected)&&!selected.itemId&&!selected.specialty&&!selected.databaseMask,"missing657 preserves all operation outputs"))return false;
    SkillResetState state;state.characterClass=2;state.specialty=7;state.level=50;state.points=17;state.slots[30]={true,1,0};
    const auto even=PlanSpecialtyChangeSkills(state,7),odd=PlanSpecialtyChangeSkills(state,11);
    if(!Check(even.status==SkillResetStatus::Ready&&odd.status==SkillResetStatus::Ready&&even.explicitState.points==17&&odd.explicitState.points==17&&
        even.explicitState.slots[30].present&&even.explicitState.slots[30].rank==1&&odd.events.size()==1&&odd.events.front().kind==SkillResetEventKind::AutomaticLearn&&odd.events.front().index==30,"neutral class2 retains skills/points and actual occupation attempt"))return false;
    state.characterClass=0;state.slots[18]={true,2,0};state.slots[35]={true,1,0};
    const auto forced=PlanSpecialtyChangeSkills(state,7);std::vector<unsigned> reset;
    for(const auto& event:forced.events)if(event.kind==SkillResetEventKind::ResetNotice){if(!Check(event.forced,"specialtypost-pass has no refund"))return false;reset.push_back(event.index);}
    if(!Check(forced.status==SkillResetStatus::Ready&&reset==std::vector<unsigned>({18,35})&&forced.explicitState.points==17,"safe18then35 policy distinct from unsafebulk60"))return false;
    const auto retained=PlanSpecialtyChangeSkills(state,11);
    if(!Check(retained.explicitState.slots[18].rank==2&&retained.explicitState.slots[35].rank==1&&
        std::none_of(retained.events.begin(),retained.events.end(),[](const SkillResetEvent& event){return event.kind==SkillResetEventKind::ResetNotice;}),"new11 does notforce18/35"))return false;
    state.characterClass=1;state.slots[4]={true,3,0};state.slots[61]={true,2,0};
    const auto mage=PlanSpecialtyChangeSkills(state,7);reset.clear();for(const auto& event:mage.events)if(event.kind==SkillResetEventKind::ResetNotice)reset.push_back(event.index);
    if(!Check(mage.status==SkillResetStatus::Ready&&reset==std::vector<unsigned>({61})&&mage.explicitState.slots[4].rank==3&&mage.explicitState.points==17,"mage61forcewithoutbulk4refundorclone"))return false;
    using R=protocol::main_to_client::specialty_change::Result;
    if(!Check(protocol::EncodeSpecialtyChanged(7)==std::array<std::uint8_t,5>{{5,0,68,38,7}}&&
        protocol::EncodeSpecialtyChangeResult(R::Rejected)==std::array<std::uint8_t,5>{{5,0,68,106,1}}&&
        protocol::EncodeSpecialtyChangeResult(R::Success)==std::array<std::uint8_t,5>{{5,0,68,106,0}}&&
        protocol::EncodeSpecialtyChangeWrite(0x78563412u,16)==std::array<std::uint8_t,8>{{8,0,15,0x12,0x34,0x56,0x78,16}}&&
        protocol::EncodeSpecialtyChangeAction(0x78563412u)==std::array<std::uint8_t,8>{{8,0,73,0x12,0x34,0x56,0x78,28}},"independent byte-literal packetwidths/order"))return false;
    std::uint8_t decoded=99;const std::uint8_t raw=0;
    if(!Check(!protocol::DecodeSpecialtyChange(7,nullptr,1,decoded)&&decoded==99&&!protocol::DecodeSpecialtyChange(7,&raw,0,decoded)&&decoded==99,"boundedmalformeddecoderdoesnotmanufacturestackselector"))return false;
    for(unsigned row=0;row<256;++row){const auto encoded=CClientHandshake::EncodeByte(static_cast<std::uint8_t>(row),255);if(!Check(protocol::DecodeSpecialtyChange(static_cast<std::uint8_t>(row),&encoded,1,decoded)&&decoded==255,"oneBYTErequestcodeckeepsunsigned255"))return false;}
    return true;
}
