#include "mainsvrt/world/Cooking.h"
#include "mainsvrt/world/OwnedItemConsumption.h"

#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/Cooking.h"

#include <algorithm>

namespace mainsvrt {
namespace {
constexpr auto sevenColumns = static_cast<std::uint32_t>(protocol::client_to_main::cooking::Mode::SevenColumns);
constexpr auto threeColumns = static_cast<std::uint32_t>(protocol::client_to_main::cooking::Mode::ThreeColumns);

// These are literal diagnostics, including the original duplicated digits.
const char* const sevenColumnErrors[] = {
    "Cooking() item insert error (PID (%d), 11(%d), 2(%d), 3(%d), 4(%d), 5(%d), 6(%d), 7(%d)",
    "Cooking() item insert error (PID (%d), 1(%d), 22(%d), 3(%d), 4(%d), 5(%d), 6(%d), 7(%d)",
    "Cooking() item insert error (PID (%d), 1(%d), 2(%d), 33(%d), 4(%d), 5(%d), 6(%d), 7(%d)",
    "Cooking() item insert error (PID (%d), 1(%d), 2(%d), 3(%d), 44(%d), 5(%d), 6(%d), 7(%d)",
    "Cooking() item insert error (PID (%d), 1(%d), 2(%d), 3(%d), 4(%d), 55(%d), 6(%d), 7(%d)",
    "Cooking() item insert error (PID (%d), 1(%d), 2(%d), 3(%d), 4(%d), 5(%d), 66(%d), 77(%d)",
    "Cooking() item insert error (PID (%d), 1(%d), 2(%d), 3(%d), 4(%d), 5(%d), 6(%d), 7(%d)"
};
const char* const threeColumnErrors[] = {
    "Cooking() item insert error (PID (%d), 11(%d), 2(%d)",
    "Cooking() item insert error (PID (%d), 1(%d), 22(%d)"
};
}

bool BuildCookingPlan(std::uint32_t mode, const CookingAmounts& q, CookingPlan& result)
{
    CookingPlan plan;
    if (mode==sevenColumns) {
        const auto first=q[0]+q[1]+q[2], second=q[3]+q[4], third=q[5]+q[6];
        if (!(first+second+third)) return false;
        plan.ingredients={{{239,first},{240,second},{241,third},{0,0}}};
        plan.ingredientCount=3;
        plan.fee=10*first+100*q[3]+200*q[4]+1000*third;
        plan.outputs={{{266,5*q[0]},{267,2*q[1]},{268,q[2]},{269,q[3]},
                       {270,q[4]},{271,q[5]},{272,q[6]}}};
        plan.outputCount=7;
    } else if (mode==threeColumns) {
        if (!(q[0]+q[1]+q[2])) return false;
        const auto shared=q[0]+q[2];
        plan.ingredients={{{443,4*shared},{444,shared},{445,shared},{446,q[1]}}};
        plan.ingredientCount=4;
        plan.fee=500*(q[1]+q[2]);
        plan.outputs[0]={446,q[0]};
        plan.outputs[1]={447,q[1]+q[2]};
        plan.outputCount=2;
    } else return false;
    result=plan;
    return true;
}

bool FundCookingPlan(const CookingPlan& plan, const std::vector<protocol::InventoryItem>& inventory,
    std::uint32_t walletId, CookingFunding& result)
{
    CookingFunding funding;
    for (std::size_t i=0;i<plan.ingredientCount;++i) {
        const auto& required=plan.ingredients[i];
        if (!required.quantity) continue;
        const auto item=std::find_if(inventory.begin(),inventory.end(),[&](const protocol::InventoryItem& owned) {
            return owned.SupportsGenericItemOperations() && owned.index==required.index && static_cast<std::int32_t>(owned.quantity)>=
                static_cast<std::int32_t>(required.quantity);
        });
        if (item==inventory.end()) return false;
        funding.ingredientIds[i]=item->id;
    }
    const auto wallet=protocol::FindInventoryPosition(inventory,walletId);
    if (!walletId || wallet==inventory.end() || wallet->id!=walletId ||
        static_cast<std::int32_t>(wallet->quantity)<static_cast<std::int32_t>(plan.fee)) return false;
    funding.walletId=walletId;
    result=funding;
    return true;
}

CookingStart BeginCooking(CookingState& state, std::uint32_t& sharedDeadline, std::uint32_t now,
    std::uint8_t mode, const CookingAmounts& amounts, bool alreadyCooking,
    const std::vector<protocol::InventoryItem>& inventory, std::uint32_t walletId)
{
    state.amounts=amounts;
    if (mode==threeColumns) std::fill(state.amounts.begin()+3,state.amounts.end(),0);
    if (mode!=sevenColumns && mode!=threeColumns) {
        state.amounts={};
        return CookingStart::InvalidMode;
    }
    if (alreadyCooking) return CookingStart::Busy;
    CookingPlan plan;
    CookingFunding funding;
    if (!BuildCookingPlan(mode,state.amounts,plan) || !FundCookingPlan(plan,inventory,walletId,funding))
        return CookingStart::Unfunded;
    state.mode=std::uint32_t{mode}+1;
    sharedDeadline=now+cookingDelayMilliseconds;
    return CookingStart::Started;
}

CookingVisit TakeDueCooking(CookingState& state, bool active, std::uint32_t sharedDeadline,
    std::uint32_t now, CookingPlan& result)
{
    if (!active || now<sharedDeadline) return CookingVisit::NotDue;
    --state.mode;
    return BuildCookingPlan(state.mode,state.amounts,result) ? CookingVisit::Ready : CookingVisit::Rejected;
}

CookingDebit PlanCookingDebit(const protocol::InventoryItem& item, std::uint32_t amount) noexcept
{
    return static_cast<CookingDebit>(PlanOwnedItemConsumption(item,amount));
}

const char* CookingInsertErrorFormat(std::uint32_t mode, std::size_t output) noexcept
{
    if (mode==sevenColumns && output<7) return sevenColumnErrors[output];
    if (mode==threeColumns && output<2) return threeColumnErrors[output];
    return nullptr;
}
} // namespace mainsvrt
