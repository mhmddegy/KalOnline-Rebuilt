#include "mainsvrt/world/RewardBoxes.h"
#include "mainsvrt/protocol/CharacterInventory.h"

#include <cstring>

namespace mainsvrt {
namespace {
struct RewardBand {
    std::uint32_t maximum;
    RewardBoxReward regular, alternate;
};
// Complete instruction-reviewed456750/46D570 tables. Quantities are factory
// operands; the selected definition still owns plurality/family initialization.
constexpr RewardBand smallRewards[]{
    {50,{523,1},{332,1}}, {120,{332,1},{221,1}},
    {200,{329,1},{329,1}}, {300,{331,1},{331,1}},
    {400,{327,1},{327,1}}, {450,{221,1},{220,1}},
    {4450,{638,1},{241,1}}, {19450,{517,1},{447,1}},
    {24450,{241,1},{207,1}}, {39450,{447,1},{206,1}},
    {74450,{31,2000},{31,1000}}, {94450,{48,20},{48,10}},
    {100000,{31,20000},{31,10000}}
};
constexpr RewardBand largeRewards[]{
    {200,{48,150},{48,100}}, {550,{31,20000},{31,10000}},
    {700,{447,10},{206,1}}, {750,{241,10},{207,1}},
    {900,{517,10},{447,10}}, {940,{638,1},{241,10}},
    {955,{327,1},{220,1}}, {970,{331,1},{327,1}},
    {980,{329,1},{331,1}}, {990,{332,1},{329,1}},
    {995,{523,1},{332,1}}, {1000,{221,1},{523,1}}
};
std::int32_t Signed(std::uint32_t bits) noexcept
{
    std::int32_t value;
    std::memcpy(&value,&bits,sizeof value);
    return value;
}
std::uint32_t Authorization(RewardBoxKind kind) noexcept
{
    switch(kind) {
    case RewardBoxKind::Small:return 0x200;
    case RewardBoxKind::Large:return 0x400;
    }
    return 0;
}
bool ValidVariant(RewardBoxVariant variant) noexcept
{return variant==RewardBoxVariant::Regular || variant==RewardBoxVariant::Alternate;}
template<std::size_t Size>
bool FindReward(const RewardBand (&bands)[Size],RewardBoxVariant variant,
    std::uint32_t roll,RewardBoxReward& output) noexcept
{
    for(const auto& band:bands) {
        if(roll<=band.maximum) {
            output=variant==RewardBoxVariant::Regular?band.regular:band.alternate;
            return true;
        }
    }
    return false;
}
} // namespace

std::int32_t RewardBoxUsedSlots(std::uint32_t mapSize,std::uint32_t questExemptions) noexcept
{return Signed(mapSize-questExemptions);}

RewardBoxAdmission BeginRewardBox(RewardBoxState& state,RewardBoxKind kind,
    RewardBoxCommand command,RewardBoxVariant variant,std::int32_t usedSlots,
    const std::vector<protocol::InventoryItem>& inventory) noexcept
{
    RewardBoxAdmission result;
    const auto mask=Authorization(kind);
    if(!mask || !ValidVariant(variant))return result;
    if(command==RewardBoxCommand::Arm) {
        state.authorization|=mask;
        result.action=RewardBoxAction::Armed;
        return result;
    }
    if(command!=RewardBoxCommand::Open || !(state.authorization&mask))return result;
    state.authorization&=~mask; // Failure below never restores authorization.
    if(usedSlots>=60) {
        result.action=RewardBoxAction::CapacityRejected;
        return result;
    }
    const bool alternate=variant==RewardBoxVariant::Alternate;
    result.sourceIndex=static_cast<std::uint16_t>(
        kind==RewardBoxKind::Small?(alternate?664:663):(alternate?690:689));
    bool found=false;
    for(const auto& item:inventory) {
        //45D1E0 checks neither Info nor validity/family. Retained invalidated
        //map bodies remain in the census and can still satisfy this lookup.
        if(!item.SupportsGenericItemOperations() || item.index!=result.sourceIndex || Signed(item.quantity)<1)continue;
        if(!found || Signed(item.id)<Signed(result.sourceId)) {
            found=true;
            result.sourceId=item.id;
        }
    }
    if(found)result.action=RewardBoxAction::Exchange;
    return result;
}

std::uint32_t RewardBoxRollMaximum(RewardBoxKind kind) noexcept
{
    switch(kind) {
    case RewardBoxKind::Small:return 100000;
    case RewardBoxKind::Large:return 1000;
    }
    return 0;
}

bool ClassifyRewardBoxRoll(RewardBoxKind kind,RewardBoxVariant variant,
    std::uint32_t inclusiveRoll,RewardBoxReward& reward) noexcept
{
    if(!ValidVariant(variant) || !inclusiveRoll || inclusiveRoll>RewardBoxRollMaximum(kind))return false;
    switch(kind) {
    case RewardBoxKind::Small:return FindReward(smallRewards,variant,inclusiveRoll,reward);
    case RewardBoxKind::Large:return FindReward(largeRewards,variant,inclusiveRoll,reward);
    }
    return false;
}

bool DrawRewardBoxReward(RewardBoxKind kind,RewardBoxVariant variant,
    const RewardBoxRandom& next,RewardBoxReward& reward)
{
    const auto maximum=RewardBoxRollMaximum(kind);
    if(!maximum || !ValidVariant(variant) || !next)return false;
    //406E10 uses the unshifted496C80 DWORD and unsigned inclusive modulus.
    return ClassifyRewardBoxRoll(kind,variant,next()%maximum+1,reward);
}

RewardBoxExchangeResult ExchangeRewardBox(const RewardBoxReward& reward,
    const RewardBoxExchangeHooks& hooks)
{
    RewardBoxExchangeResult result;
    if(!hooks.consume || !hooks.create || !hooks.insert || !hooks.invalidate || !hooks.diagnostic)return result;
    const GeneratedItemRequest request{reward.index,0,reward.quantity,-1};
    hooks.consume(1);
    constexpr unsigned maximumAttempts=5;
    for(unsigned attempt=0;attempt<maximumAttempts;++attempt) {
        ++result.createAttempts;
        protocol::InventoryItem item{};
        const auto created=hooks.create(request,item);
        if(created==RewardBoxCreation::Unsupported) {
            result.status=RewardBoxExchangeStatus::UnsupportedCreation;
            return result;
        }
        if(created==RewardBoxCreation::Null) {
            hooks.diagnostic(RewardBoxFailure::Creation);
            continue;
        }
        if(hooks.insert(item)!=1) {
            hooks.invalidate(item);
            hooks.diagnostic(RewardBoxFailure::Insertion);
            result.status=RewardBoxExchangeStatus::InsertionFailed;
            return result;
        }
        result.status=RewardBoxExchangeStatus::Inserted;
        return result;
    }
    result.status=RewardBoxExchangeStatus::CreationFailed;
    return result;
}
} // namespace mainsvrt
