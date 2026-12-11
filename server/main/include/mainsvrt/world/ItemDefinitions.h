#pragma once

#include "mainsvrt/world/ArmorEquipment.h"
#include "mainsvrt/world/OrnamentEquipment.h"
#include "mainsvrt/world/ItemModifiers.h"
#include "mainsvrt/world/ItemTargetOperation.h"
#include "mainsvrt/world/ItemProtection.h"
#include "mainsvrt/world/ItemEnforceMixRules.h"
#include "mainsvrt/world/ItemPrefixChangeRules.h"
#include "mainsvrt/protocol/ItemCharming.h"

#include <cstdint>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace mainsvrt {

namespace protocol { struct InventoryItem; }

enum class WeaponSubtype : std::uint8_t { Sword = 0, Wand = 1, Bow = 2, Sword2h = 21 };

enum class InventoryItemKind { Missing, General, Currency, Unsupported, Weapon, Armor, Ornament, Cocoon, CarriedGeneral, QuestCommon };

namespace item_teleport {
struct Destination { std::uint8_t map; std::uint32_t x; std::uint32_t y; std::uint32_t tableZ; };
inline const Destination* Find(std::int32_t index) noexcept
{
    // Six 16-byte rows from matching Original 4D7900; offered Z is always zero.
    static const Destination destinations[] = {
        {0,258043,259381,16049}, {0,265022,262538,16190},
        {0,266040,284976,22650}, {0,255825,288802,27050},
        {0,267618,242946,19630}, {0,232954,294672,45300}
    };
    return index >= 0 && index < 6 ? &destinations[index] : nullptr;
}
} // namespace item_teleport

class CItemDefinitions {
public:
    struct Prefix {
        std::int32_t sell = 0;
        std::int32_t level = 0;
        // Retain consumed config operands for family-specific support gates.
        std::map<std::string, std::vector<std::int32_t>> attributes;
        ItemModifierMap modifiers;
    };

    enum class RefreshTarget { Hp, Mp };

    struct VitalRefresh {
        int amount;
        int minimumLevel;
        RefreshTarget target;
    };

    struct Weapon {
        WeaponSubtype subtype = WeaponSubtype::Sword;
        int attackSpeed = 0;
        int range = 0;
        int classLimit = -1;
        int minimumLevel = 0;
        int minimumAttack = 0;
        int maximumAttack = 0;
        int minimumMagic = 0;
        int maximumMagic = 0;
        int hit = 0;
        bool hasAttackSpeed = false;
        bool hasAttack = false;
        bool hasMagic = false;
        bool hasHit = false;
        int maximumEndurance = 0;
        ItemModifierMap attributeModifiers;
    };

    struct Definition {
        InventoryItemKind kind;
        std::uint32_t countryMask;
        bool stackable;
        VitalRefresh refresh;
        Weapon weapon;
        std::int32_t buy = 0;
        std::int32_t sell = 0;
        ArmorDefinition armor{};
        std::int32_t pay = 0;
        ItemTargetOperation targetOperation = ItemTargetOperation::None;
        ItemProtectionRules protection{};
        protocol::main_to_db::itemCharming::Property charmProperty{};
        ItemPrefixChangeRules prefixChange{};
        OrnamentDefinition ornament{};
        ItemModifierMap modifiers;
        ItemEnforceMixDefinition enforceMix{};
        std::uint32_t refreshCooldown = 0;
        std::uint8_t refreshEffect = 0;
        std::uint32_t movementBuffMilliseconds = 0;
        std::uint8_t attackBuff = 0;
        std::uint8_t restBuff = 0;
        std::int32_t restBuffMagnitude = 0;
        std::int32_t teleportScrollDestination = -1;
        std::int32_t teleportScrollMode = 0;
        std::uint8_t paidRevivalPercent = 0;
        bool damageBuff51 = false;
        bool monsterDefenseBuff52 = false;
        bool monsterHitBuff56 = false;
        std::uint32_t protectionCharges58 = 0;
        bool healthBuff107 = false;
        std::uint8_t paidEpochBuff = 0;
        std::uint8_t cocoonSpecies = 0;
    };

    bool Register(std::uint16_t index, InventoryItemKind kind, std::uint32_t countryMask, bool stackable = false,
                  VitalRefresh refresh = {0, 0, RefreshTarget::Hp}, std::int32_t buy = 0, std::int32_t sell = 0, std::int32_t pay = 0,
                  ItemTargetOperation targetOperation = ItemTargetOperation::None, ItemProtectionRules protection = {},
                  protocol::main_to_db::itemCharming::Property charmProperty = {},
                  ItemPrefixChangeRules prefixChange = {})
    {
        if (kind == InventoryItemKind::Missing) return false;
        Definition definition{kind, countryMask, stackable, refresh, {}, buy, sell, {}, pay, targetOperation, protection, charmProperty, prefixChange};
        definition.enforceMix = {protection.grade,0,-1};
        return entries_.emplace(index,std::move(definition)).second;
    }

    bool RegisterWeapon(std::uint16_t index, std::uint32_t countryMask, const Weapon& weapon,
                        ItemProtectionRules protection = {})
    {
        Definition definition{InventoryItemKind::Weapon, countryMask, false, {}, weapon};
        definition.protection = protection;
        definition.enforceMix = {protection.grade,static_cast<std::int32_t>(weapon.subtype),weapon.classLimit};
        return entries_.emplace(index, definition).second;
    }

