#include "mainsvrt/protocol/ItemCharming.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt { namespace protocol {
std::array<std::uint8_t,14> EncodeItemCharmWrite(std::uint32_t itemId, std::uint32_t ownerId,
    main_to_db::itemCharming::Property property, std::uint8_t value, std::uint8_t priorProtectionMask)
{
    std::array<std::uint8_t,14> frame{{14,0,main_to_db::updateItemCharm}};
    auto* output = WriteU32(frame.data()+3,itemId);
    output = WriteU32(output,ownerId);
    *output++ = static_cast<std::uint8_t>(property);
    *output++ = value;
    *output = priorProtectionMask;
    return frame;
}

std::array<std::uint8_t,17> EncodeItemCharmProtectionClear(std::uint32_t itemId, std::uint32_t ownerId,
    main_to_db::itemCharming::Property property)
{
    std::array<std::uint8_t,17> frame{{17,0,main_to_db::updateItemProtection}};
    auto* output = WriteU32(frame.data()+3,itemId);
    output = WriteU32(output,ownerId);
    output = WriteU32(output,main_to_db::itemCharming::protectionFlag);
    *output++ = main_to_db::itemCharming::clearProtection;
    *output = static_cast<std::uint8_t>(property);
    return frame;
}
} }
