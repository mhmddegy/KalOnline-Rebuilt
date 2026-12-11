#include "mainsvrt/world/MageHealing.h"

#include <algorithm>
#include <cstring>

namespace mainsvrt {
namespace {

std::int32_t Signed(std::uint32_t bits) noexcept
{
    std::int32_t value;
    std::memcpy(&value,&bits,sizeof(value));
    return value;
}

} // namespace

std::int32_t MageHealingMpCost(MageHealingSkill skill,std::int32_t configured,std::uint32_t rank) noexcept
{
    switch (skill) {
    case MageHealingSkill::Self: return Signed(static_cast<std::uint32_t>(configured)+6u*rank);
    case MageHealingSkill::Targeted:
    case MageHealingSkill::Plus:
    case MageHealingSkill::Restoration: return Signed(static_cast<std::uint32_t>(configured)+2u*rank);
    case MageHealingSkill::Party: return Signed(static_cast<std::uint32_t>(configured)+4u*rank);
    case MageHealingSkill::Quick: return configured;
    case MageHealingSkill::Instance: return Signed(static_cast<std::uint32_t>(configured)+30u*rank);
    case MageHealingSkill::PartyPlus: return Signed(static_cast<std::uint32_t>(configured)+15u*rank);
    case MageHealingSkill::PartyInstance: return Signed(static_cast<std::uint32_t>(configured)+40u*rank);
    }
    return configured;
}

bool ResolveMageHealing(MageHealingSkill skill,const MageHealingInput& input,
    const std::function<std::uint32_t()>& draw,MageHealingEffect& effect)
{
    if (!input.interval || !draw) return false;
    const auto deadline=input.now+input.interval;
    const auto effective=input.now>=input.deadline?input.interval:deadline-input.deadline;
    if (skill==MageHealingSkill::Quick || skill==MageHealingSkill::Instance) {
        const auto percent=skill==MageHealingSkill::Quick ? 25u : 20u*input.rank+15u;
        const auto amount=Signed(percent*input.targetMaximumHp)/100;
        effect={deadline, effective*static_cast<std::uint32_t>(amount)/input.interval};
        return true;
    }
    if (skill==MageHealingSkill::PartyPlus || skill==MageHealingSkill::PartyInstance) {
        const auto base=Signed(550u + static_cast<std::uint32_t>(Signed(8u*static_cast<std::uint32_t>(input.level))/11) + draw()%101u);
        effect={deadline,effective*static_cast<std::uint32_t>(base)/input.interval};
        return true;
    }
    if (skill==MageHealingSkill::Restoration) {
        const auto wisdomTerm=Signed(11u*static_cast<std::uint32_t>(input.wisdom))/3;
        const auto base=Signed(750u+100u*input.rank+static_cast<std::uint32_t>(wisdomTerm)+draw()%101u);
        const auto capped=(std::min)(base,1600);
        effect={deadline,effective*static_cast<std::uint32_t>(capped)/input.interval};
        return true;
    }
    const auto rank=input.rank;
    const auto level=static_cast<std::uint32_t>(input.level);
    const auto wisdom=static_cast<std::uint32_t>(input.wisdom);
    const auto limit=Signed((skill==MageHealingSkill::Party?10u:skill==MageHealingSkill::Plus?1u:2u)*rank);
    const auto roll=limit>0?draw()%(static_cast<std::uint32_t>(limit)+1u):0u;

    std::uint32_t amount;
    if (skill==MageHealingSkill::Self) {
        const auto base=(Signed(15u*level)/10+Signed(5u*rank*wisdom)/10)/2;
        const auto paced=effective*static_cast<std::uint32_t>(base)/input.interval;
        amount=static_cast<std::uint32_t>((std::min)(Signed(100u+roll+paced),Signed(50u*rank+50u)));
    } else if (skill==MageHealingSkill::Targeted) {
        const auto base=(Signed(7u*level)/11+Signed(3u*rank*wisdom)/11)/2;
        const auto capped=(std::min)(Signed(30u*rank+static_cast<std::uint32_t>(base)+70u+roll),Signed(40u*rank+100u));
        amount=effective*static_cast<std::uint32_t>(capped)/input.interval;
    } else if (skill==MageHealingSkill::Plus) {
        const auto base=(Signed(8u*level)/11+Signed(5u*rank*wisdom)/9)/2;
        const auto capped=(std::min)(Signed(50u*rank+static_cast<std::uint32_t>(base)+500u+roll),Signed(50u*rank+650u));
        amount=effective*static_cast<std::uint32_t>(capped)/input.interval;
    } else {
        const auto base=(Signed(level)/2+Signed(8u*rank*wisdom)/7)/2;
        const auto capped=(std::min)(Signed(60u*rank+static_cast<std::uint32_t>(base)+100u+roll),Signed(180u*rank));
        amount=effective*static_cast<std::uint32_t>(capped)/input.interval;
    }
    effect={deadline,amount};
    return true;
}

bool InMagePartyHealingRange(std::uint32_t casterX,std::uint32_t casterY,
    std::uint32_t targetX,std::uint32_t targetY) noexcept
{
    constexpr std::int32_t range=128;
    const auto dx=Signed(casterX-targetX);
    const auto dy=Signed(casterY-targetY);
    return dx>=-range && dx<=range && dy>=-range && dy<=range;
}

} // namespace mainsvrt
