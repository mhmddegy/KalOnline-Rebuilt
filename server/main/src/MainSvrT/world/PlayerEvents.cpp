#include "mainsvrt/world/PlayerEvents.h"

namespace mainsvrt {
DiceEventRound ResolveDiceEvent(std::uint8_t choice, std::uint8_t stake, std::uint32_t firstDraw,
    std::uint32_t secondDraw) noexcept
{
    if (choice > dice_event::maximumChoice || !stake || stake > dice_event::maximumStake) return {};
    const auto first = static_cast<std::uint8_t>(1u + firstDraw % 6u);
    const auto second = static_cast<std::uint8_t>(1u + secondDraw % 6u);
    const auto sum = first + second;
    const bool wins[] = {sum <= 6, sum >= 7, sum == 7, sum == 2 || sum == 12};
    constexpr std::int32_t moneyPerToken[] = {500,500,3000,10000};
    return {first,second,wins[choice] ? moneyPerToken[choice] * stake : 0};
}

EventExchangeReward ChooseEventExchangeReward(bool protectedFromCountedDeath, std::uint32_t draw) noexcept
{
    return static_cast<EventExchangeReward>(1u + draw % (protectedFromCountedDeath ? 2u : 3u));
}

std::uint16_t ChooseEventExchangeItem(std::uint32_t draw) noexcept
{
    constexpr std::uint16_t indices[] = {654, 655, 656};
    return indices[draw % 3u];
}
PlayerEvent* PlayerEventList::Find(std::uint32_t type) noexcept
{
    for(auto& event:entries_)if(event.type==type)return &event;
    return nullptr;
}
const PlayerEvent* PlayerEventList::Find(std::uint32_t type) const noexcept
{
    for(const auto& event:entries_)if(event.type==type)return &event;
    return nullptr;
}
PlayerEvent& PlayerEventList::Prepend(const PlayerEvent& event)
{
    entries_.insert(entries_.begin(),event);
    return entries_.front();
}
} // namespace mainsvrt
