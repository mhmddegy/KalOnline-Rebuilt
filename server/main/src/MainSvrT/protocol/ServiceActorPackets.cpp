#include "mainsvrt/protocol/ServiceActorPackets.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/ServiceActors.h"

namespace mainsvrt {
namespace protocol {

std::array<std::uint8_t, 32> MakeServiceActorCreated(const ServiceActor& actor, std::uint32_t generalState)
{
    std::array<std::uint8_t, 32> packet{};
    auto* cursor = WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    *cursor++ = main_to_client::serviceActorCreated;
    cursor = WriteU32(cursor, actor.id);
    cursor = WriteU16(cursor, static_cast<std::uint16_t>(actor.index));
    *cursor++ = actor.shape;
    cursor = WriteU32(cursor, actor.x);
    cursor = WriteU32(cursor, actor.y);
    cursor = WriteU32(cursor, static_cast<std::uint32_t>(actor.z));
    cursor = WriteU16(cursor, actor.direction);
    WriteU32(cursor, generalState);
    return packet;
}

std::array<std::uint8_t, 7> EncodeServiceActorRemoved(std::uint32_t id)
{
    std::array<std::uint8_t, 7> frame;
    auto* cursor = WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    *cursor++ = main_to_client::serviceActorRemoved;
    WriteU32(cursor, id);
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
