#include "mainsvrt/world/RewardBoxes.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/OwnedItemConsumption.h"
#include "mainsvrt/protocol/RewardBoxes.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <array>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

namespace {
using namespace mainsvrt;
bool CheckRewardBox(bool value,const char* text)
{if(!value)std::fprintf(stderr,"Reward boxes: %s\n",text);return value;}
protocol::InventoryItem Box(std::uint32_t iid,std::uint16_t index,std::uint32_t quantity)
{protocol::InventoryItem item{};item.id=iid;item.index=index;item.quantity=quantity;item.info=136;item.version=197;item.stackable=true;return item;}
bool Same(const RewardBoxReward& value,int index,int quantity)
{return value.index==index && value.quantity==quantity;}
struct ExpectedBand {RewardBoxKind kind;std::uint32_t first,last;int regularIndex,regularCount,alternateIndex,alternateCount;};
// Literal corpus from the Original branch and call-frame evidence, independent
//of production table symbols. Both sides of every inclusive boundary execute.
constexpr ExpectedBand expected[]{
    {RewardBoxKind::Small,1,50,523,1,332,1}, {RewardBoxKind::Small,51,120,332,1,221,1},
    {RewardBoxKind::Small,121,200,329,1,329,1}, {RewardBoxKind::Small,201,300,331,1,331,1},
    {RewardBoxKind::Small,301,400,327,1,327,1}, {RewardBoxKind::Small,401,450,221,1,220,1},
    {RewardBoxKind::Small,451,4450,638,1,241,1}, {RewardBoxKind::Small,4451,19450,517,1,447,1},
    {RewardBoxKind::Small,19451,24450,241,1,207,1}, {RewardBoxKind::Small,24451,39450,447,1,206,1},
    {RewardBoxKind::Small,39451,74450,31,2000,31,1000}, {RewardBoxKind::Small,74451,94450,48,20,48,10},
    {RewardBoxKind::Small,94451,100000,31,20000,31,10000},
    {RewardBoxKind::Large,1,200,48,150,48,100}, {RewardBoxKind::Large,201,550,31,20000,31,10000},
    {RewardBoxKind::Large,551,700,447,10,206,1}, {RewardBoxKind::Large,701,750,241,10,207,1},
    {RewardBoxKind::Large,751,900,517,10,447,10}, {RewardBoxKind::Large,901,940,638,1,241,10},
    {RewardBoxKind::Large,941,955,327,1,220,1}, {RewardBoxKind::Large,956,970,331,1,327,1},
    {RewardBoxKind::Large,971,980,329,1,331,1}, {RewardBoxKind::Large,981,990,332,1,329,1},
    {RewardBoxKind::Large,991,995,523,1,332,1}, {RewardBoxKind::Large,996,1000,221,1,523,1}
};
} // namespace

