#include "mainsvrt/world/SpecialtyChange.h"
#include <cstring>

namespace mainsvrt { namespace {
std::int32_t Signed(std::uint32_t value) noexcept
{std::int32_t result;std::memcpy(&result,&value,sizeof result);return result;}
}
bool CanChangeSpecialty(std::int32_t level,std::uint32_t oldSpecialty,
    std::uint32_t characterClass,std::uint8_t selector) noexcept
{
    if(level<50||oldSpecialty<7)return false;
    if(characterClass==0)return selector<=1;
    if(characterClass==1)return selector>=4;
    if(characterClass==2)return selector==2||selector==3;
    //The raw dispatcher imposes no extra selector restriction on other DWORD
    //classes. Normal player construction still owns the valid class domain.
    return true;
}
bool SelectSpecialtyChangeScroll(const std::vector<protocol::InventoryItem>& inventory,
    std::uint32_t& itemId) noexcept
{
    itemId=0;bool found=false;
    for(const auto& item:inventory) {
        if(!item.SupportsGenericItemOperations()||item.index!=specialty_change::scroll||Signed(item.quantity)<1)continue;
        if(!found||Signed(item.id)<Signed(itemId)){found=true;itemId=item.id;}
    }
    return found;
}
bool SelectSpecialtyChange(std::int32_t level,std::uint32_t oldSpecialty,
    std::uint32_t characterClass,std::uint8_t selector,
    const std::vector<protocol::InventoryItem>& inventory,SpecialtyChangeSelection& result) noexcept
{
    result={};
    if(!CanChangeSpecialty(level,oldSpecialty,characterClass,selector)||
       !SelectSpecialtyChangeScroll(inventory,result.itemId))return false;
    const auto odd=static_cast<std::uint8_t>(selector&1u);
    result.specialty=odd?11:7;
    result.databaseMask=static_cast<std::uint8_t>(1u<<(odd+3));
    return true;
}
SkillResetPlan PlanSpecialtyChangeSkills(SkillResetState state,std::uint8_t newSpecialty)
{
    state.specialty=newSpecialty;
    return PlanSkillReset(state,SkillResetKind::SpecialtyChange);
}
}
