#include "mainsvrt/world/PartyExperience.h"
#include "mainsvrt/world/CharacterExperience.h"
#include "mainsvrt/world/CharacterPoints.h"

#include <cmath>
#include <limits>

namespace mainsvrt {
namespace {

std::int32_t SignedDword(std::uint32_t bits) noexcept
{
    const auto value = static_cast<std::int64_t>(bits);
    return static_cast<std::int32_t>(bits & 0x80000000u ? value - (std::int64_t{1} << 32) : value);
}

std::int32_t TruncateDword(double value) noexcept
{
    // Original _ftol2 returns signed QWORD bits; these callers keep only EAX.
    constexpr double limit = 9223372036854775808.0;
    if (!std::isfinite(value) || value >= limit || value < -limit) return 0;
    return SignedDword(static_cast<std::uint32_t>(static_cast<std::int64_t>(value)));
}

constexpr int levelGapPenalty[] = {
    0,0,0,0,0,0,0,0,0,0,0,10,10,20,20,30,30,40,40,50,50,60,60,70,70,80,80,90,90
};

} // namespace

bool IsInPartyMonsterRange(std::uint32_t playerX, std::uint32_t playerY,
                           std::uint32_t monsterX, std::uint32_t monsterY) noexcept
{
    constexpr auto range = 640;
    const auto dx = std::int64_t{playerX} - monsterX;
    const auto dy = std::int64_t{playerY} - monsterY;
    return dx >= -range && dx <= range && dy >= -range && dy <= range;
}

std::int32_t MonsterExperienceShare(int configuredExperience, std::uint32_t contribution,
                                   std::uint32_t totalDamage) noexcept
{
    return TruncateDword(static_cast<double>(SignedDword(contribution)) / SignedDword(totalDamage) *
                         static_cast<float>(configuredExperience));
}

std::int32_t AdjustPartyMonsterExperience(std::int32_t share, int monsterLevel, int maximumLevel) noexcept
{
    const auto percent = MonsterExperienceAdjustmentPercent(monsterLevel, maximumLevel);
    return TruncateDword(static_cast<double>(share) + static_cast<double>(share) *
                         (static_cast<double>(percent) / 100.0));
}

PartyExperienceDistribution DistributePartyExperience(std::int32_t adjustedShare, int maximumLevel,
    const PartyExperienceMember* members, std::size_t count, bool doubleFromEvent) noexcept
{
    PartyExperienceDistribution result;
    if (adjustedShare <= 0) { result.total = adjustedShare; return result; }
    std::int32_t levelSum = 0;
    unsigned bonusMembers = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (!members[i].eligible) continue;
        levelSum = AddCharacterPoints(levelSum, members[i].level);
        if (maximumLevel - members[i].level <= 20) ++bonusMembers;
    }
    if (bonusMembers > 1) {
        adjustedShare = TruncateDword(static_cast<double>(adjustedShare) + static_cast<double>(adjustedShare) *
                                      (static_cast<double>(bonusMembers - 1) / 10.0));
    }
    for (std::size_t i = 0; i < count; ++i) {
        const auto& member = members[i];
        if (!member.eligible) continue;
        auto share = TruncateDword(static_cast<double>(adjustedShare) *
                                   (static_cast<double>(member.level) / levelSum));
        const auto gap = maximumLevel - member.level;
        if (gap > 28) share = 0;
        else if (gap > 0) share = TruncateDword(static_cast<double>(share) - static_cast<double>(share) *
                                               (static_cast<double>(levelGapPenalty[gap]) / 100.0));
        result.shares[i] = share;
        result.total = AddCharacterPoints(result.total, share);
        if (!share) continue;
        unsigned bonus = doubleFromEvent ? 100u : 0u;
        if (member.magicState & 0x38000000000ULL) bonus += 10;
        if (member.magicState & 3u) bonus += 30;
        // IMUL low DWORD, signed IDIV100, ADD low DWORD, then CDQ before property25.
        const auto product = SignedDword(static_cast<std::uint32_t>(share) * bonus);
        result.awards[i] = AddCharacterPoints(share, product / 100);
    }
    return result;
}

} // namespace mainsvrt
