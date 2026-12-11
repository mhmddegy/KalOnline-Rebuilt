#include "mainsvrt/world/SealBossAi.h"
#include <algorithm>
#include <cstring>
#include <new>

namespace mainsvrt {
namespace {
// The original x86 IMUL wraps to 32 bits before signed division.
std::int32_t WrappedMultiply(std::int32_t value, std::uint32_t factor) noexcept
{
    const std::uint32_t bits = static_cast<std::uint32_t>(value) * factor;
    std::int32_t result;
    std::memcpy(&result, &bits, sizeof result);
    return result;
}
}

void CSealBossSkillSchedule::Reset(std::uint32_t now) noexcept
{
    ascension_ = now + 3600000u;
    spirit_ = teleport_ = summon_ = ground_ = rage_ = overrun_ = 0;
}

int CSealBossSkillSchedule::Select(std::uint32_t now, std::int32_t hp, std::int32_t maximumHp,
                                   const std::function<std::uint32_t()>& drawPercent)
{
    int choice = now >= ascension_ ? 8 : -1;
    if (hp <= WrappedMultiply(maximumHp, 7) / 10 && now >= spirit_) {
        spirit_ = now + 42000u;
        if (choice < 0) choice = 5;
    }
    if (hp <= maximumHp / 2 && now >= teleport_) {
        teleport_ = now + 83000u;
        if (choice < 0 && drawPercent() <= 90u) choice = 4;
    }
    if (hp <= WrappedMultiply(maximumHp, 3) / 4 && now >= summon_) {
        summon_ = now + 14000u;
        if (choice < 0 && drawPercent() <= 80u) choice = 2;
    }
    if (now >= ground_) {
        ground_ = now + 32000u;
        if (choice < 0 && drawPercent() <= 85u) choice = 3;
    }
    if (now >= rage_) {
        rage_ = now + 10000u;
        if (choice < 0 && drawPercent() <= 75u) choice = hp <= maximumHp / 2 ? 1 : 0;
    }
    if (now >= overrun_) {
        overrun_ = now + 5000u;
        if (choice < 0 && drawPercent() <= 50u) choice = 13;
    }
    return choice;
}

bool CSealBossSkillRuntime::Select(int index, std::uint32_t now) noexcept
{
    const auto entry = skills_.find(index);
    if (Active() || entry == skills_.end() || now < entry->second.cooldown) return false;
    selected_ = index;
    return true;
}

bool CSealBossSkillRuntime::SelectReactive(std::uint32_t damage, bool physical, std::uint32_t now,
                                          const std::function<std::uint32_t()>& draw)
{
    if (damage < 100 || Active() || draw() % 100u >= 80u) return false;
    return Select(physical ? seal_boss_skill::physicalReaction : seal_boss_skill::magicReaction, now);
}

int CSealBossSkillRuntime::Rank() const noexcept
{
    const auto entry = skills_.find(selected_);
    return entry == skills_.end() ? 0 : entry->second.rank;
}

CSealBossSkillRuntime::Step CSealBossSkillRuntime::Advance(
    std::uint32_t now, std::uint32_t actionDeadline, std::uint32_t preparationDelay) noexcept
{
    if (!Active()) return Step::None;
    if (ready_) return Step::Execute;
    if (now < actionDeadline) return Step::None;
    if (!preparing_) {
        preparing_ = true;
        preparationDeadline_ = now + preparationDelay;
        return Step::Prepare;
    }
    if (now < preparationDeadline_) return Step::None;
    ready_ = true;
    return Step::Ready;
}

void CSealBossSkillRuntime::Finish(std::uint32_t now, std::uint32_t cooldownDelay) noexcept
{
    const auto entry = skills_.find(selected_);
    if (entry != skills_.end()) entry->second.cooldown = now + cooldownDelay;
    Cancel();
}

void CSealBossSkillRuntime::Cancel() noexcept
{
    selected_ = -1;
    preparing_ = ready_ = false;
    preparationDeadline_ = 0;
}

SealBossTeleportPoint ChooseSealBossTeleportCenter(std::uint32_t draw) noexcept
{
    constexpr SealBossTeleportPoint centers[]{{55364,8354},{55370,9801},{56642,11073},{59369,9802},{59369,8352}};
    return centers[draw % 5u];
}

SealBossTeleportPoint ChooseSealBossTeleportPoint(SealBossTeleportPoint center, std::uint32_t xDraw,
                                                  std::uint32_t yDraw) noexcept
{
    return {center.x - 96u + xDraw % 193u, center.y - 96u + yDraw % 193u};
}

SealBossAbsorptionDamage ApplySealBossAliasedDamage(std::uint32_t hp, std::uint32_t firstLoss) noexcept
{
    const auto primary = (std::min)(hp, firstLoss);
    const auto remaining = hp - primary;
    if (!primary || !remaining) return {remaining, 0};
    const auto second = (std::min)(remaining, primary);
    return {remaining - second, second};
}

namespace {
std::int32_t SignedBits(std::uint32_t bits) noexcept
{
    std::int32_t result;
    std::memcpy(&result, &bits, sizeof result);
    return result;
}
std::int32_t Coordinate(std::int32_t low, std::int32_t high, const CSealBossSummons::RandomDraw& draw)
{
    if (low >= high) return low;
    const auto span = static_cast<std::uint32_t>(high) - static_cast<std::uint32_t>(low) + 1u;
    return SignedBits(static_cast<std::uint32_t>(low) + (span ? draw() % span : draw()));
}
std::int32_t RollSealBossBaseMagic(std::int32_t intelligence, std::int32_t wisdom, std::int32_t minimumMagic,
                                   std::int32_t maximumMagic, const std::function<std::uint32_t()>& draw)
{
    const auto minimum = SignedBits(static_cast<std::uint32_t>(wisdom / 7) +
        static_cast<std::uint32_t>(SignedBits(7u * static_cast<std::uint32_t>(intelligence) - 20u) / 12) +
        static_cast<std::uint32_t>(minimumMagic) - 3u);
    const auto maximum = SignedBits(static_cast<std::uint32_t>(WrappedMultiply(wisdom, 14) / 45) +
        static_cast<std::uint32_t>(WrappedMultiply(intelligence, 7) / 12) +
        static_cast<std::uint32_t>(maximumMagic) - 3u);
    return Coordinate(minimum, maximum, draw);
}
}

std::int32_t RollSealBossAreaPower(int skill, std::int32_t level, std::int32_t intelligence,
                                   std::int32_t wisdom, std::int32_t minimumMagic,
                                   std::int32_t maximumMagic, const std::function<std::uint32_t()>& draw)
{
    const auto roll = RollSealBossBaseMagic(intelligence, wisdom, minimumMagic, maximumMagic, draw);
    const auto multiplier = skill == seal_boss_skill::area0 ? 5u : 7u;
    const auto levelMultiplier = skill == seal_boss_skill::area0 ? 3u : 4u;
    return SignedBits(static_cast<std::uint32_t>(roll) +
        static_cast<std::uint32_t>(WrappedMultiply(intelligence, multiplier) / 2) +
        levelMultiplier * static_cast<std::uint32_t>(level));
}

std::int32_t RollSealBossAscensionPower(bool finalPhase, std::int32_t level, std::int32_t strength,
                                        std::int32_t intelligence, std::int32_t wisdom,
                                        std::int32_t minimumMagic, std::int32_t maximumMagic,
                                        const std::function<std::uint32_t()>& draw)
{
    if (finalPhase)
        return SignedBits(6u * static_cast<std::uint32_t>(level) + 11u * static_cast<std::uint32_t>(strength));
    const auto roll = RollSealBossBaseMagic(intelligence, wisdom, minimumMagic, maximumMagic, draw);
    return SignedBits(static_cast<std::uint32_t>(roll) +
        static_cast<std::uint32_t>(WrappedMultiply(intelligence, 5) / 4) + 2u * static_cast<std::uint32_t>(level));
}

std::int32_t SealBossGroundPower(std::int32_t level, std::int32_t strength) noexcept
{
    return SignedBits(static_cast<std::uint32_t>(WrappedMultiply(strength, 6) / 2) +
                      static_cast<std::uint32_t>(WrappedMultiply(level, 5) / 3));
}

bool CSealBossSummons::Add(int index, int radius, std::int32_t maximum, std::int32_t amount,
                           std::int32_t originX, std::int32_t originY)
{
    const auto found = std::find_if(records_.begin(), records_.end(),
                                    [index](const Record& record) { return record.index == index; });
    if (found != records_.end()) {
        found->desired = SignedBits(static_cast<std::uint32_t>(found->desired) + static_cast<std::uint32_t>(amount));
        if (found->desired > maximum) found->desired = maximum;
        return true;
    }
    try {
        records_.insert(records_.begin(), Record{index, radius, amount, 0, originX, originY});
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void CSealBossSummons::Visit(std::int32_t x, std::int32_t y, const RandomDraw& draw, const Spawn& spawn)
{
    if (retired_) return;
    for (auto& record : records_) {
        const auto extent = static_cast<std::uint32_t>(record.radius) * 32u;
        const auto centerX = record.radius ? x : record.originX;
        const auto centerY = record.radius ? y : record.originY;
        const auto left = SignedBits(static_cast<std::uint32_t>(centerX) - extent);
        const auto right = SignedBits(static_cast<std::uint32_t>(centerX) + extent);
        const auto top = SignedBits(static_cast<std::uint32_t>(centerY) - extent);
        const auto bottom = SignedBits(static_cast<std::uint32_t>(centerY) + extent);
        for (unsigned attempt = 0; attempt < 3 && record.live < record.desired; ++attempt) {
            const auto px = Coordinate(left, right, draw);
            const auto py = Coordinate(top, bottom, draw);
            const auto result = spawn(record.index, px, py);
            if (result == SpawnResult::Failed) break;
            record.live = SignedBits(static_cast<std::uint32_t>(record.live) + 1u);
            if (result == SpawnResult::Created) ++children_;
        }
    }
}

void CSealBossSummons::RetireChild(int index) noexcept
{
    if (!retired_ && index != 331) {
        const auto found = std::find_if(records_.begin(), records_.end(),
                                        [index](const Record& record) { return record.index == index; });
        if (found != records_.end()) {
            found->desired = SignedBits(static_cast<std::uint32_t>(found->desired) - 1u);
            found->live = SignedBits(static_cast<std::uint32_t>(found->live) - 1u);
        }
    }
    if (children_) --children_;
}

} // namespace mainsvrt