    bool RegisterCocoon(std::uint16_t index, std::uint32_t countryMask, std::uint8_t species,
                        std::int32_t buy, std::int32_t sell)
    {
        Definition definition{InventoryItemKind::Cocoon, countryMask, false, {}, {}, buy, sell};
        definition.cocoonSpecies = species;
        return entries_.emplace(index, std::move(definition)).second;
    }

    bool RegisterArmor(std::uint16_t index, std::uint32_t countryMask, const ArmorDefinition& armor,
                       std::int32_t buy = 0, std::int32_t sell = 0, ItemProtectionRules protection = {})
    {
        Definition definition{InventoryItemKind::Armor, countryMask, false, {}, {}, buy, sell};
        definition.armor = armor;
        definition.protection = protection;
        definition.enforceMix = {protection.grade,static_cast<std::int32_t>(armor.slot)+2,armor.classLimit};
        return entries_.emplace(index, definition).second;
    }

    bool RegisterOrnament(std::uint16_t index, std::uint32_t countryMask, const OrnamentDefinition& ornament,
                          std::int32_t buy = 0, std::int32_t sell = 0, ItemProtectionRules protection = {},
                          const ItemModifierMap& modifiers = {})
    {
        OrnamentSlot slot;
        if (!TryOrnamentSlot(ornament.subtype, slot)) return false;
        Definition definition{InventoryItemKind::Ornament, countryMask, false, {}, {}, buy, sell};
        definition.ornament = ornament;
        definition.protection = protection;
        definition.modifiers = modifiers;
        definition.enforceMix = {protection.grade,static_cast<std::int32_t>(ornament.subtype),ornament.classLimit};
        return entries_.emplace(index, std::move(definition)).second;
    }

    bool SetEnforceMixDefinition(std::uint16_t index,const ItemEnforceMixDefinition& metadata)
    {
        const auto found=entries_.find(index);
        if (found==entries_.end()) return false;
        found->second.enforceMix=metadata;
        return true;
    }

    bool SetMovementBuff12(std::uint16_t index, std::uint32_t milliseconds)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.movementBuffMilliseconds = milliseconds;
        return true;
    }
    bool SetPaidRevivalPercent(std::uint16_t index, std::uint8_t percent)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.paidRevivalPercent = percent;
        return true;
    }
    bool SetDamageBuff51(std::uint16_t index, bool enabled)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.damageBuff51 = enabled;
        return true;
    }
    bool SetMonsterDefenseBuff52(std::uint16_t index, bool enabled)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.monsterDefenseBuff52 = enabled;
        return true;
    }
    bool SetMonsterHitBuff56(std::uint16_t index, bool enabled)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.monsterHitBuff56 = enabled;
        return true;
    }
    bool SetProtectionCharges58(std::uint16_t index, std::uint32_t charges)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.protectionCharges58 = charges;
        return true;
    }
    bool SetHealthBuff107(std::uint16_t index, bool enabled)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.healthBuff107 = enabled;
        return true;
    }
    bool SetPaidEpochBuff(std::uint16_t index, std::uint8_t type)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.paidEpochBuff = type;
        return true;
    }
    bool SetAttackBuff(std::uint16_t index, std::uint8_t type)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.attackBuff = type;
        return true;
    }
    bool SetRestBuff(std::uint16_t index, std::uint8_t type, std::int32_t magnitude, int minimumLevel)
    {
        const auto found=entries_.find(index);
        if(found==entries_.end()) return false;
        found->second.restBuff=type;
        found->second.restBuffMagnitude=magnitude;
        found->second.refresh.minimumLevel=minimumLevel;
        return true;
    }

    bool SetTeleportScrollDestination(std::uint16_t index, std::int32_t destination, std::int32_t mode = 0)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.teleportScrollDestination = destination;
        found->second.teleportScrollMode = mode;
        return true;
    }

    bool SetRefreshTiming(std::uint16_t index, std::uint32_t cooldown, std::uint8_t effect)
    {
        const auto found = entries_.find(index);
        if (found == entries_.end()) return false;
        found->second.refreshCooldown = cooldown;
        found->second.refreshEffect = effect;
        return true;
    }

    bool RegisterPrefix(std::int32_t index, const Prefix& prefix)
    {
        return prefixes_.emplace(index, prefix).second;
    }

    std::uint8_t ResolvePrefix(std::uint8_t index) const
    {
        return prefixes_.count(index) ? index : 0;
    }

    const Prefix* FindPrefix(const protocol::InventoryItem& item) const;

    const Prefix* FindPrefix(std::int32_t index) const
    {
        const auto found = prefixes_.find(index);
        return found == prefixes_.end() ? nullptr : &found->second;
    }

    Definition Find(std::uint16_t index, int country) const
    {
        static const Definition missing{InventoryItemKind::Missing, 0, false, {}, {}};
        const auto found = entries_.find(index);
        if (found == entries_.end()) {
            return missing;
        }
        const auto& definition = found->second;
        if (definition.kind == InventoryItemKind::Unsupported) {
            return definition;
        }
        return country >= 0 && country < 32 && (definition.countryMask & (std::uint32_t{1} << country))
            ? definition : missing;
    }

private:
    std::map<std::uint16_t, Definition> entries_;
    std::map<std::int32_t, Prefix> prefixes_;
};

} // namespace mainsvrt
