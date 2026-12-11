#include "mainsvrt/world/Cooking.h"
#include "mainsvrt/protocol/Cooking.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <array>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {
using namespace mainsvrt;
bool Check(bool condition,const char* name)
{
    if (!condition) std::fprintf(stderr,"Cooking: %s\n",name);
    return condition;
}
protocol::InventoryItem Item(std::uint32_t id,std::uint16_t index,std::uint32_t quantity,bool currency=false)
{
    protocol::InventoryItem item{id,index,0,0,quantity,0,true};
    item.currency=currency;
    return item;
}
std::vector<protocol::InventoryItem> Inventory()
{
    return {Item(1,239,13),Item(2,240,12),Item(3,241,12),Item(4,443,18),
        Item(5,444,12),Item(6,445,12),Item(7,446,11),Item(8,31,5000,true)};
}
bool Recipes()
{
    CookingPlan plan;
    CookingAmounts q{{1,1,1,1,1,1,1}};
    if (!Check(BuildCookingPlan(0,q,plan) && plan.ingredientCount==3 && plan.outputCount==7 &&
        plan.ingredients[0].index==239 && plan.ingredients[0].quantity==3 &&
        plan.ingredients[1].index==240 && plan.ingredients[1].quantity==2 &&
        plan.ingredients[2].index==241 && plan.ingredients[2].quantity==2 && plan.fee==2330,
        "mode0 grouped239/240/241 and literal weighted2330 fee")) return false;
    for (std::size_t i=0;i<plan.outputCount;++i) {
        const std::uint32_t amounts[]{5,2,1,1,1,1,1};
        if (!Check(plan.outputs[i].index==266+i && plan.outputs[i].quantity==amounts[i],
            "fullDWORD output266..272, not narrowed10..16")) return false;
    }
    if (!Check(BuildCookingPlan(1,q,plan) && plan.ingredientCount==4 && plan.outputCount==2 &&
        plan.ingredients[0].index==443 && plan.ingredients[0].quantity==8 &&
        plan.ingredients[1].index==444 && plan.ingredients[1].quantity==2 &&
        plan.ingredients[2].index==445 && plan.ingredients[2].quantity==2 &&
        plan.ingredients[3].index==446 && plan.ingredients[3].quantity==1 && plan.fee==1000 &&
        plan.outputs[0].index==446 && plan.outputs[0].quantity==1 &&
        plan.outputs[1].index==447 && plan.outputs[1].quantity==2,
        "mode1 alternate447 inputs and consumed-before-produced446")) return false;
    q={{1,0,0,0,0,0,0}};
    if (!Check(BuildCookingPlan(1,q,plan) && !plan.fee && plan.outputs[0].quantity==1 &&
        !plan.outputs[1].quantity,"first mode1 column is zero fee but still has a wallet callback")) return false;
    q.fill(65535);
    if (!Check(BuildCookingPlan(0,q,plan) && plan.fee==152696550 && plan.outputs[0].quantity==327675 &&
        BuildCookingPlan(1,q,plan) && plan.fee==65535000 && plan.ingredients[0].quantity==524280,
        "legalWORD maxima retain signed-safe sums/products")) return false;
    q={};
    return Check(!BuildCookingPlan(0,q,plan) && !BuildCookingPlan(1,q,plan) &&
        !BuildCookingPlan(2,q,plan),"empty or unknown recipe is rejected");
}
bool Funding()
{
    auto inventory=Inventory();
    CookingPlan plan;CookingFunding funding;
    BuildCookingPlan(0,CookingAmounts{{1,1,1,1,1,1,1}},plan);
    if (!Check(FundCookingPlan(plan,inventory,8,funding) &&
        funding.ingredientIds==std::array<std::uint32_t,4>{{1,2,3,0}} && funding.walletId==8,
        "stable IIDs preserve debit order without retaining vector iterators")) return false;
    inventory[0].quantity=2;
    inventory.insert(inventory.begin()+1,Item(9,239,2));
    // Restore signed IID map order; two stacks of2 do not fund required3.
    const auto duplicate=inventory[1];inventory.erase(inventory.begin()+1);inventory.push_back(duplicate);
    if (!Check(!FundCookingPlan(plan,inventory,8,funding),"insufficient stacks are not aggregated")) return false;
    inventory=Inventory();inventory[0].quantity=0x80000000u;
    if (!Check(!FundCookingPlan(plan,inventory,8,funding),"high-bit ingredient Num is signed-negative")) return false;
    inventory=Inventory();inventory[7].quantity=0x80000000u;
    if (!Check(!FundCookingPlan(plan,inventory,8,funding),"high-bit wallet Num is signed-negative")) return false;
    inventory=Inventory();
    BuildCookingPlan(1,CookingAmounts{{1,0,0,0,0,0,0}},plan);
    if (!Check(!FundCookingPlan(plan,inventory,0,funding),"wallet pointer mandatory at fee0")) return false;
    inventory[7].quantity=0;
    return Check(FundCookingPlan(plan,inventory,8,funding) && funding.walletId==8,
        "existing zero wallet passes signed0 funding and must later invoke its zero callback");
}
bool PendingAndClock()
{
    const auto inventory=Inventory();
    CookingState state;
    std::uint32_t deadline=77;
    const CookingAmounts all{{1,1,1,1,1,1,1}};
    if (!Check(BeginCooking(state,deadline,1000,0,all,false,inventory,8)==CookingStart::Started &&
        state.mode==1 && deadline==11000 && state.amounts==all,"start storesmode+1/deadline without debit")) return false;
    CookingAmounts replacement{{2,1,0,99,99,99,99}};
    if (!Check(BeginCooking(state,deadline,2000,1,replacement,true,inventory,8)==CookingStart::Busy &&
        state.mode==1 && deadline==11000 && state.amounts==CookingAmounts{{2,1,0,0,0,0,0}},
        "busy mode1 overwrites all counts but preserves original mode and deadline")) return false;
    CookingPlan plan;
    if (!Check(TakeDueCooking(state,true,deadline,10999,plan)==CookingVisit::NotDue && state.mode==1 &&
        TakeDueCooking(state,true,deadline,11000,plan)==CookingVisit::Ready && state.mode==0 &&
        plan.outputs[0].index==266 && plan.outputs[0].quantity==10 && plan.fee==30,
        "old mode0 finalizes the replaced busy request counts at unsigned deadline equality")) return false;
    if (!Check(BeginCooking(state,deadline,3000,0,all,false,inventory,8)==CookingStart::Started,
        "new producer reinitializes stored mode and deadline")) return false;
    const auto retained=state.amounts;const auto due=deadline;
    if (!Check(TakeDueCooking(state,false,deadline,deadline+1,plan)==CookingVisit::NotDue &&
        state.mode==1 && state.amounts==retained && deadline==due,
        "cancel only clears active bits; no pending fields are discarded")) return false;
    BeginCooking(state,deadline,4000,0,CookingAmounts{},true,inventory,8);
    if (!Check(TakeDueCooking(state,true,deadline,deadline,plan)==CookingVisit::Rejected && state.mode==0,
        "busy zero quantities cause callback failure before mutation")) return false;
    BeginCooking(state,deadline,0xfffffff0u,0,all,false,inventory,8);
    if (!Check(deadline==9984 && TakeDueCooking(state,true,deadline,0xfffffff1u,plan)==CookingVisit::Ready,
        "raw unsigned wrap comparison is not elapsed-time arithmetic")) return false;
    state={};
    if (!Check(TakeDueCooking(state,true,0,1,plan)==CookingVisit::Rejected && state.mode==0xffffffffu,
        "predecrement preserves DWORD underflow for an uninitialized producer mode")) return false;
    state.mode=2;deadline=123;state.amounts=all;
    if (!Check(BeginCooking(state,deadline,999,2,all,true,inventory,8)==CookingStart::InvalidMode &&
        state.mode==2 && deadline==123 && state.amounts==CookingAmounts{},
        "invalid mode stores zero locals without installing a new job")) return false;
    return true;
}
bool DebitFamilies()
{
    auto item=Item(1,239,5);
    if (!Check(PlanCookingDebit(item,1)==CookingDebit::Quantity && PlanCookingDebit(item,0)==CookingDebit::Quantity &&
        PlanCookingDebit(item,5)==CookingDebit::Erase,"pluralGeneral partial/zero callback and full depletion")) return false;
    item.stackable=false;
    if (!Check(PlanCookingDebit(item,1)==CookingDebit::Quiet && PlanCookingDebit(item,5)==CookingDebit::Erase,
        "nonplural426C10 partial is quiet, full depletes")) return false;
    item.currency=true;
    if (!Check(PlanCookingDebit(item,0)==CookingDebit::Quantity && PlanCookingDebit(item,1)==CookingDebit::Quantity,
        "Money ignores definitionplural for its quantity callback")) return false;
    item.quantity=0;
    if (!Check(PlanCookingDebit(item,0)==CookingDebit::Erase,"zeroMoney plus zero fee invokes Data3, not Data8")) return false;
    item=Item(1,239,5);item.weapon.present=true;item.prefix=7;item.version=145;
    item.weapon.maximumEndurance=12;item.weapon.extraAttack=1;item.weapon.extraMagic=2;
    item.weapon.extraHit=3;item.weapon.upgradeRate=5;item.weapon.upgradeLevel=6;item.weapon.protection=0x23;
    if (!Check(PlanCookingDebit(item,1)==CookingDebit::Quiet && PlanCookingDebit(item,5)==CookingDebit::Erase &&
        protocol::MakeItemDestructionMetadata(item).words==std::array<std::uint32_t,3>{{0x070c9101,0x02000300,0x23060500}},
        "weapon+78 quiet partial and full class-specific deletion words")) return false;
    item.weapon={};item.armor.present=true;item.armor.maximumEndurance=12;
    item.armor.extraDefense=4;item.armor.extraDodge=1;item.armor.protection=0x23;
    if (!Check(PlanCookingDebit(item,1)==CookingDebit::Quiet &&
        protocol::MakeItemDestructionMetadata(item).words==std::array<std::uint32_t,3>{{0x070c9100,0x00040001,0x23000000}},
        "armor+78 packing reuse agrees with raw callback")) return false;
    item.armor={};item.ornament=true;
    return Check(PlanCookingDebit(item,1)==CookingDebit::Quiet &&
        protocol::MakeItemDestructionMetadata(item).words==std::array<std::uint32_t,3>{{0x07009100,0,0}},
        "ornament+78 keeps its distinct prefix/version words");
}
bool PacketsAndDiagnostics()
{
    using namespace mainsvrt::protocol;
    if (!Check(EncodeCookingStarted()==std::array<std::uint8_t,4>{{4,0,67,49}} &&
        EncodeCookingFailure(1)==std::array<std::uint8_t,5>{{5,0,68,51,1}} &&
        EncodeCookingFailure(255)==std::array<std::uint8_t,5>{{5,0,68,51,255}},
        "literal49/51 packets retain complete requested/decremented modeBYTE")) return false;
    std::array<std::uint8_t,15> bytes{{0,0x34,0x12,2,0,3,0,4,0,5,0,6,0,255,255}};
    for (auto& byte:bytes) byte=CClientHandshake::EncodeByte(7,byte);
    CookingRequest request;request.mode=9;request.amounts.fill(77);
    if (!Check(DecodeCookingRequest(7,bytes.data(),14,request)==CookingDecode::Malformed && request.mode==9 &&
        request.amounts[0]==77 && DecodeCookingRequest(7,bytes.data(),15,request)==CookingDecode::Complete &&
        request.mode==0 && request.amounts==std::array<std::uint16_t,7>{{0x1234,2,3,4,5,6,65535}},
        "row-decoded little-endianWORDs and atomic malformed rejection")) return false;
    bytes[0]=CClientHandshake::EncodeByte(7,1);
    if (!Check(DecodeCookingRequest(7,bytes.data(),7,request)==CookingDecode::Complete && request.mode==1 &&
        !request.amounts[3] && !request.amounts[6],"mode1 decoder zeroes unused columns")) return false;
    bytes[0]=CClientHandshake::EncodeByte(7,2);
    if (!Check(DecodeCookingRequest(7,bytes.data(),1,request)==CookingDecode::InvalidMode && request.mode==2 &&
        request.amounts==std::array<std::uint16_t,7>{},"invalid mode needs no inventedWORD payload")) return false;
    return Check(std::strcmp(CookingInsertErrorFormat(0,5),
        "Cooking() item insert error (PID (%d), 1(%d), 2(%d), 3(%d), 4(%d), 5(%d), 66(%d), 77(%d)")==0 &&
        std::strcmp(CookingInsertErrorFormat(1,1),"Cooking() item insert error (PID (%d), 1(%d), 22(%d)")==0 &&
        !CookingInsertErrorFormat(1,2) && !CookingInsertErrorFormat(2,0),
        "exact unusual diagnostic labels and bounded format selection");
}
}

bool RunCookingTests()
{
    return Recipes() && Funding() && PendingAndClock() && DebitFamilies() && PacketsAndDiagnostics();
}
