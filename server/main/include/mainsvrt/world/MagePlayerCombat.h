#pragma once

#include <cstddef>

namespace mainsvrt {
struct CharacterProfile;
// Original452000, registered Fire element0 against a player attacker.
int PlayerFireResistance(const CharacterProfile& target);
int PlayerElementalResistance(const CharacterProfile& target, std::size_t element);
} // namespace mainsvrt
