#pragma once

#include <cstdint>

namespace mainsvrt { namespace protocol {

struct ArmorItemDetails {
    bool present = false;
    std::uint8_t maximumEndurance = 0;
    std::uint8_t currentEndurance = 0;
    std::uint8_t extraAttack = 0;
    std::uint8_t extraMagic = 0;
    std::uint8_t extraDefense = 0;
    std::uint8_t extraHit = 0;
    std::uint8_t extraDodge = 0;
    std::int32_t protection = 0;
    std::uint8_t correctedModifiers = 0;
};

// Extension points at persisted row +15; the version remains a base-item field.
ArmorItemDetails DecodeArmorItemDetails(const std::uint8_t* extension);
void EncodeArmorItemDetails(const ArmorItemDetails& armor, std::uint8_t version, std::uint8_t* extension);

} } // namespace mainsvrt::protocol
