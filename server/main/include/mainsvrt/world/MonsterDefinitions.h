#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

namespace mainsvrt {

class CMonsterDefinitions {
public:
    struct DropGroup {
        int index;
        int attempts;
    };
    static constexpr std::size_t dropGroupSlots = 6;

    struct Skill {
        int index = 0;
        int rank = 0;
    };

    struct Definition {
        int index = 0;
        int race = 0;
        int ai = 0;
        int level = 0;
        int health = 0;
        int strength = 0;
        int dexterity = 0;
        int intelligence = 0;
        int wisdom = 0;
        // Parser437310 stores resist entries multiplied10; ordinary40AD40 divides the revised value by10.
        std::array<std::int32_t, 5> resistance{};
        int hp = 0;
        int dodge = 0;
        int meleeDefense = 0;
        int rangedDefense = 0;
        int absorption = 0;
        int experience = 0;
        int hit = 0;
        int attackType = 0;
        int minimumAttack = 0;
        int maximumAttack = 0;
        int minimumMagic = 0;
        int maximumMagic = 0;
        int attackSpeed = 0;
        int walkInterval = 0;
        int runInterval = 0;
        int attackRange = 0;
        int sightRange = 0;
        int pursuitRange = 0;
        std::vector<Skill> skills;
        std::array<DropGroup, dropGroupSlots> dropGroups{};
        std::size_t dropGroupCount = 0;
        std::uint32_t countries = 0;
    };

    struct Area {
        int id = 0;
        int definitionIndex = 0;
        unsigned map = 0;
        int left = 0;
        int top = 0;
        int right = 0;
        int bottom = 0;
        int maximum = 0;
        std::uint32_t cycle = 1000;
    };

    bool Register(const Definition& definition) { return definitions_.emplace(definition.index, definition).second; }
    bool Register(const Area& area) { return areas_.emplace(area.id, area).second; }
    const std::map<int, Area>& Areas() const noexcept { return areas_; }

    const Definition* Find(int index) const
    {
        const auto entry = definitions_.find(index);
        return entry == definitions_.end() ? nullptr : &entry->second;
    }

private:
    std::map<int, Definition> definitions_;
    std::map<int, Area> areas_;
};

} // namespace mainsvrt
