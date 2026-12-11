#include "mainsvrt/protocol/ItemCharming.h"

bool RunItemCharmingPacketTests()
{
    using namespace mainsvrt::protocol;
    using Property = main_to_db::itemCharming::Property;
    // Literal14/17-byte packets from the captured original format strings;
    // non-symmetric IDs distinguish byte order and owner/item field order.
    const std::array<std::uint8_t,14> success{{14,0,17,0x78,0x56,0x34,0x12,
        0xef,0xcd,0xab,0x90,27,1,64}};
    const std::array<std::uint8_t,17> clear{{17,0,21,0x78,0x56,0x34,0x12,
        0xef,0xcd,0xab,0x90,64,0,0,0,0,15}};
    if (EncodeItemCharmWrite(0x12345678,0x90abcdef,Property::attack,1,64) != success ||
        EncodeItemCharmProtectionClear(0x12345678,0x90abcdef,Property::defense) != clear) return false;
    const Property properties[]{Property::hit,Property::dodge,Property::defense,Property::attack,Property::magic};
    const std::uint8_t selectors[]{9,10,15,27,28};
    for (unsigned n=0;n<5;++n) {
        auto expected = success;
        expected[11]=selectors[n]; expected[12]=255; expected[13]=0;
        if (EncodeItemCharmWrite(0x12345678,0x90abcdef,properties[n],255,0) != expected) return false;
    }
    return true;
}
