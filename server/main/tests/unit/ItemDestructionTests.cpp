#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/world/ItemDestruction.h"

#include <algorithm>
#include <array>

namespace {

bool EquipmentSalvageRules()
{
    using namespace mainsvrt;
    constexpr std::uint8_t row = 23;
    std::array<std::uint8_t, 5> request{{0,0x78,0x56,0x34,0x12}};
    for (auto& byte : request) byte = CClientHandshake::EncodeByte(row,byte);
    protocol::EquipmentOperation operation{};
    for (std::uint8_t mode = 0; mode <= 2; ++mode) {
        request[0] = CClientHandshake::EncodeByte(row,mode);
        if (!protocol::DecodeEquipmentOperation(row,request.data(),request.size(),operation) ||
            operation.itemId != 0x12345678 || static_cast<std::uint8_t>(operation.mode) != mode ||
            protocol::DecodeEquipmentOperation(row,request.data(),request.size() - 1,operation)) return false;
    }
    request[0] = CClientHandshake::EncodeByte(row,3);
    if (protocol::DecodeEquipmentOperation(row,request.data(),request.size(),operation)) return false;

    CItemDefinitions::Definition definition{};
    definition.kind = InventoryItemKind::Weapon;
    definition.enforceMix.baseLevel = 39;
    protocol::InventoryItem item{};
    item.weapon.present = true;
    item.weapon.extraAttack = 14;
    item.weapon.extraMagic = 20;
    if (PlanEquipmentSalvage(item,definition,0).destroy) return false;
    auto plan = PlanEquipmentSalvage(item,definition,1);
    if (!plan.destroy || plan.rewardCount != 79 || plan.rewardReason != 45) return false;
    item.info = protocol::item_info::equipped;
    if (PlanEquipmentSalvage(item,definition,1).destroy) return false;
    item.info = 0;
    definition.weapon.subtype = WeaponSubtype::Wand;
    plan = PlanEquipmentSalvage(item,definition,21);
    if (!plan.destroy || plan.rewardCount != 124) return false;

    item.weapon = {};
    item.armor.present = true;
    item.armor.extraDefense = 3;
    definition.kind = InventoryItemKind::Armor;
    definition.armor.slot = ArmorSlot::Shield;
    definition.enforceMix.baseLevel = 43;
    if (PlanEquipmentSalvage(item,definition,0).destroy) return false;
    plan = PlanEquipmentSalvage(item,definition,1);
    if (!plan.destroy || plan.rewardCount != 3 || plan.rewardReason != 21) return false;
    definition.armor.slot = ArmorSlot::Helmet;
    definition.buy = 79000;
    definition.sell = 19000;
    plan = PlanEquipmentSalvage(item,definition,0);
    if (!plan.destroy || plan.rewardCount != 3 || plan.rewardReason != 21) return false;
    item.armor.extraDefense = 0;
    definition.sell = 0;
    plan = PlanEquipmentSalvage(item,definition,0);
    if (!plan.destroy || plan.rewardCount != 0) return false;

    item.armor = {};
    item.ornament = true;
    item.index = 596;
    definition.kind = InventoryItemKind::Ornament;
    definition.enforceMix.baseLevel = 0;
    if (PlanEquipmentSalvage(item,definition,0).destroy) return false;
    item.index = 591;
    plan = PlanEquipmentSalvage(item,definition,0);
    return plan.destroy && plan.rewardCount == 1 && plan.rewardReason == 45;
}

bool WeaponEnhancementRules()
{
    using namespace mainsvrt;
    using Mode = protocol::EquipmentOperationMode;
    using Outcome = WeaponEnhancementOutcome;
    protocol::InventoryItem item{};
    item.weapon.present = true;
    item.weapon.extraAttack = 1;
    CItemDefinitions::Definition definition{};
    definition.kind = InventoryItemKind::Weapon;
    definition.enforceMix.baseLevel = 39;
    auto plan = PlanWeaponEnhancement(item, definition, 1, Mode::AddMaterial);
    if (plan.fundingIndex != 517 || plan.fundingAmount != 1 || plan.chance != 50 ||
        PlanWeaponEnhancement(item, definition, 0, Mode::AddMaterial).fundingAmount) return false;
    item.weapon.upgradeRate = 1;
    if (PlanWeaponEnhancement(item, definition, 1, Mode::AddMaterial).fundingAmount) return false;
    plan = PlanWeaponEnhancement(item, definition, 1, Mode::Enhance);
    if (plan.fundingIndex != 31 || plan.fundingAmount != 1500 || plan.chance != 100) return false;
    item.weapon.upgradeLevel = 1;
    if (PlanWeaponEnhancement(item, definition, 1, Mode::Enhance).fundingAmount) return false;

    definition.weapon.subtype = WeaponSubtype::Wand;
    item.weapon.extraMagic = 23;
    item.weapon.upgradeLevel = 21;
    item.weapon.upgradeRate = 0;
    plan = PlanWeaponEnhancement(item, definition, 1, Mode::AddMaterial);
    if (plan.fundingAmount != 6 || plan.chance != 1) return false;
    plan = PlanWeaponEnhancement(item, definition, 1, Mode::Enhance);
    if (plan.fundingAmount != 33000 || plan.chance != 1) return false;
    item.info = protocol::item_info::equipped;
    if (PlanWeaponEnhancement(item, definition, 1, Mode::Enhance).fundingAmount) return false;

    const auto matches = [](std::uint32_t chance, std::uint32_t first, std::uint32_t second,
                             Outcome expected, unsigned expectedDraws) {
        unsigned calls = 0;
        const auto result = RollWeaponEnhancement(chance, [&] { return calls++ ? second : first; });
        return result == expected && calls == expectedDraws;
    };
    return matches(100,199,0,Outcome::Success,1) && matches(50,49,0,Outcome::Success,1) &&
        matches(50,50,0,Outcome::PaidFailure,2) && matches(50,50,59,Outcome::PaidFailure,2) &&
        matches(50,50,60,Outcome::Downgrade,2) && matches(50,50,89,Outcome::Downgrade,2) &&
        matches(50,50,90,Outcome::Destroy,2) && matches(50,50,99,Outcome::Destroy,2) &&
        protocol::EncodeWeaponEnhancementDestroyed(0x12345678) == std::array<std::uint8_t,8>{{8,0,68,82,0x78,0x56,0x34,0x12}};
}

} // namespace

