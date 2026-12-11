#include "mainsvrt/protocol/CharacterNames.h"

#include <windows.h>

#include <cctype>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

bool IsValidCharacterLookupName(const char* name, std::size_t size)
{
    if (!name || !size || size > maxCharacterLookupNameLength) {
        return false;
    }
    for (std::size_t index = 0; index < size; ++index) {
        const auto byte = static_cast<unsigned char>(name[index]);
        if (IsDBCSLeadByte(byte)) {
            if (++index == size || !name[index]) {
                return false;
            }
        } else if (!std::isalnum(byte) && byte != '_' && byte != '<' && byte != '>') {
            return false;
        }
    }
    return true;
}

bool IsValidLocalizedName(const char* name, std::size_t size, int country)
{
    if (!name || !size || country < 0 || country > 2) {
        return false;
    }

    const int maxLead = country == 0 ? 0xC8 : 0xF7;
    for (std::size_t index = 0; index < size; ++index) {
        const auto lead = static_cast<std::uint8_t>(name[index]);
        if ((lead >= '0' && lead <= '9') || (lead >= 'A' && lead <= 'Z') || (lead >= 'a' && lead <= 'z')) {
            continue;
        }
        if (country == 2 || lead < 0xB0 || lead > maxLead || index + 1 == size) {
            return false;
        }
        const auto trail = static_cast<std::uint8_t>(name[++index]);
        const int maxTrail = lead == 0xD7 ? 0xF9 : 0xFE;
        if (trail < 0xA1 || trail > maxTrail) {
            return false;
        }
    }
    return true;
}

} // namespace protocol
} // namespace mainsvrt
