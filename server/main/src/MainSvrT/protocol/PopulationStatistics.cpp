#include "mainsvrt/protocol/PopulationStatistics.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/LittleEndian.h"

namespace mainsvrt { namespace protocol {

PopulationStatisticsPacket EncodePopulationStatistics(const std::array<std::uint32_t, 6>& population,
                                                     std::int32_t currency) noexcept
{
    PopulationStatisticsPacket packet{};
    WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    packet[2] = main_to_db::insertStatistics;
    for (std::size_t index = 0; index < population.size(); ++index)
        WriteU32(packet.data() + 3 + index * 4, population[index]);
    WriteU32(packet.data() + 27, static_cast<std::uint32_t>(currency));
    return packet;
}

} } // namespace mainsvrt::protocol
