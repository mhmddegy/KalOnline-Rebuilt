#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace mainsvrt {
namespace player_event {
constexpr std::uint32_t mora = 0;
}

namespace event_exchange {
constexpr std::uint32_t enabledFlag = 1u << 7;
constexpr std::uint16_t token = 653;
constexpr std::uint16_t currency = 31;
constexpr std::int32_t currencyReward = 500;
constexpr std::uint32_t protectionSeconds = 3600;
}

namespace dice_event {
constexpr std::uint32_t enabledFlag = 1u << 1;
constexpr std::uint16_t token = 649;
constexpr std::uint8_t minimumLevel = 10;
constexpr std::uint8_t maximumChoice = 3;
constexpr std::uint8_t maximumStake = 10;
}

namespace appearance_event {
constexpr std::uint32_t enabledFlag = 1u << 4;
}

namespace sponsor_event {
constexpr std::uint32_t enabledFlag = 1u << 3;
constexpr std::uint8_t minimumLevel = 5;
constexpr std::uint32_t minimumAccountId = 439941;
}

struct DiceEventRound {
    std::uint8_t first = 0;
    std::uint8_t second = 0;
    std::int32_t payout = 0;
};
DiceEventRound ResolveDiceEvent(std::uint8_t choice, std::uint8_t stake, std::uint32_t firstDraw,
    std::uint32_t secondDraw) noexcept;

enum class EventExchangeReward : std::uint8_t { Item = 1, Currency, DeathProtection };
EventExchangeReward ChooseEventExchangeReward(bool protectedFromCountedDeath, std::uint32_t draw) noexcept;
std::uint16_t ChooseEventExchangeItem(std::uint32_t draw) noexcept;

// Original player+514 nodes. packedState is volatile across selection reload;
// tick is a raw GetTickCount DWORD, never remaining seconds or Unix time.
struct PlayerEvent {
    std::uint32_t packedState = 0;
    std::uint32_t type = 0;
    std::uint32_t tick = 0;
};

class PlayerEventList {
public:
    using const_iterator = std::vector<PlayerEvent>::const_iterator;
    PlayerEvent* Find(std::uint32_t type) noexcept;
    const PlayerEvent* Find(std::uint32_t type) const noexcept;
    PlayerEvent& Prepend(const PlayerEvent& event);
    bool Empty() const noexcept { return entries_.empty(); }
    std::size_t Size() const noexcept { return entries_.size(); }
    const_iterator begin() const noexcept { return entries_.begin(); }
    const_iterator end() const noexcept { return entries_.end(); }
private:
    std::vector<PlayerEvent> entries_;
};
} // namespace mainsvrt
