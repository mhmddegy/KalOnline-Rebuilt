#include "mainsvrt/world/ItemEnforceMix.h"
#include "mainsvrt/protocol/CharacterInventory.h"

#include <algorithm>
#include <cstring>

namespace mainsvrt {
namespace {
using Mode = protocol::client_to_main::itemEnforceMix::Mode;
struct Recipe {
    std::int32_t level, reagentLevel, reagentMinimum, armorLevel;
    bool upperOnly;
    std::uint32_t debit;
    std::int32_t threshold;
};
const Recipe recipes[] = {
    {40,40,1,42,false,1,10}, {45,45,5,42,true,2,10},
    {48,48,10,46,false,4,7}, {50,50,15,46,true,6,7},
    {53,50,20,50,false,6,5}, {56,53,25,50,false,20,4},
    {59,53,30,50,false,20,3}, {62,56,35,50,true,75,3},
    {65,59,40,50,true,450,3}
};
const Recipe* FindRecipe(std::int32_t level)
{
    for (const auto& recipe : recipes) if (recipe.level == level) return &recipe;
    return nullptr;
}
bool SpecialOption(const ItemEnforceMixObject& object)
{
    return object.index == 904 || object.index == 905;
}
std::int32_t RewardIndex(std::int32_t level, std::int32_t classLimit, std::int32_t subtype)
{
    const std::int32_t first[] = {769,772,775,778,782,786,790,794,798};
    for (std::size_t i=0;i<sizeof(recipes)/sizeof(recipes[0]);++i) {
        if (recipes[i].level != level) continue;
        const auto base = first[i];
        if (i < 3) return base + (classLimit == 0 ? 0 : classLimit == 1 ? 2 : 1);
        return base + (classLimit == 0 ? (subtype != 0) : classLimit == 1 ? 3 : 2);
    }
    return 0;
}
std::int32_t SubtractDword(std::int32_t value, std::uint32_t amount)
{
    const auto bits = static_cast<std::uint32_t>(value) - amount;
    std::int32_t result;
    std::memcpy(&result,&bits,sizeof result);
    return result;
}
} // namespace

ItemEnforceMixPlan BeginItemEnforceMix(const ItemEnforceMixInput& input,
    const ItemEnforceMixDraw& draw)
{
    ItemEnforceMixPlan plan;
    const auto refuse = [&](ItemEnforceMixRefusal why) {
        plan.refusal = why;
        return plan;
    };
    if (input.mode != Mode::Enforce && input.mode != Mode::Mix && input.mode != Mode::AlternateEnforce) {
        plan.outcome = ItemEnforceMixOutcome::Ignored;
        return plan;
    }
    const auto end = input.mode == Mode::Enforce ? input.items.cend() - 1 : input.items.cend();
    if (std::any_of(input.items.cbegin(), end, [](const ItemEnforceMixObject& item) { return item.unsupportedOperand; })) {
        // Unsupported item consumption and equipment changes stay outside the recipe.
        plan.outcome = ItemEnforceMixOutcome::Ignored;
        return plan;
    }
    const bool mix = input.mode == Mode::Mix;
    plan.fee = mix ? 70000u : 30000u;
    if (!input.walletPresent || input.walletQuantity < static_cast<std::int32_t>(plan.fee))
        return refuse(ItemEnforceMixRefusal::Money);
    const auto& target=input.items[0];
    const auto& reagent=input.items[1];
    const auto& armor=input.items[2];
    const auto& optionA=input.items[3];
    const auto& optionB=input.items[4];
    if (mix && optionA.id == optionB.id) return refuse(ItemEnforceMixRefusal::SameOptions);
    if (!target.found) return refuse(ItemEnforceMixRefusal::MissingTarget);
    if (mix && target.index >= 769 && target.index <= 801) return refuse(ItemEnforceMixRefusal::MixedTarget);
    if (!reagent.found) return refuse(ItemEnforceMixRefusal::MissingReagent);
    const auto recipe=FindRecipe(target.definition.baseLevel);
    // The early table is intentionally different from46EF90's906 minimum.
    if (reagent.index == 906 && recipe && reagent.quantity < static_cast<std::int32_t>(recipe->debit))
        return refuse(ItemEnforceMixRefusal::ReagentQuantity);
    if (!armor.found) return refuse(ItemEnforceMixRefusal::MissingArmor);
    if (!optionA.found) return refuse(ItemEnforceMixRefusal::MissingOptionA);
    if ((mix || input.mode == Mode::AlternateEnforce) && !optionB.found)
        return refuse(ItemEnforceMixRefusal::MissingOptionB);
    if (!recipe || (reagent.definition.baseLevel != recipe->reagentLevel &&
        (reagent.index != 906 || reagent.quantity < recipe->reagentMinimum)) ||
        armor.definition.baseLevel != recipe->armorLevel ||
        (recipe->upperOnly ? armor.definition.subtype != 5 :
         armor.definition.subtype < 4 || armor.definition.subtype > 8))
        return refuse(ItemEnforceMixRefusal::Recipe);
    if (input.mode == Mode::AlternateEnforce && !SpecialOption(optionA) && !SpecialOption(optionB) &&
        !(target.info & protocol::item_enforce_info::level2))
        return refuse(ItemEnforceMixRefusal::AlternateRecipe);
    plan.reagentQuantity = reagent.index == 906 ? recipe->debit : 1u;
    plan.rawRoll = static_cast<std::int32_t>(draw() % 100u);
    if (plan.rawRoll > recipe->threshold) {
        plan.outcome = ItemEnforceMixOutcome::Failed;
        return plan;
    }
    if (mix) {
        plan.outcome = ItemEnforceMixOutcome::Mixed;
        plan.rewardIndex = RewardIndex(target.definition.baseLevel,target.definition.classLimit,target.definition.subtype);
        return plan;
    }
    plan.firstClearInfo = target.info & ~protocol::item_enforce_info::options;
    plan.finalInfo = plan.firstClearInfo;
    if (input.mode == Mode::AlternateEnforce) {
        const auto selected = SpecialOption(optionA) ? optionA.index : optionB.index;
        if (selected == 904 || selected == 905) {
            if (!(plan.firstClearInfo & protocol::item_enforce_info::level2)) {
                plan.outcome = ItemEnforceMixOutcome::PartialRefusal;
                plan.refusal = ItemEnforceMixRefusal::RequiresLevel2;
                return plan;
            }
            plan.finalInfo |= selected == 904 ? protocol::item_enforce_info::option904 : protocol::item_enforce_info::option905;
        }
    } else if (optionA.index >= 895 && optionA.index <= 903) {
        plan.finalInfo |= std::uint32_t{0x100} << (optionA.index-895);
    }
    if (plan.finalInfo & protocol::item_enforce_info::level1) {
        plan.clearLevel1 = true;
        plan.finalInfo = (plan.finalInfo & ~protocol::item_enforce_info::level1) | protocol::item_enforce_info::level2;
    } else if (!(plan.finalInfo & protocol::item_enforce_info::level2)) {
        plan.finalInfo |= protocol::item_enforce_info::level1;
    }
    plan.outcome = ItemEnforceMixOutcome::Enforced;
    return plan;
}

ItemEnforceMixDamage FinishItemEnforceMixFailure(std::int32_t endurance,
    const ItemEnforceMixDraw& draw)
{
    const auto loss = 5u + draw() % 6u;
    const auto remaining = SubtractDword(endurance,loss);
    return {static_cast<std::int32_t>(loss),remaining,remaining <= 0};
}

MixRewardCopy CopyMixRewardFields(const protocol::InventoryItem& source,
    protocol::InventoryItem& reward, std::uint32_t sourceLegacyPrefixAddress)
{
    MixRewardCopy result;
    result.sourceLayoutGap = !source.weapon.present;
    result.rewardLayoutGap = !reward.weapon.present;
    const auto add=[&](protocol::MixMetadataField field,std::uint32_t value) {
        result.writes[result.count++] = {field,reward.id,value};
    };
    if (source.prefix != reward.prefix || source.prefixResolved != reward.prefixResolved) {
        reward.prefix=source.prefix;
        reward.prefixResolved=source.prefixResolved;
        add(protocol::MixMetadataField::PrefixAddress,sourceLegacyPrefixAddress);
        result.usesLegacyPrefixAddress=true;
    }
    const auto copy=[&](std::uint8_t& to,std::uint8_t from,protocol::MixMetadataField field) {
        if (to != from) { to=from;add(field,from); }
    };
    // These are weapon offsets+7C,+80,+64,+6C,+70,+68, in that order.
    copy(reward.weapon.upgradeLevel,source.weapon.upgradeLevel,protocol::MixMetadataField::Special);
    copy(reward.weapon.upgradeRate,source.weapon.upgradeRate,protocol::MixMetadataField::Scale);
    copy(reward.weapon.extraAttack,source.weapon.extraAttack,protocol::MixMetadataField::Attack);
    copy(reward.weapon.extraDefense,source.weapon.extraDefense,protocol::MixMetadataField::Defense);
    copy(reward.weapon.extraHit,source.weapon.extraHit,protocol::MixMetadataField::Hit);
    copy(reward.weapon.extraMagic,source.weapon.extraMagic,protocol::MixMetadataField::Magic);
    reward.info=source.info;
    return result;
}
} // namespace mainsvrt
