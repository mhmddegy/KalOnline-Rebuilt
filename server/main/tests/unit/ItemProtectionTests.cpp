#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemProtection.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/ItemProtection.h"

#include <array>
#include <cstdint>
#include <initializer_list>
#include <limits>

namespace {
mainsvrt::protocol::InventoryItem ProtectionTarget(bool armor)
{
    mainsvrt::protocol::InventoryItem item{armor ? 6432u : 6431u,
        static_cast<std::uint16_t>(armor ? 60302 : 60301), 0, 136, 1, 145, false};
    if (armor) item.armor = {true,13,12,1,2,3,4,1,1,0};
    else item.weapon = {true,13,12,1,2,3,4,1,1,7,8};
    return item;
}

std::int32_t ProtectionCount(const mainsvrt::protocol::InventoryItem& item)
{
    return item.weapon.present ? item.weapon.protection : item.armor.protection;
}

void SetProtectionCount(mainsvrt::protocol::InventoryItem& item, std::int32_t count)
{
    if (item.weapon.present) item.weapon.protection = count;
    else item.armor.protection = count;
}

bool ProtectionBoundaries(bool armor)
{
    using namespace mainsvrt;
    struct Case {
        std::int32_t grade;
        int prefix;
        std::int32_t maximum;
        std::int32_t count;
        std::uint32_t info;
        int country;
        bool succeeds;
        std::int32_t after;
    };
    const auto minimum = (std::numeric_limits<std::int32_t>::min)();
    const auto maximum = (std::numeric_limits<std::int32_t>::max)();
    // DWORD arithmetic and signed comparisons are static-model boundaries;
    // negative live counts do not claim an ordinary persisted BYTE can load them.
    const Case cases[] = {
        {39,0,2,1,136,1,false,1}, {40,0,2,1,136,1,true,2},
        {39,1,2,1,136,1,true,2}, {40,-1,2,1,136,1,false,1},
        {maximum,1,2,1,136,1,false,1}, {minimum,-1,2,1,136,1,true,2},
        {40,0,0,0,136,1,false,0}, {40,0,-1,0,136,1,false,0},
        {40,0,-1,-2,136,1,true,-1}, {40,0,2,2,136,1,false,2},
        {40,0,minimum,0,136,1,false,0}, {40,0,0,minimum,136,1,true,minimum+1},
        {40,0,2,0,1,1,false,0}, {40,0,2,0,64,1,false,0},
        {40,0,2,0,65,1,false,0}, {40,0,2,0,0x80000088u,1,true,1},
        {40,0,0,255,136,2,true,256}, {40,0,-1,255,136,2,true,256},
        {39,0,0,255,136,2,false,255}, {40,0,0,255,64,2,false,255}
    };
    for (const auto& test : cases) {
        auto item = ProtectionTarget(armor);
        item.info = test.info;
        SetProtectionCount(item,test.count);
        const ItemProtectionRules rules{test.grade,test.maximum};
        if (BeginItemProtection(item,rules,test.prefix,test.country) != test.succeeds ||
            ProtectionCount(item) != test.after || item.info != test.info ||
            item.quantity != 1 || item.version != 145 || item.prefix ||
            (armor ? item.armor.currentEndurance : item.weapon.currentEndurance) != 12) return false;
    }
    return true;
}

bool ProtectionPrefixInventory()
{
    using namespace mainsvrt;
    CItemDefinitions definitions;
    CItemDefinitions::Weapon weapon;
    weapon.subtype = WeaponSubtype::Sword;
    ArmorDefinition armor;
    armor.slot = ArmorSlot::Shield;
    if (!definitions.RegisterWeapon(60304,2,weapon,ItemProtectionRules{39,2}) ||
        !definitions.RegisterArmor(60305,2,armor,0,0,ItemProtectionRules{39,2})) return false;
    CItemDefinitions::Prefix metadataPrefix;
    metadataPrefix.level = 1;
    CItemDefinitions::Prefix statPrefix = metadataPrefix;
    statPrefix.attributes.emplace("hit",std::vector<std::int32_t>{1});
    if (!definitions.RegisterPrefix(7,metadataPrefix) || !definitions.RegisterPrefix(8,statPrefix)) return false;

    // Literal persisted rows from the matching Original prefix profile: two
    // grade39 items with resolved prefix7(level1), no stat-prefix attributes.
    constexpr std::array<std::uint8_t,53> rows{{2,
        0x90,0xeb,0x23,0x19,0,0,7,136,0,0,0,1,0,0,0,13,12,145,1,2,3,4,1,0,7,8,
        0x91,0xeb,0x24,0x19,0,0,7,136,0,0,0,1,0,0,0,13,12,145,1,2,3,4,1,1,7,8}};
    const auto* cursor = rows.data();
    std::vector<protocol::InventoryItem> inventory;
    if (!protocol::DecodeCharacterInventory(cursor,rows.data()+rows.size(),definitions,1,inventory) ||
        cursor != rows.data()+rows.size() || inventory.size() != 2) return false;
    for (unsigned n=0;n<2;++n) {
        auto& item = inventory[n];
        const auto* prefix = definitions.FindPrefix(item.prefix);
        const auto definition = definitions.Find(item.index,1);
        if (item.id != 6435+n || item.index != 60304+n || item.prefix != 7 || item.info != 136 ||
            item.quantity != 1 || item.version != 145 || !prefix || prefix->level != 1 ||
            !prefix->attributes.empty() || !BeginItemProtection(item,definition.protection,prefix->level,1) ||
            ProtectionCount(item) != static_cast<std::int32_t>(n+1) || item.info != 136) return false;
        const auto write = protocol::EncodeItemProtectionWrite(item,8271);
        if (protocol::ReadU32(write.data()+18) != (n ? 0x070d9100u : 0x070d9101u)) return false;
    }
    // Each family must reject a defined prefix with unrecovered stat effects.
    for (unsigned n=0;n<2;++n) {
        auto unsupported = rows;
        unsupported[1+n*26+6] = 8;
        cursor = unsupported.data();
        std::vector<protocol::InventoryItem> rejected;
        if (protocol::DecodeCharacterInventory(cursor,unsupported.data()+unsupported.size(),definitions,1,rejected)) return false;
    }
    //425CB0 returns null for a missing prefix; both row encoders publish0.
    auto absent = rows;
    absent[7] = 9;
    absent[33] = 9;
    cursor = absent.data();
    inventory.clear();
    if (!protocol::DecodeCharacterInventory(cursor,absent.data()+absent.size(),definitions,1,inventory) ||
        cursor != absent.data()+absent.size() || inventory.size() != 2) return false;
    for (unsigned n=0;n<2;++n) {
        auto& item = inventory[n];
        if (item.prefix || BeginItemProtection(item,definitions.Find(item.index,1).protection,0,1) ||
            ProtectionCount(item) != static_cast<std::int32_t>(n)) return false;
    }
    return true;
}
} // namespace

