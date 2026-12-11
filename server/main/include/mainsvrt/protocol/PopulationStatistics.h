#pragma once

#include <array>
#include <cstdint>

namespace mainsvrt { namespace protocol {

using PopulationStatisticsPacket = std::array<std::uint8_t, 31>;
PopulationStatisticsPacket EncodePopulationStatistics(const std::array<std::uint32_t, 6>& population,
                                                     std::int32_t currency) noexcept;

} } // namespace mainsvrt::protocol
