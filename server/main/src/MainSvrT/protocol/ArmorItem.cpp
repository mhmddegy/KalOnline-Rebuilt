#include "mainsvrt/protocol/ArmorItem.h"

#include <algorithm>
#include <iterator>

namespace mainsvrt { namespace protocol {
namespace {
std::uint8_t CheckedModifier(std::uint8_t value, std::uint8_t maximum)
{
    return value <= maximum ? value : 0;
}
}

ArmorItemDetails DecodeArmorItemDetails(const std::uint8_t* extension)
{
    const auto corrections = static_cast<std::uint8_t>((extension[3] > 20 ? 1 : 0) | (extension[4] > 20 ? 2 : 0) |
        (extension[5] > 10 ? 4 : 0) | (extension[6] > 20 ? 8 : 0) | (extension[7] > 1 ? 16 : 0));
    return {true, extension[0], extension[1], CheckedModifier(extension[3], 20), CheckedModifier(extension[4], 20),
            CheckedModifier(extension[5], 10), CheckedModifier(extension[6], 20), CheckedModifier(extension[7], 1), extension[8], corrections};
}

void EncodeArmorItemDetails(const ArmorItemDetails& armor, std::uint8_t version, std::uint8_t* extension)
{
    const std::uint8_t bytes[] = {armor.maximumEndurance, armor.currentEndurance, version, armor.extraAttack,
        armor.extraMagic, armor.extraDefense, armor.extraHit, armor.extraDodge, static_cast<std::uint8_t>(armor.protection), 0, 0};
    std::copy(std::begin(bytes), std::end(bytes), extension);
}

} } // namespace mainsvrt::protocol