bool RunItemProtectionTests()
{
    using namespace mainsvrt;
    if (!ProtectionBoundaries(false) || !ProtectionBoundaries(true) || !ProtectionPrefixInventory()) return false;
    const ItemProtectionRules rules{40,2};
    auto weapon = ProtectionTarget(false);
    auto armor = ProtectionTarget(true);
    if (!BeginItemProtection(weapon,rules,0,1) || !BeginItemProtection(armor,rules,0,1) ||
        weapon.info != 136 || armor.info != 136) return false;
    // The caller publishes Data21 before setting Info64 and producing S2C92.
    // Literal packets are independent of the production metadata/row encoders.
    constexpr std::array<std::uint8_t,27> weaponWrite{{
        0x1b,0,21,0x1f,0x19,0,0,0x4f,0x20,0,0,64,0,0,0,1,0x8d,0xeb,
        1,0x91,13,0,0,4,0,2,2}};
    constexpr std::array<std::uint8_t,27> armorWrite{{
        0x1b,0,21,0x20,0x19,0,0,0x4f,0x20,0,0,64,0,0,0,1,0x8e,0xeb,
        0,0x91,13,0,1,0,3,0,2}};
    if (protocol::EncodeItemProtectionWrite(weapon,8271) != weaponWrite ||
        protocol::EncodeItemProtectionWrite(armor,8271) != armorWrite) return false;
    weapon.info |= 64;
    armor.info |= 64;
    constexpr std::array<std::uint8_t,29> weaponNotice{{
        29,0,92,0x1f,0x19,0,0,0x8d,0xeb,0,200,0,0,0,1,0,0,0,
        13,12,0x91,1,2,3,4,1,2,7,8}};
    constexpr std::array<std::uint8_t,29> armorNotice{{
        29,0,92,0x20,0x19,0,0,0x8e,0xeb,0,200,0,0,0,1,0,0,0,
        13,12,0x91,1,2,3,4,1,2,0,0}};
    if (protocol::EncodeItemProtectionNotice(weapon) != weaponNotice ||
        protocol::EncodeItemProtectionNotice(armor) != armorNotice) return false;

    // Country2 bypasses the signed cap. Live256 must remain256, with only
    // its low byte sent in both packet formats; the two notice tails differ.
    for (const bool isArmor : {false,true}) {
        auto item = ProtectionTarget(isArmor);
        SetProtectionCount(item,255);
        if (!BeginItemProtection(item,ItemProtectionRules{40,0},0,2) ||
            ProtectionCount(item) != 256 || item.info != 136) return false;
        auto expectedWrite = isArmor ? armorWrite : weaponWrite;
        expectedWrite[26] = 0;
        if (protocol::EncodeItemProtectionWrite(item,8271) != expectedWrite) return false;
        item.info |= 64;
        auto expectedNotice = isArmor ? armorNotice : weaponNotice;
        expectedNotice[26] = 0;
        if (protocol::EncodeItemProtectionNotice(item) != expectedNotice || ProtectionCount(item) != 256) return false;
    }
    protocol::InventoryItem general{6430,60300,0,136,2,197,true};
    if (BeginItemProtection(general,rules,0,1) || general.info != 136 || general.quantity != 2 || general.version != 197) return false;
    general.currency = true;
    return !BeginItemProtection(general,rules,0,2) && general.info == 136 && general.quantity == 2;
}