bool RunItemDestructionTests()
{
    using namespace mainsvrt;
    protocol::InventoryItem item{5800,60120,0,136,1,197,false};
    item.weapon={true,100,99,1,2,3,4,1,6,7,8};
    constexpr std::array<std::uint8_t,30> originalWeapon{{
        0x1e,0,3,0xa8,0x16,0,0,9,0x20,0,0,0xd8,0xea,1,0,0,0,4,
        1,0xc5,0x64,0,0,4,0,2,0,8,7,6}};
    if(protocol::EncodeItemDeletion(8201,item,4,protocol::MakeItemDestructionMetadata(item))!=originalWeapon)return false;
    item.prefix=7;
    if(protocol::MakeItemDestructionMetadata(item).words!=std::array<std::uint32_t,3>{{0x0764c501u,0x02000400u,0x06070800u}})return false;
    // Native-only metadata boundaries do not establish positive equipment-prefix load support.
    item.prefix=255;item.weapon.maximumEndurance=255;item.version=255;
    if(protocol::MakeItemDestructionMetadata(item).words[0]!=0xffffff01u)return false;
    item.weapon={};item.prefix=7;item.version=200;item.armor={true,4,3,1,2,3,4,1,6,0};
    if(protocol::MakeItemDestructionMetadata(item).words!=std::array<std::uint32_t,3>{{0x0704c800u,0x00030001u,0x06000000u}})return false;
    // Current endurance and the other discarded raw fields never enter the armor audit words.
    item.armor.currentEndurance=255;item.armor.extraAttack=255;item.armor.extraMagic=255;item.armor.extraHit=255;
    if(protocol::MakeItemDestructionMetadata(item).words!=std::array<std::uint32_t,3>{{0x0704c800u,0x00030001u,0x06000000u}})return false;
    item.armor={};item.version=206;
    if(protocol::MakeItemDestructionMetadata(item).words!=std::array<std::uint32_t,3>{{0xce00u,0,0}})return false;
    item.currency=true;
    if(protocol::MakeItemDestructionMetadata(item).words!=std::array<std::uint32_t,3>{{0,0,0}})return false;
    const auto legacy=protocol::EncodeItemDeletion(8201,item,26,0x12345678u);
    if(protocol::ReadU32(legacy.data()+18)!=0x12345678u||!std::all_of(legacy.begin()+22,legacy.end(),[](std::uint8_t b){return b==0;}))return false;
    if(protocol::EncodeItemDestructionRemoval(5800)!=std::array<std::uint8_t,8>{{8,0,8,0xa8,0x16,0,0,4}})return false;

    CItemDefinitions definitions;
    definitions.Register(60129,InventoryItemKind::General,2,true);
    definitions.Register(60130,InventoryItemKind::Currency,2,true);
    definitions.Register(60131,InventoryItemKind::General,2,true,{},0,0,1);
    definitions.Register(60132,InventoryItemKind::General,2,true,{},0,0,-1);
    item.currency=false;item.info=0x89;
    if(EvaluateItemDestruction(item,definitions.Find(60129,1))!=ItemDestructionDecision::Allowed||
       EvaluateItemDestruction(item,definitions.Find(60130,1))!=ItemDestructionDecision::Allowed||
       EvaluateItemDestruction(item,definitions.Find(60131,1))!=ItemDestructionDecision::Paid||
       EvaluateItemDestruction(item,definitions.Find(60132,1))!=ItemDestructionDecision::Paid||
       EvaluateItemDestruction(item,definitions.Find(0,1))!=ItemDestructionDecision::Unsupported)return false;
    CItemDefinitions::Weapon weapon;definitions.RegisterWeapon(60120,2,weapon);
    item.weapon.present=true;
    if(EvaluateItemDestruction(item,definitions.Find(60120,1))!=ItemDestructionDecision::Equipped)return false;
    item.info=0x88;
    if(EvaluateItemDestruction(item,definitions.Find(60120,1))!=ItemDestructionDecision::Allowed)return false;
    item.weapon={};
    if(EvaluateItemDestruction(item,definitions.Find(60120,1))!=ItemDestructionDecision::Unsupported)return false;
    return EquipmentSalvageRules() && WeaponEnhancementRules();
}
