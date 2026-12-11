#pragma once

#include <cstddef>

namespace mainsvrt {
namespace protocol {

constexpr std::size_t maxCharacterLookupNameLength = 16;

bool IsValidCharacterLookupName(const char* name, std::size_t size);
bool IsValidLocalizedName(const char* name, std::size_t size, int country);

} // namespace protocol
} // namespace mainsvrt
