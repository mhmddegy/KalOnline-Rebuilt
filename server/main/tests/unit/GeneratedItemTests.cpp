#include "mainsvrt/world/GeneratedItems.h"

#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/AuthRewardPackets.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/CharacterProfile.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <vector>

namespace {
using namespace mainsvrt;

bool RegisterPrefixes(CItemDefinitions& definitions)
{
    CItemDefinitions::Prefix strength;
    strength.attributes.emplace("str", std::vector<std::int32_t>{5});
    strength.modifiers.emplace(ItemModifierSymbol::Strength,
        ItemModifier{ItemModifierProperty::Strength, 5, 0, 1});
    for (const auto id : {0, 7, 256, -1, (std::numeric_limits<std::int32_t>::min)(),
                         (std::numeric_limits<std::int32_t>::max)()}) {
        if (!definitions.RegisterPrefix(id, strength)) return false;
    }
    CItemDefinitions::Prefix unknown;
    unknown.attributes.emplace("unrecovered-effect", std::vector<std::int32_t>{5});
    return definitions.RegisterPrefix(99, unknown);
}

bool RegisterCatalog(CItemDefinitions& definitions, int endurance = 12)
{
    CItemDefinitions::Weapon weapon;
    weapon.maximumEndurance = endurance;
    ArmorDefinition armor;
    armor.slot = ArmorSlot::UpperArmor;
    armor.maximumEndurance = endurance;
    return RegisterPrefixes(definitions) &&
        definitions.RegisterWeapon(0x1234, 6, weapon) &&
        definitions.RegisterArmor(0x1235, 6, armor) &&
        definitions.RegisterOrnament(0x1236, 6, {}) &&
        definitions.Register(0x1237, InventoryItemKind::General, 6, true, {}, 0, 0, 1) &&
        definitions.Register(0x1238, InventoryItemKind::Currency, 6, true) &&
        definitions.Register(0x1239, InventoryItemKind::General, 6) &&
        definitions.Register(0x123a, InventoryItemKind::Unsupported, 6);
}

bool NeutralExtensions(const protocol::InventoryItem& item)
{
    const auto& weapon = item.weapon;
    const auto& armor = item.armor;
    return !weapon.extraAttack && !weapon.extraMagic && !weapon.extraDefense && !weapon.extraHit &&
        !weapon.extraDodge && !weapon.protection && !weapon.upgradeLevel && !weapon.upgradeRate &&
        !armor.extraAttack && !armor.extraMagic && !armor.extraDefense && !armor.extraHit &&
        !armor.extraDodge && !armor.protection && !armor.correctedModifiers;
}

bool FamilyDefaultsAndIdentity()
{
    CItemDefinitions definitions;
    if (!RegisterCatalog(definitions)) return false;
    for (const auto index : {0x1234, 0x1235, 0x1236}) {
        for (const auto prefix : {0, 7, 256, -1, (std::numeric_limits<std::int32_t>::min)(),
                                 (std::numeric_limits<std::int32_t>::max)(), 98}) {
            protocol::InventoryItem item{};
            if (CreateGeneratedItem(definitions, 1, 197, {index, prefix, 5, 145}, item) !=
                GeneratedItemStatus::Created) return false;
            const auto* expectedPrefix = definitions.FindPrefix(prefix);
            if (item.id || item.index != index || item.info || item.quantity != 1 || item.version ||
                item.stackable || item.currency || item.awaitingClaimReadback || item.sceneId ||
                item.prefixResolved != (expectedPrefix != nullptr) ||
                item.prefix != (expectedPrefix ? prefix : 0) || definitions.FindPrefix(item) != expectedPrefix ||
                !NeutralExtensions(item)) return false;
            if (item.weapon.present != (index == 0x1234) || item.armor.present != (index == 0x1235) ||
                item.ornament != (index == 0x1236)) return false;
            if (item.weapon.maximumEndurance != (index == 0x1234 ? 12 : 0) ||
                item.weapon.currentEndurance != (index == 0x1234 ? 12 : 0) ||
                item.armor.maximumEndurance != (index == 0x1235 ? 12 : 0) ||
                item.armor.currentEndurance != (index == 0x1235 ? 12 : 0)) return false;
            const auto packet = protocol::EncodeClientItemInsertion(item);
            if (packet.size() != (index == 0x1236 ? 18u : 29u) ||
                packet[9] != static_cast<std::uint8_t>(expectedPrefix ? prefix : 0)) return false;
        }
    }
    for (const auto index : {0x1237, 0x1238, 0x1239}) {
        // An unsupported prefix effect must not hold a family whose initializer
        // never looks up that prefix in the first place.
        for (const auto prefix : {0, 7, 99, -1}) {
            protocol::InventoryItem item{};
            if (CreateGeneratedItem(definitions, 1, 197, {index, prefix, 3, 145}, item) !=
                GeneratedItemStatus::Created || item.prefix || item.prefixResolved || definitions.FindPrefix(item) ||
                item.id || item.info || item.version || item.weapon.present || item.armor.present || item.ornament ||
                item.quantity != (index == 0x1239 ? 1u : 3u) || item.stackable != (index != 0x1239) ||
                item.currency != (index == 0x1238) || !NeutralExtensions(item)) return false;
        }
    }
    return true;
}

bool LiteralInsertionFrames()
{
    CItemDefinitions definitions;
    if (!RegisterCatalog(definitions)) return false;
    protocol::InventoryItem sword{}, armor{}, ornament{}, general{};
    if (CreateGeneratedItem(definitions, 1, 197, {0x1234, 7, 9, -1}, sword) != GeneratedItemStatus::Created ||
        CreateGeneratedItem(definitions, 1, 197, {0x1235, 7, 9, -1}, armor) != GeneratedItemStatus::Created ||
        CreateGeneratedItem(definitions, 1, 197, {0x1236, 7, 9, -1}, ornament) != GeneratedItemStatus::Created ||
        CreateGeneratedItem(definitions, 1, 197, {0x1237, 7, 3, -1}, general) != GeneratedItemStatus::Created) return false;
    sword.id = armor.id = ornament.id = general.id = 0x01020304;
    constexpr std::array<std::uint8_t, 29> swordNotice{{
        29,0,7,4,3,2,1,0x34,0x12,7,0,0,0,0,1,0,0,0,12,12,0,0,0,0,0,0,0,0,0}};
    constexpr std::array<std::uint8_t, 29> armorNotice{{
        29,0,7,4,3,2,1,0x35,0x12,7,0,0,0,0,1,0,0,0,12,12,0,0,0,0,0,0,0,0,0}};
    constexpr std::array<std::uint8_t, 18> ornamentNotice{{
        18,0,7,4,3,2,1,0x36,0x12,7,0,0,0,0,1,0,0,0}};
    constexpr std::array<std::uint8_t, 18> generalNotice{{
        18,0,7,4,3,2,1,0x37,0x12,0,0,0,0,0,3,0,0,0}};
    const auto matches = [](const protocol::InventoryItem& item, const auto& literal) {
        const auto packet = protocol::EncodeClientItemInsertion(item);
        return packet.size() == literal.size() && std::equal(packet.begin(), packet.end(), literal.begin());
    };
    if (!matches(sword, swordNotice) || !matches(armor, armorNotice) ||
        !matches(ornament, ornamentNotice) || !matches(general, generalNotice)) return false;

    constexpr protocol::ItemInsertionFrame swordWrite{{
        25,0,6,4,3,2,1,0x34,0x12,7,0,0,0,0,1,0,0,0,12,0,0x44,0x33,0x22,0x11,16}};
    constexpr protocol::ItemInsertionFrame armorWrite{{
        25,0,6,4,3,2,1,0x35,0x12,7,0,0,0,0,1,0,0,0,12,0,0x44,0x33,0x22,0x11,16}};
    constexpr protocol::ItemInsertionFrame ornamentWrite{{
        25,0,6,4,3,2,1,0x36,0x12,7,0,0,0,0,1,0,0,0,0,0,0x44,0x33,0x22,0x11,16}};
    constexpr protocol::ItemInsertionFrame generalWrite{{
        25,0,6,4,3,2,1,0x37,0x12,0,0,0,0,0,3,0,0,0,0,0,0x44,0x33,0x22,0x11,16}};
    if (protocol::EncodeItemInsertion(0x11223344, sword, 16) != swordWrite ||
        protocol::EncodeItemInsertion(0x11223344, armor, 16) != armorWrite ||
        protocol::EncodeItemInsertion(0x11223344, ornament, 16) != ornamentWrite ||
        protocol::EncodeItemInsertion(0x11223344, general, 16) != generalWrite) return false;
    // The common callback's persistence prefix is a literal zero, not a
    // projection of an accidentally supplied General-item prefix field.
    general.prefix = 7;
    general.prefixResolved = true;
    if (protocol::EncodeItemInsertion(0x11223344, general, 16) != generalWrite) return false;
    sword.prefix = 256;
    armor.prefix = -1;
    return protocol::EncodeItemInsertion(0x11223344, sword, 16)[9] == 0 &&
        protocol::EncodeItemInsertion(0x11223344, armor, 16)[9] == 255 &&
        sword.prefix == 256 && armor.prefix == -1;
}

bool QuantitiesAndVersions()
{
    CItemDefinitions definitions;
    if (!RegisterCatalog(definitions)) return false;
    protocol::InventoryItem item{};
    if (CreateGeneratedItem(definitions, 2, 197, {0x1237, 7, 3, -1}, item) != GeneratedItemStatus::Created ||
        item.version != 197 || item.prefixResolved || item.prefix || item.quantity != 3) return false;
    if (CreateGeneratedItem(definitions, 2, 197, {0x1237, 7, 3, 0}, item) != GeneratedItemStatus::Created ||
        item.version) return false;
    if (CreateGeneratedItem(definitions, 2, 197, {0x1237, 0, (std::numeric_limits<std::int32_t>::max)(), 255}, item) !=
        GeneratedItemStatus::Created || item.version != 255 || item.quantity != 0x7fffffffu) return false;
    if (CreateGeneratedItem(definitions, 2, 197, {0x1237, 0, 1, (std::numeric_limits<std::int32_t>::min)()}, item) !=
        GeneratedItemStatus::Created || item.version != 197) return false;
    // Supplied/global versions have no effect on unpaid common items or gear.
    for (const auto index : {0x1234, 0x1235, 0x1236, 0x1238, 0x1239}) {
        if (CreateGeneratedItem(definitions, 2, -1, {index, 0, 1, 65536}, item) !=
            GeneratedItemStatus::Created || item.version) return false;
    }
    return true;
}

bool CurrencyInsertionVersion()
{
    CItemDefinitions definitions;
    if (!definitions.Register(0x1240, InventoryItemKind::Currency, 4, true, {}, 0, 0, 1) ||
        !definitions.Register(0x1241, InventoryItemKind::General, 4, true, {}, 0, 0, 1)) return false;
    protocol::InventoryItem currency{}, general{};
    if (CreateGeneratedItem(definitions, 2, 197, {0x1240,7,3,-1}, currency) != GeneratedItemStatus::Created ||
        CreateGeneratedItem(definitions, 2, 197, {0x1241,7,3,-1}, general) != GeneratedItemStatus::Created ||
        !currency.currency || general.currency || currency.version != 197 || general.version != 197 ||
        currency.prefix || currency.prefixResolved || general.prefix || general.prefixResolved) return false;
    currency.id = general.id = 0x01020304;
    constexpr protocol::ItemInsertionFrame currencyWrite{{
        25,0,6,4,3,2,1,0x40,0x12,0,0,0,0,0,3,0,0,0,0,0,0x44,0x33,0x22,0x11,16}};
    constexpr protocol::ItemInsertionFrame generalWrite{{
        25,0,6,4,3,2,1,0x41,0x12,0,0,0,0,0,3,0,0,0,0,197,0x44,0x33,0x22,0x11,16}};
    // The shared initializer's live field is distinct from the family's Data6
    // callback: Money writes a literal zero, while General writes live Version.
    return protocol::EncodeItemInsertion(0x11223344, currency, 16) == currencyWrite &&
        protocol::EncodeItemInsertion(0x11223344, general, 16) == generalWrite &&
        currency.version == 197 && general.version == 197;
}

bool RefusalsPreserveOutput()
{
    CItemDefinitions definitions;
    if (!RegisterCatalog(definitions)) return false;
    protocol::InventoryItem sentinel{};
    sentinel.id = 0x76543210;
    sentinel.index = 0x5678;
    sentinel.prefix = -17;
    sentinel.prefixResolved = true;
    sentinel.info = 200;
    sentinel.quantity = 17;
    sentinel.version = 145;
    sentinel.weapon.present = true;
    sentinel.weapon.currentEndurance = 11;
    const auto unchanged = [&] {
        return sentinel.id == 0x76543210 && sentinel.index == 0x5678 && sentinel.prefix == -17 &&
            sentinel.prefixResolved && sentinel.info == 200 && sentinel.quantity == 17 && sentinel.version == 145 &&
            sentinel.weapon.present && sentinel.weapon.currentEndurance == 11;
    };
    const auto refuses = [&](const CItemDefinitions& catalog, int country, int currentVersion,
                             const GeneratedItemRequest& request, GeneratedItemStatus expected) {
        return CreateGeneratedItem(catalog, country, currentVersion, request, sentinel) == expected && unchanged();
    };
    for (const auto request : {GeneratedItemRequest{-1,0,1,-1}, GeneratedItemRequest{65536,0,1,-1},
                              GeneratedItemRequest{0x1234,0,0,-1}, GeneratedItemRequest{0x1234,0,-1,-1}}) {
        if (!refuses(definitions, 1, 197, request, GeneratedItemStatus::InvalidParameters)) return false;
    }
    if (!refuses(definitions, 1, 197, {0x2345,0,1,-1}, GeneratedItemStatus::MissingDefinition) ||
        !refuses(definitions, 0, 197, {0x1234,0,1,-1}, GeneratedItemStatus::MissingDefinition) ||
        !refuses(definitions, 32, 197, {0x1234,0,1,-1}, GeneratedItemStatus::MissingDefinition) ||
        !refuses(definitions, 1, 197, {0x123a,0,1,-1}, GeneratedItemStatus::UnsupportedDefinition) ||
        !refuses(definitions, 2, 197, {0x1237,0,1,256}, GeneratedItemStatus::UnsupportedVersion) ||
        !refuses(definitions, 2, -1, {0x1237,0,1,-1}, GeneratedItemStatus::UnsupportedVersion)) return false;
    for (const auto index : {0x1234, 0x1235, 0x1236}) {
        if (!refuses(definitions, 1, 197, {index,99,1,-1}, GeneratedItemStatus::UnsupportedPrefixEffects)) return false;
    }
    for (const auto endurance : {-1, 256, (std::numeric_limits<std::int32_t>::max)()}) {
        CItemDefinitions wide;
        if (!RegisterCatalog(wide, endurance)) return false;
        for (const auto index : {0x1234, 0x1235}) {
            if (!refuses(wide, 1, 197, {index,0,1,-1}, GeneratedItemStatus::UnsupportedEndurance)) return false;
        }
    }
    for (const auto endurance : {0, 255}) {
        CItemDefinitions boundary;
        if (!RegisterCatalog(boundary, endurance)) return false;
        for (const auto index : {0x1234, 0x1235}) {
            protocol::InventoryItem item{};
            if (CreateGeneratedItem(boundary, 1, 197, {index,0,1,-1}, item) != GeneratedItemStatus::Created ||
                (item.weapon.present ? item.weapon.currentEndurance : item.armor.currentEndurance) != endurance) return false;
        }
    }
    return true;
}

bool SupportedEquipmentSubtypes()
{
    for (const auto subtype : {WeaponSubtype::Sword, WeaponSubtype::Wand, WeaponSubtype::Bow, WeaponSubtype::Sword2h}) {
        CItemDefinitions definitions;
        CItemDefinitions::Weapon weapon;
        weapon.subtype = subtype;
        if (!definitions.RegisterWeapon(0x1234, 2, weapon)) return false;
        protocol::InventoryItem item{};
        if (CreateGeneratedItem(definitions, 1, 197, {0x1234,0,2,145}, item) != GeneratedItemStatus::Created ||
            !item.weapon.present || item.quantity != 1 || item.prefixResolved) return false;
    }
    for (const auto slot : {ArmorSlot::Shield, ArmorSlot::Helmet, ArmorSlot::UpperArmor,
                           ArmorSlot::LowerArmor, ArmorSlot::Gauntlet, ArmorSlot::Boots}) {
        CItemDefinitions definitions;
        ArmorDefinition armor;
        armor.slot = slot;
        if (!definitions.RegisterArmor(0x1235, 2, armor)) return false;
        protocol::InventoryItem item{};
        if (CreateGeneratedItem(definitions, 1, 197, {0x1235,0,2,145}, item) != GeneratedItemStatus::Created ||
            !item.armor.present || item.quantity != 1) return false;
    }
    for (const auto subtype : {OrnamentSubtype::Ring, OrnamentSubtype::Necklace, OrnamentSubtype::Trinket}) {
        CItemDefinitions definitions;
        const OrnamentDefinition ornament{subtype};
        if (!definitions.RegisterOrnament(0x1236, 2, ornament)) return false;
        protocol::InventoryItem item{};
        if (CreateGeneratedItem(definitions, 1, 197, {0x1236,0,2,145}, item) != GeneratedItemStatus::Created ||
            !item.ornament || item.quantity != 1) return false;
    }
    // These direct catalog registrations do not turn unrecovered factory
    // subclasses into supported ordinary equipment.
    CItemDefinitions unsupported;
    CItemDefinitions::Weapon weapon;
    weapon.subtype = static_cast<WeaponSubtype>(8);
    ArmorDefinition armor;
    armor.slot = static_cast<ArmorSlot>(20);
    if (!unsupported.RegisterWeapon(0x1234, 2, weapon) || !unsupported.RegisterArmor(0x1235, 2, armor)) return false;
    for (const auto index : {0x1234, 0x1235}) {
        protocol::InventoryItem item{};
        if (CreateGeneratedItem(unsupported, 1, 197, {index,0,1,-1}, item) !=
            GeneratedItemStatus::UnsupportedDefinition) return false;
    }
    return true;
}
bool QuestCommonOwnership()
{
    CItemDefinitions definitions;
    if (!definitions.Register(361, InventoryItemKind::QuestCommon, 4, true, {}, 0, 0, 1)) return false;
    protocol::InventoryItem item{};
    if (CreateGeneratedItem(definitions, 2, 7, {361, 123, 2, -1}, item) != GeneratedItemStatus::Created ||
        !item.questCommon || !item.stackable || item.currency || item.prefix || item.version != 7 || item.quantity != 2 ||
        item.SupportsMailboxAttachment())
        return false;
    item.id = 0x11223344;
    const auto insertion = protocol::EncodeItemInsertion(99, item, 16);
    const std::array<std::uint8_t, 25> expected{{25,0,6,0x44,0x33,0x22,0x11,0x69,1,0,
        0,0,0,0,2,0,0,0,0,7,99,0,0,0,16}};
    if (insertion != expected) return false;
    std::array<std::uint8_t, 27> persisted{};
    persisted[0]=1; persisted[1]=0x69; persisted[2]=1;
    persisted[3]=0x44; persisted[4]=0x33; persisted[5]=0x22; persisted[6]=0x11;
    persisted[12]=2; persisted[16]=0; persisted[17]=0; persisted[18]=7;
    const auto* cursor=persisted.data();std::vector<protocol::InventoryItem> loaded;
    if (!protocol::DecodeCharacterInventory(cursor,persisted.data()+persisted.size(),definitions,2,loaded) ||
        cursor!=persisted.data()+persisted.size() || loaded.size()!=1 || !loaded[0].questCommon ||
        loaded[0].quantity!=2 || loaded[0].version!=7 || !protocol::CanMergeGeneralStacks(loaded[0],item,2)) return false;
    auto changed=item;changed.questCommon=false;
    if (!changed.SupportsMailboxAttachment()) return false;
    changed=item;changed.version=8;
    if (protocol::CanMergeGeneralStacks(loaded[0],changed,2)) return false;
    CharacterProfile profile;profile.inventory=loaded;profile.questItemCount=1;
    if(profile.InventorySlotsUsed()!=0)return false;
    ++profile.questItemCount; // A second quest reward merged with the same stack.
    if(profile.InventorySlotsUsed()!=-1)return false;
    --profile.questItemCount; // A final removal decrements only once.
    profile.inventory.clear();
    return profile.InventorySlotsUsed()==-1;
}
bool AuthRewardCodecAndCarriedItem()
{
    const std::array<std::uint8_t, 19> incoming{{19,0,14, 0x44,0x33,0x22,0x11,
        9,8,7,6, 3,0,0,0, 0x8a,2,0,0}};
    protocol::AuthRewardDelivery decoded{};
    if (!protocol::DecodeAuthRewardDelivery(incoming.data(), incoming.size(), decoded) ||
        decoded.characterId != 0x11223344u || decoded.flags != 3 || decoded.score != 650 ||
        protocol::DecodeAuthRewardDelivery(incoming.data(), incoming.size()-1, decoded)) return false;
    const std::array<std::uint8_t, 19> expected{{19,0,17, 7,0,0,0, 2,0,0,0, 0x8a,2,0,0, 0xd5,1,0,0}};
    if (protocol::EncodeAuthRewardAcknowledgement(7,2,650,469) != expected) return false;
    const std::array<std::uint8_t, 11> query{{11,0,15, 7,0,0,0, 0x44,0x33,0x22,0x11}};
    if (protocol::EncodeAuthRewardQuery(7,0x11223344u) != query) return false;
    CItemDefinitions definitions;
    if (!definitions.Register(469, InventoryItemKind::CarriedGeneral, 4, true, {}, 0, 0, 1)) return false;
    protocol::InventoryItem item{};
    if (CreateGeneratedItem(definitions,2,197,{469,0,1,-1},item) != GeneratedItemStatus::UnsupportedDefinition) return false;
    if (CreateGeneratedItem(definitions,2,197,{469,0,1,-1},item,true) != GeneratedItemStatus::Created ||
        !item.carriedOnly || !item.stackable || item.quantity != 1 || item.version != 197 || item.SupportsGenericItemOperations()) return false;
    return true;
}
} // namespace

bool RunGeneratedItemTests()
{
    return AuthRewardCodecAndCarriedItem() && QuestCommonOwnership() && FamilyDefaultsAndIdentity() && LiteralInsertionFrames() && QuantitiesAndVersions() && CurrencyInsertionVersion() &&
        RefusalsPreserveOutput() && SupportedEquipmentSubtypes();
}
