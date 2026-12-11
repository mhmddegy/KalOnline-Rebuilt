#include "mainsvrt/world/MonsterAi3.h"
#include <limits>

namespace mainsvrt {
namespace {
std::int32_t Signed(std::uint32_t value) noexcept {
    return value <= static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)()) ?
        static_cast<std::int32_t>(value) : static_cast<std::int32_t>(static_cast<std::int64_t>(value) - (std::int64_t{1} << 32));
}
}
void CMonsterAi3Runtime::Enable(int index, std::uint8_t rank) noexcept
{
    if (index < 17 || index > 20 || !rank) return;
    skills_[index - 17].rank = rank;
    enabled_ = true;
}
void CMonsterAi3Runtime::Select(std::uint32_t now, const std::function<std::uint32_t()>& draw)
{
    if (!enabled_ || active_) return;
    int choice = -1;
    if (!deadline17_) deadline17_ = now + 120000u;
    if (deadline17_ <= now) { deadline17_ = now + 100000u; if (draw() % 100u < 90u) choice = 17; }
    if (deadline19_ <= now) { deadline19_ = now + 18000u; if (choice < 0 && draw() % 100u < 70u) choice = 19; }
    if (deadline20_ <= now) { deadline20_ = now + 47000u; if (choice < 0 && draw() % 100u < 80u) choice = 20; }
    if (deadline18_ <= now) { deadline18_ = now + 11000u; if (choice < 0 && draw() % 100u < 80u) choice = 18; }
    if (choice >= 17 && choice <= 20 && skills_[choice - 17].rank && now >= skills_[choice - 17].cooldown) {
        index_ = choice;
        active_ = true;
    }
}
CMonsterAi3Runtime::Step CMonsterAi3Runtime::Advance(std::uint32_t now, std::uint32_t actionDeadline,
                                                    std::uint32_t preparationDelay) noexcept
{
    if (!active_) return Step::Wait;
    if (ready_) return Step::Execute;
    if (now < actionDeadline) return Step::Wait;
    if (!preparing_) { preparing_ = true; preparationDeadline_ = now + preparationDelay; return Step::Prepare; }
    if (now < preparationDeadline_) return Step::Wait;
    ready_ = true;
    return Step::Ready;
}
void CMonsterAi3Runtime::Finish(std::uint32_t now, std::uint32_t cooldownDelay) noexcept
{
    if (index_ >= 17 && index_ <= 20) skills_[index_ - 17].cooldown = now + cooldownDelay;
    Cancel();
}
void CMonsterAi3Runtime::Cancel() noexcept { active_ = preparing_ = ready_ = false; preparationDeadline_ = 0; }

std::int32_t MonsterAi3AreaPower(std::int32_t level, std::int32_t strength,
                                    std::int32_t dexterity, std::int32_t maximumAttack) noexcept
{
    const auto dexPart = Signed(18u * static_cast<std::uint32_t>(dexterity)) / 77;
    const auto strPart = Signed(8u * static_cast<std::uint32_t>(strength) - 25u) / 15;
    return Signed(static_cast<std::uint32_t>(maximumAttack) + static_cast<std::uint32_t>(dexPart) +
                  static_cast<std::uint32_t>(strPart) + static_cast<std::uint32_t>(level));
}
std::int32_t MonsterAi3GroundPower(std::int32_t level, std::int32_t strength) noexcept
{
    const auto strengthPart = Signed(6u * static_cast<std::uint32_t>(strength)) / 2;
    const auto levelPart = Signed(5u * static_cast<std::uint32_t>(level)) / 3;
    return Signed(static_cast<std::uint32_t>(strengthPart) + static_cast<std::uint32_t>(levelPart));
}
} // namespace mainsvrt
