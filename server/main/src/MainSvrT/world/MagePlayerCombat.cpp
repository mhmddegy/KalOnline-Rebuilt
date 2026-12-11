#include "mainsvrt/world/MagePlayerCombat.h"
#include "mainsvrt/world/CharacterProfile.h"

#include <cassert>

namespace mainsvrt {
int PlayerElementalResistance(const CharacterProfile& target, std::size_t element)
{
    constexpr int levelDivisors[] = {4, 1, 2};
    assert(target.characterClass < 3);
    const auto baseElement = target.ElementalResistance(element);
    return baseElement / 10 + target.properties.level / levelDivisors[target.characterClass] + 25;
}
int PlayerFireResistance(const CharacterProfile& target)
{
    return PlayerElementalResistance(target, 0);
}
} // namespace mainsvrt
