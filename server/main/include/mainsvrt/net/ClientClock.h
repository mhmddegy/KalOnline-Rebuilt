#pragma once

#include <cstdint>
#include <limits>

namespace mainsvrt {

enum class ClientClockAction { Continue, Report, Retire };

struct ClientClockObservation {
    std::int32_t difference;
    ClientClockAction action;
};

constexpr ClientClockObservation CorrectClientClock(std::uint32_t clientTick, std::uint32_t serverTick,
                                                      std::uint32_t& offset) noexcept
{
    constexpr std::int32_t tolerance = 10000;
    constexpr std::int32_t reportThreshold = 30000;
    constexpr auto maxPositiveDelta = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());
    const auto delta = clientTick - serverTick - offset;
    const auto difference = delta <= maxPositiveDelta
        ? static_cast<std::int32_t>(delta)
        : -1 - static_cast<std::int32_t>((std::numeric_limits<std::uint32_t>::max)() - delta);
    if (difference > reportThreshold) {
        return {difference, ClientClockAction::Retire};
    }
    if (difference > tolerance) {
        offset += 1000;
    } else if (difference < -tolerance) {
        offset += static_cast<std::uint32_t>(difference + tolerance);
    }
    return {difference, difference < -reportThreshold ? ClientClockAction::Report : ClientClockAction::Continue};
}

} // namespace mainsvrt
