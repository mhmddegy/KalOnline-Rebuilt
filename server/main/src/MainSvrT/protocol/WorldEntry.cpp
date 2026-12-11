#include "mainsvrt/protocol/WorldEntry.h"

#include "mainsvrt/net/ClientHandshake.h"

namespace mainsvrt {
namespace protocol {

bool DecodeWorldEntry(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                      WorldEntryRequest& request)
{
    constexpr std::size_t requestSize = sizeof(std::uint8_t) + sizeof(std::uint32_t);
    if (!data || size != requestSize) {
        return false;
    }
    request.accepted = CClientHandshake::DecodeByte(row, data[0]) == 1;
    request.z = CClientHandshake::DecodeDword(row, data + 1);
    return true;
}

std::uint8_t WorldEntryBillingFlag(int country, std::uint32_t customerId)
{
    // OnLogin derives bit 0x200 from the customer ID at 0x4957D5.
    // IsPCBang at 0x46C040 checks this bit for country zero.
    return country == 0 && customerId != 0 ? 1 : 0;
}

} // namespace protocol
} // namespace mainsvrt