bool RunRewardBoxTests()
{
    using namespace mainsvrt;
    using Kind=RewardBoxKind;using Command=RewardBoxCommand;using Variant=RewardBoxVariant;using Action=RewardBoxAction;
    for(const auto& band:expected)for(const auto roll:{band.first,band.last}) {
        RewardBoxReward value;
        if(!CheckRewardBox(ClassifyRewardBoxRoll(band.kind,Variant::Regular,roll,value)&&Same(value,band.regularIndex,band.regularCount),"Original regular boundary/index/count")||
           !CheckRewardBox(ClassifyRewardBoxRoll(band.kind,Variant::Alternate,roll,value)&&Same(value,band.alternateIndex,band.alternateCount),"Original alternate boundary/index/count"))return false;
    }
    RewardBoxReward value{999,77};
    if(!CheckRewardBox(!ClassifyRewardBoxRoll(Kind::Small,Variant::Regular,0,value)&&Same(value,999,77)&&
        !ClassifyRewardBoxRoll(Kind::Small,Variant::Regular,100001,value)&&Same(value,999,77),"bounded classifier cannot manufacture an out-of-range draw"))return false;
    unsigned draws=0;
    if(!CheckRewardBox(DrawRewardBoxReward(Kind::Small,Variant::Regular,[&]{++draws;return 0u;},value)&&Same(value,523,1)&&draws==1,"raw zero maps to inclusive one with exactly one draw")||
       !CheckRewardBox(DrawRewardBoxReward(Kind::Small,Variant::Regular,[&]{++draws;return 0xffffffffu;},value)&&Same(value,31,2000)&&draws==2,"unsigned fullDWORD modulus differs from signed/shifted RNG")||
       !CheckRewardBox(DrawRewardBoxReward(Kind::Large,Variant::Alternate,[&]{++draws;return 0xffffffffu;},value)&&Same(value,31,10000)&&draws==3,"large unsigned modulus")||
       !CheckRewardBox(DrawRewardBoxReward(Kind::Large,Variant::Regular,[&]{++draws;return 0x80000000u;},value)&&Same(value,447,10)&&draws==4,"high-bit raw DWORD is not negative/shifted")||
       !CheckRewardBox(!DrawRewardBoxReward(Kind::Small,Variant::Regular,{},value)&&draws==4,"no private random fallback"))return false;

    std::vector<protocol::InventoryItem> inventory{Box(2,663,2),Box(0xffffffffu,663,1),Box(0x80000000u,663,0),Box(1,663,0xffffffffu)};
    RewardBoxState state;state.authorization=0x80000000u;
    if(!CheckRewardBox(BeginRewardBox(state,Kind::Small,Command::Open,Variant::Regular,1,inventory).action==Action::Quiet&&state.authorization==0x80000000u,"unarmed open leaves unrelated state untouched"))return false;
    const auto arm=BeginRewardBox(state,Kind::Small,Command::Arm,Variant::Alternate,60,{});
    if(!CheckRewardBox(arm.action==Action::Armed&&state.authorization==0x80000200u&&arm.sourceIndex==0,"arm precedes capacity/source lookup")||
       !CheckRewardBox(BeginRewardBox(state,Kind::Small,Command::Arm,Variant::Alternate,60,{}).action==Action::Armed&&state.authorization==0x80000200u,"repeated arm is idempotent")||
       !CheckRewardBox(BeginRewardBox(state,Kind::Large,Command::Open,Variant::Regular,1,inventory).action==Action::Quiet&&state.authorization==0x80000200u,"other box cannot consume this authorization"))return false;
    auto admitted=BeginRewardBox(state,Kind::Small,Command::Open,Variant::Regular,59,inventory);
    if(!CheckRewardBox(admitted.action==Action::Exchange&&admitted.sourceId==0xffffffffu&&admitted.sourceIndex==663&&state.authorization==0x80000000u,"first signedIID with signed positive count; latch consumed"))return false;
    BeginRewardBox(state,Kind::Small,Command::Arm,Variant::Regular,0,{});
    admitted=BeginRewardBox(state,Kind::Small,Command::Open,Variant::Regular,60,{});
    if(!CheckRewardBox(admitted.action==Action::CapacityRejected&&admitted.sourceIndex==0&&state.authorization==0x80000000u,"capacity before missing source, with lost authorization")||
       !CheckRewardBox(BeginRewardBox(state,Kind::Small,Command::Open,Variant::Regular,59,inventory).action==Action::Quiet,"capacity rejection does not restore authorization"))return false;
    BeginRewardBox(state,Kind::Large,Command::Arm,Variant::Regular,0,{});
    if(!CheckRewardBox(BeginRewardBox(state,Kind::Large,Command::Open,Variant::Alternate,0,inventory).action==Action::Quiet&&state.authorization==0x80000000u,"missing690 is quiet and loses only its latch"))return false;
    for(const auto kind:{Kind::Small,Kind::Large})for(const auto variant:{Variant::Regular,Variant::Alternate}) {
        const auto index=static_cast<std::uint16_t>(kind==Kind::Small?(variant==Variant::Regular?663:664):(variant==Variant::Regular?689:690));
        auto retained=Box(0,index,2);retained.stackable=false;retained.invalidated=true;
        BeginRewardBox(state,kind,Command::Arm,variant,0,{});
        admitted=BeginRewardBox(state,kind,Command::Open,variant,1,{retained});
        if(!CheckRewardBox(admitted.action==Action::Exchange&&admitted.sourceId==0&&admitted.sourceIndex==index,"lookup adds no Info/family/invalidated/IID-zero guard"))return false;
    }
    if(!CheckRewardBox(RewardBoxUsedSlots(60,0)==60&&RewardBoxUsedSlots(60,1)==59&&RewardBoxUsedSlots(0,1)==-1&&
        RewardBoxUsedSlots(0x80000000u,0)==(std::numeric_limits<std::int32_t>::min)(),"capacity subtracts DWORD operands then compares signed; no invented Money exemption"))return false;

    using Message=protocol::main_to_client::rewardBox::CapacityMessage;
    if(!CheckRewardBox(protocol::EncodeRewardBoxCapacityMessage(Message::Capacity)==std::array<std::uint8_t,4>{{4,0,67,40}}&&
        protocol::EncodeRewardBoxCapacityMessage(Message::Followup)==std::array<std::uint8_t,4>{{4,0,67,17}}&&
        protocol::main_to_db::rewardBox::sourceReason==9&&protocol::main_to_db::rewardBox::rewardReason==2,"literal capacity notices and independent source/reward reasons"))return false;
    for(const auto row:{std::uint8_t{0},std::uint8_t{7},std::uint8_t{255}})for(unsigned selector=0;selector<256;++selector) {
        const std::uint8_t body[]{CClientHandshake::EncodeByte(row,static_cast<std::uint8_t>(selector)),99};
        protocol::RewardBoxRequest decoded;
        if(!CheckRewardBox(protocol::DecodeRewardBoxRequest(row,body,sizeof body,decoded)&&decoded.selector==selector&&
            decoded.command==(selector==2?Command::Arm:Command::Open)&&decoded.variant==(selector?Variant::Alternate:Variant::Regular),"one unsigned byte, aliases through255, arm2, ignored trailing byte"))return false;
    }
    protocol::RewardBoxRequest unchanged;unchanged.selector=99;const std::uint8_t byte=0;
    if(!CheckRewardBox(!protocol::DecodeRewardBoxRequest(0,nullptr,1,unchanged)&&unchanged.selector==99&&
        !protocol::DecodeRewardBoxRequest(0,&byte,0,unchanged)&&unchanged.selector==99,"missing byte does not manufacture an Original stack selector"))return false;

    std::vector<std::string> events;unsigned attempts=0;std::uint32_t sourceQuantity=2;
    RewardBoxExchangeHooks hooks;
    hooks.consume=[&](std::uint32_t amount){events.push_back("consume");sourceQuantity-=amount;};
    hooks.create=[&](const GeneratedItemRequest& request,protocol::InventoryItem& item) {
        ++attempts;events.push_back("create");
        if(request.index!=48||request.prefix||request.quantity!=20||request.version!=-1)return RewardBoxCreation::Unsupported;
        if(attempts<3)return RewardBoxCreation::Null;
        item.index=48;item.quantity=20;return RewardBoxCreation::Created;
    };
    hooks.insert=[&](protocol::InventoryItem&){events.push_back("insert");return 1;};
    hooks.invalidate=[&](protocol::InventoryItem& item){item.invalidated=true;events.push_back("invalidate");};
    hooks.diagnostic=[&](RewardBoxFailure failure){events.push_back(failure==RewardBoxFailure::Creation?"create-error":"insert-error");};
    auto exchange=ExchangeRewardBox({48,20},hooks);
    if(!CheckRewardBox(exchange.status==RewardBoxExchangeStatus::Inserted&&exchange.createAttempts==3&&sourceQuantity==1&&draws==4&&
        events==std::vector<std::string>({"consume","create","create-error","create","create-error","create","insert"}),"consume once before same factory retries; no reroll or refund"))return false;
    events.clear();attempts=0;sourceQuantity=1;
    hooks.create=[&](const GeneratedItemRequest&,protocol::InventoryItem&){++attempts;events.push_back("create");return RewardBoxCreation::Null;};
    exchange=ExchangeRewardBox({48,20},hooks);
    if(!CheckRewardBox(exchange.status==RewardBoxExchangeStatus::CreationFailed&&exchange.createAttempts==5&&attempts==5&&sourceQuantity==0&&events.size()==11&&events.front()=="consume"&&events.back()=="create-error","five null failures keep source exhausted, one diagnostic each"))return false;
    events.clear();sourceQuantity=2;
    hooks.create=[&](const GeneratedItemRequest&,protocol::InventoryItem&){events.push_back("create");return RewardBoxCreation::Created;};
    hooks.insert=[&](protocol::InventoryItem&){events.push_back("insert");return 2;};
    exchange=ExchangeRewardBox({48,20},hooks);
    if(!CheckRewardBox(exchange.status==RewardBoxExchangeStatus::InsertionFailed&&exchange.createAttempts==1&&sourceQuantity==1&&
        events==std::vector<std::string>({"consume","create","insert","invalidate","insert-error"}),"nonnull insertion failure invalidates once; no retry/refund"))return false;
    events.clear();sourceQuantity=2;
    hooks.create=[&](const GeneratedItemRequest&,protocol::InventoryItem&){events.push_back("unsupported");return RewardBoxCreation::Unsupported;};
    exchange=ExchangeRewardBox({48,20},hooks);
    if(!CheckRewardBox(exchange.status==RewardBoxExchangeStatus::UnsupportedCreation&&exchange.createAttempts==1&&sourceQuantity==1&&events==std::vector<std::string>({"consume","unsupported"}),"unrecovered factory status is explicit, never mislabeled as Original null"))return false;
    const auto before=events;
    if(!CheckRewardBox(ExchangeRewardBox({48,20},{}).status==RewardBoxExchangeStatus::InvalidCallbacks&&events==before,"invalid internal hook set has no partial side effects"))return false;

    CItemDefinitions definitions;definitions.Register(48,InventoryItemKind::General,2,true);definitions.Register(31,InventoryItemKind::Currency,2,true);
    CItemDefinitions::Prefix prefix;definitions.RegisterPrefix(0,prefix);
    protocol::InventoryItem reward{};
    if(!CheckRewardBox(CreateGeneratedItem(definitions,1,197,{48,0,10,-1},reward)==GeneratedItemStatus::Created&&
        !reward.prefixResolved&&!reward.prefix&&!reward.info&&!reward.version&&reward.quantity==10,"normal General factory prefix0 is null and country1 version remains0"))return false;
    reward.id=0x78563412u;
    if(!CheckRewardBox(protocol::EncodeClientItemInsertion(reward)==std::vector<std::uint8_t>({18,0,7,0x12,0x34,0x56,0x78,48,0,0,0,0,0,0,10,0,0,0})&&
        protocol::EncodeItemInsertion(0x11223344u,reward,2)==std::array<std::uint8_t,25>{{25,0,6,0x12,0x34,0x56,0x78,48,0,0,0,0,0,0,10,0,0,0,0,0,0x44,0x33,0x22,0x11,2}},"literal new General client18/Data25 reason2 rows"))return false;
    if(!CheckRewardBox(CreateGeneratedItem(definitions,1,197,{31,0,10000,-1},reward)==GeneratedItemStatus::Created&&reward.currency&&reward.stackable&&reward.quantity==10000&&!reward.version&&!reward.prefixResolved,"Money uses common factory defaults with distinct currency ownership"))return false;
    CItemDefinitions::Weapon weapon;weapon.maximumEndurance=12;definitions.RegisterWeapon(517,2,weapon);
    if(!CheckRewardBox(CreateGeneratedItem(definitions,1,197,{517,0,10,-1},reward)==GeneratedItemStatus::Created&&reward.weapon.present&&reward.prefixResolved&&reward.quantity==1&&reward.weapon.maximumEndurance==12&&
        protocol::EncodeClientItemInsertion(reward).size()==29,"definition controls family/quantity; a gear reward must not use a common18B packet"))return false;
    auto nonplural=Box(1,663,2);nonplural.stackable=false;
    events.clear();hooks.consume=[&](std::uint32_t amount){events.push_back("consume");if(PlanOwnedItemConsumption(nonplural,amount)!=OwnedItemConsumption::Quiet)nonplural.quantity-=amount;};
    hooks.create=[](const GeneratedItemRequest&,protocol::InventoryItem&){return RewardBoxCreation::Created;};hooks.insert=[](protocol::InventoryItem&){return 1;};
    if(!CheckRewardBox(ExchangeRewardBox({48,20},hooks).status==RewardBoxExchangeStatus::Inserted&&nonplural.quantity==2&&events==std::vector<std::string>({"consume"}),"nonplural partial callback stays quiet but does not suppress the captured exchange"))return false;
    return true;
}
