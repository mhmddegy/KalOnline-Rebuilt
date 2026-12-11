#include "mainsvrt/world/OrnamentEquipment.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <limits>

namespace {
using namespace mainsvrt;
using Result = OrnamentEquipmentResult;

constexpr std::array<OrnamentSubtype,3> subtypes{{
    OrnamentSubtype::Ring,OrnamentSubtype::Necklace,OrnamentSubtype::Trinket}};

bool SlotsAndRoundTrips()
{
    constexpr std::uint32_t unrelated = 0x80001043u;
    constexpr std::uint32_t originalInfo = 0x800000c8u;
    for (std::size_t i = 0; i < subtypes.size(); ++i) {
        const OrnamentDefinition definition{subtypes[i]};
        if (definition.classLimit != -1 || definition.minimumLevel != 0) return false;
        OrnamentSlot slot;
        if (!TryOrnamentSlot(subtypes[i],slot) || OrnamentSlotIndex(slot) != i+7) return false;
        const auto expectedMask = std::uint32_t{1} << (i+7);
        if (OrnamentSlotMask(slot) != expectedMask) return false;
        // Literal ordinary Original profile:136→137→136, without Info64.
        OrnamentEquipment ordinary;
        std::uint32_t ordinaryInfo = 136;
        if (EquipOrnament(ordinary,ordinaryInfo,definition,0,2) != Result::Equipped ||
            ordinaryInfo != 137 || ordinary.occupancy != expectedMask ||
            UnequipOrnament(ordinary,ordinaryInfo,definition) != Result::Unequipped ||
            ordinaryInfo != 136 || ordinary.occupancy) return false;
        OrnamentEquipment equipment{unrelated};
        auto info = originalInfo;
        if (EquipOrnament(equipment,info,definition,0,2) != Result::Equipped ||
            info != (originalInfo|1) || equipment.occupancy != (unrelated|expectedMask)) return false;
        if (EquipOrnament(equipment,info,definition,0,2) != Result::Quiet ||
            info != (originalInfo|1) || equipment.occupancy != (unrelated|expectedMask)) return false;
        if (UnequipOrnament(equipment,info,definition) != Result::Unequipped ||
            info != originalInfo || equipment.occupancy != unrelated) return false;
        if (UnequipOrnament(equipment,info,definition) != Result::Quiet ||
            info != originalInfo || equipment.occupancy != unrelated) return false;
    }
    OrnamentEquipment all;
    std::array<std::uint32_t,3> infos{{200,200,200}};
    for (std::size_t i = 0; i < subtypes.size(); ++i) {
        if (EquipOrnament(all,infos[i],OrnamentDefinition{subtypes[i]},0,2) != Result::Equipped) return false;
    }
    if (all.occupancy != 0x380u) return false;
    if (UnequipOrnament(all,infos[1],OrnamentDefinition{OrnamentSubtype::Necklace}) != Result::Unequipped ||
        all.occupancy != 0x280u || infos[0] != 201 || infos[1] != 200 || infos[2] != 201) return false;
    return true;
}

bool RequirementsAndPriority()
{
    const auto minimum = (std::numeric_limits<int>::min)();
    const auto maximum = (std::numeric_limits<int>::max)();
    struct Requirement { int requiredClass; int minimumLevel; int actorClass; int actorLevel; bool accepts; };
    const Requirement cases[] = {
        {-1,0,0,2,true},{-7,0,9,2,true},{minimum,0,-1,2,true},
        {0,1,0,1,true},{1,1,0,2,false},{0,3,0,2,false},
        {maximum,0,maximum,2,true},{0,maximum,0,maximum,true},
        {0,maximum,0,minimum,false},{0,minimum,0,minimum,true}
    };
    for (const auto subtype : subtypes) {
        const auto mask = std::uint32_t{1} << (static_cast<unsigned>(subtype)-2);
        for (const auto& test : cases) {
            const OrnamentDefinition definition{subtype,test.requiredClass,test.minimumLevel};
            for (const bool worn : {false,true}) {
                for (const bool occupied : {false,true}) {
                    OrnamentEquipment equipment{occupied ? mask : 0u};
                    std::uint32_t info = worn ? 201u : 200u;
                    const auto beforeInfo = info;
                    const auto beforeBits = equipment.occupancy;
                    const auto expected = !test.accepts ? Result::RequirementsNotMet :
                        worn ? Result::Quiet : occupied ? Result::SlotOccupied : Result::Equipped;
                    if (EquipOrnament(equipment,info,definition,test.actorClass,test.actorLevel) != expected) return false;
                    if (expected == Result::Equipped) {
                        if (info != 201 || equipment.occupancy != mask) return false;
                    } else if (info != beforeInfo || equipment.occupancy != beforeBits) return false;
                }
            }
        }
    }
    return true;
}

bool LoadDecisions()
{
    for (const auto subtype : subtypes) {
        const OrnamentDefinition definition{subtype,0,1};
        const auto mask = std::uint32_t{1} << (static_cast<unsigned>(subtype)-2);
        constexpr std::uint32_t unrelated = 0x1001u;
        OrnamentEquipment loaded;
        std::uint32_t loadedInfo = 137;
        if (ActivateLoadedOrnament(loaded,loadedInfo,definition,0,2) != Result::Activated ||
            loadedInfo != 137 || loaded.occupancy != mask) return false;
        // Info1 alone triggers activation. An unworn row does not evaluate
        // requirements or repair a preexisting occupancy inconsistency.
        OrnamentEquipment equipment{unrelated|mask}; std::uint32_t info = 200;
        if (ActivateLoadedOrnament(equipment,info,definition,1,0) != Result::Quiet ||
            info != 200 || equipment.occupancy != (unrelated|mask)) return false;
        equipment.occupancy = unrelated; info = 201;
        if (ActivateLoadedOrnament(equipment,info,definition,0,2) != Result::Activated ||
            info != 201 || equipment.occupancy != (unrelated|mask)) return false;
        std::uint32_t duplicate = 0x800000c9u;
        if (ActivateLoadedOrnament(equipment,duplicate,definition,0,2) != Result::Corrected ||
            duplicate != 0x800000c8u || equipment.occupancy != (unrelated|mask)) return false;
        if (ActivateLoadedOrnament(equipment,duplicate,definition,0,2) != Result::Quiet) return false;
        for (const bool wrongClass : {false,true}) {
            equipment.occupancy = unrelated; info = 201;
            if (ActivateLoadedOrnament(equipment,info,definition,wrongClass ? 1 : 0,wrongClass ? 2 : 0) != Result::Corrected ||
                info != 200 || equipment.occupancy != unrelated) return false;
        }
    }
    return true;
}

bool CallerSignedOrder()
{
    struct Row { std::int32_t iid; OrnamentDefinition definition; std::uint32_t info; Result expected; };
    std::array<Row,4> rows{{
        {(std::numeric_limits<std::int32_t>::max)(),{OrnamentSubtype::Ring,0,1},201,Result::Corrected},
        {0,{OrnamentSubtype::Necklace,0,1},201,Result::Activated},
        {-1,{OrnamentSubtype::Ring,1,1},201,Result::Corrected},
        {(std::numeric_limits<std::int32_t>::min)(),{OrnamentSubtype::Ring,0,1},201,Result::Activated}
    }};
    // CPlayer's signed inventory order is a caller responsibility. The model
    // takes one row at a time and introduces no IID-based replacement policy.
    std::sort(rows.begin(),rows.end(),[](const Row& left,const Row& right) { return left.iid < right.iid; });
    OrnamentEquipment equipment;
    for (auto& row : rows) {
        if (ActivateLoadedOrnament(equipment,row.info,row.definition,0,2) != row.expected ||
            row.info != (row.expected == Result::Activated ? 201u : 200u)) return false;
    }
    if (equipment.occupancy != 0x180u) return false;
    auto first = std::uint32_t{201}; auto later = std::uint32_t{201};
    equipment.occupancy = 0;
    if (ActivateLoadedOrnament(equipment,first,OrnamentDefinition{},0,2) != Result::Activated ||
        ActivateLoadedOrnament(equipment,later,OrnamentDefinition{},0,2) != Result::Corrected ||
        first != 201 || later != 200) return false;
    return true;
}

bool InconsistentUnwearAndScope()
{
    for (const auto subtype : subtypes) {
        const OrnamentDefinition definition{subtype,99,99};
        const auto mask = std::uint32_t{1} << (static_cast<unsigned>(subtype)-2);
        OrnamentEquipment equipment{mask}; std::uint32_t first = 201, second = 201;
        // There is deliberately no owning IID, class or level argument to
        // unwear. The first worn row clears the bit, even if another row would
        // be considered its owner by a stricter invented model.
        if (UnequipOrnament(equipment,first,definition) != Result::Unequipped ||
            first != 200 || second != 201 || equipment.occupancy) return false;
        if (UnequipOrnament(equipment,second,definition) != Result::Quiet || second != 201) return false;
        first = 200; equipment.occupancy = mask;
        if (UnequipOrnament(equipment,first,definition) != Result::Quiet ||
            equipment.occupancy != mask || first != 200) return false;
    }
    for (const auto value : {0,8,12,255}) {
        OrnamentSlot untouched = OrnamentSlot::Necklace;
        const auto subtype = static_cast<OrnamentSubtype>(value);
        if (TryOrnamentSlot(subtype,untouched) || untouched != OrnamentSlot::Necklace) return false;
        OrnamentEquipment equipment{0xffffffffu}; std::uint32_t info = 201;
        const OrnamentDefinition definition{subtype};
        if (EquipOrnament(equipment,info,definition,0,2) != Result::UnsupportedSubtype ||
            UnequipOrnament(equipment,info,definition) != Result::UnsupportedSubtype ||
            ActivateLoadedOrnament(equipment,info,definition,0,2) != Result::UnsupportedSubtype ||
            info != 201 || equipment.occupancy != 0xffffffffu) return false;
    }
    return true;
}
} // namespace

bool RunOrnamentEquipmentTests()
{
    return SlotsAndRoundTrips() && RequirementsAndPriority() && LoadDecisions() &&
        CallerSignedOrder() && InconsistentUnwearAndScope();
}
