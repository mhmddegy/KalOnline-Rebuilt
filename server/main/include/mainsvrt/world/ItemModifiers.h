#pragma once

#include <cstdint>
#include <map>

namespace mainsvrt {

// Config-symbol order and player-property dispatch IDs are distinct domains.
enum class ItemModifierSymbol : std::int32_t {
    Strength=9, Health=10, Intelligence=11, Wisdom=12, Dexterity=13,
    MaximumHp=14, MaximumMp=15, Hit=16, Dodge=17, PhysicalAttack=18,
    MagicAttack=19, Defense=20, Absorption=21, AttackSpeed=22,
    MovementSpeed=23, FireResistance=25, IceResistance=26,
    LightningResistance=27, CurseResistance=28, PalsyResistance=29
};

enum class ItemModifierProperty : std::int32_t {
    Strength=0, Health=1, Intelligence=2, Wisdom=3, Dexterity=4,
    MaximumHp=5, MaximumMp=6, Hit=9, Dodge=10,
    MinimumPhysicalAttack=11, MaximumPhysicalAttack=12,
    MinimumMagicAttack=13, MaximumMagicAttack=14, Defense=15,
    Absorption=16, AttackSpeed=17, FireResistance=18, IceResistance=19,
    LightningResistance=20, CurseResistance=21, PalsyResistance=22,
    PhysicalAttack=27, MagicAttack=28, AllResistances=29,
    Internal31=31, MovementSpeed=32, Internal33=33, Internal36=36, Internal37=37
};

struct ItemModifier {
    ItemModifierProperty property = ItemModifierProperty::Strength;
    std::int32_t first = 0;
    std::int32_t second = 0;
    // Definition factories can override this DWORD; prefixes retain1.
    std::int32_t absoluteSelector = 1;
};

using ItemModifierMap = std::map<ItemModifierSymbol, ItemModifier>;

} // namespace mainsvrt
