#include "mainsvrt/world/MonsterAi4.h"

#include <algorithm>
#include <limits>

namespace mainsvrt {
namespace {
std::int32_t Signed(std::uint32_t value) noexcept
{
    return value <= static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)()) ?
        static_cast<std::int32_t>(value) : static_cast<std::int32_t>(static_cast<std::int64_t>(value) - (std::int64_t{1} << 32));
}
}

void CMonsterAi4Skill::Select(std::uint32_t now) noexcept
{
    if (enabled_ && !selected_ && now >= cooldownDeadline_) selected_ = true;
}

CMonsterAi4Skill::Step CMonsterAi4Skill::Advance(std::uint32_t now, std::uint32_t actionDeadline,
                                                std::uint32_t preparationDelay) noexcept
{
    if (!selected_ || now < actionDeadline) return Step::Wait;
    if (ready_) { ready_ = false; return Step::Execute; }
    if (!preparationDeadline_) {
        preparationDeadline_ = now + preparationDelay;
        return Step::Prepare;
    }
    if (now < preparationDeadline_) return Step::Wait;
    ready_ = true;
    return Step::Ready;
}

void CMonsterAi4Skill::Finish(std::uint32_t now, std::uint32_t cooldownDelay) noexcept
{
    cooldownDeadline_ = now + cooldownDelay;
    // 480CF0 keeps the selected skill and preparation deadline.
}

std::int32_t RollMonsterAi4LightningPower(std::int32_t level, std::int32_t intelligence,
                                         const std::function<std::uint32_t()>& draw)
{
    const auto levelPart = Signed(3u * static_cast<std::uint32_t>(level)) / 2;
    const auto statPart = Signed(20u * static_cast<std::uint32_t>(intelligence)) / 16;
    const auto base = Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(statPart)) / 2;
    const auto low = (std::min)(base, 150);
    const auto high = (std::min)(base, 300);
    if (low >= high) return low;
    const auto span = static_cast<std::uint32_t>(high) - static_cast<std::uint32_t>(low) + 1u;
    return Signed(static_cast<std::uint32_t>(low) + draw() % span);
}

std::int32_t RollMonsterAi4SparkPower(std::int32_t level, std::int32_t intelligence, std::int32_t rank,
                                     const std::function<std::uint32_t()>& draw)
{
    const auto levelPart = Signed(3u * static_cast<std::uint32_t>(level)) / 2;
    const auto product = static_cast<std::uint32_t>(intelligence) * static_cast<std::uint32_t>(rank);
    const auto lowStat = Signed(product * 3u) / 10 / 2;
    const auto highStat = Signed(product * 5u) / 8 / 2;
    const auto low = (std::min)(Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(lowStat) + 10u), 300);
    const auto high = (std::min)(Signed(static_cast<std::uint32_t>(levelPart) + static_cast<std::uint32_t>(highStat) + 30u), 400);
    if (low >= high) return low;
    const auto span = static_cast<std::uint32_t>(high) - static_cast<std::uint32_t>(low) + 1u;
    return Signed(static_cast<std::uint32_t>(low) + draw() % span);
}

} // namespace mainsvrt
