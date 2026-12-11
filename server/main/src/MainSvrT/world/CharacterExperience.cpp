#include "mainsvrt/world/CharacterExperience.h"

#include <algorithm>
#include <array>
#include <limits>

namespace mainsvrt {
namespace {

constexpr std::array<std::uint64_t, 100> nextLevelExperience{{
    0, 5, 24, 60, 160, 328, 542,
    814, 1157, 1588, 2250, 3086, 4135, 5444,
    7068, 9126, 11660, 14769, 18572, 23214, 29155,
    36409, 45245, 55988, 69026, 85569, 105656, 130009,
    159494, 195150, 238225, 290216, 352918, 428488, 519513,
    629149, 761081, 919784, 1110624, 1340045, 1615778, 1947099,
    2345141, 2823265, 3397501, 4087087, 4915108, 5909267, 7102808,
    8535623, 10255633, 12320243, 14798389, 17772795, 21342730, 25627317,
    30769501, 36940820, 44347118, 53235407, 63902104, 76702906, 92064653,
    110499551, 132622249, 159170373, 191028978, 229260177, 275138508, 330193415,
    396260232, 1188853398, 1426699190, 1712116603, 2054620005, 2465626643ULL, 2958837208ULL,
    3550692535ULL, 4260921625ULL, 5113199283ULL, 6135935388ULL, 7363221560ULL, 8835967855ULL, 10603266353ULL,
    12724027540ULL, 15268944005ULL, 18322846853ULL, 21987533410ULL, 26385160468ULL, 31662316180ULL, 37994906328ULL,
    45594017848ULL, 54712955065ULL, 65655683173ULL, 78786960398ULL, 94544496618ULL, 113453543683ULL, 136144403815ULL,
    163373439683ULL, 196048286480ULL
}};

struct ExperienceAdjustment {
    int quarter;
    int half;
    int full;

    int Percent(int gap) const
    {
        return gap >= full ? 100 : gap >= half ? 50 : gap >= quarter ? 25 : 0;
    }
};

// Each row records the first gap with a 25, 50 or 100 percent adjustment.
constexpr ExperienceAdjustment bonusThresholds[] = {
    {3, 7, 12}, {3, 7, 12}, {2, 6, 11}, {2, 6, 11}, {1, 5, 10},
    {1, 5, 10}, {1, 4, 9}, {1, 4, 9}, {1, 4, 9}, {1, 4, 9}
};
constexpr ExperienceAdjustment penaltyThresholds[] = {
    {1, 4, 7}, {2, 5, 8}, {3, 6, 9}, {4, 7, 10}, {5, 8, 11},
    {6, 9, 12}, {7, 10, 13}, {8, 11, 14}, {8, 11, 14}, {8, 11, 14}
};

} // namespace

bool ExperienceAtLeast(std::uint64_t balance, std::uint64_t threshold) noexcept
{
    constexpr std::uint64_t sign = std::uint64_t{1} << 63;
    return (balance ^ sign) >= (threshold ^ sign);
}

std::uint64_t ConsumeExperience(std::uint64_t& balance, std::uint64_t requestedLoss) noexcept
{
    const auto applied = ExperienceAtLeast(balance, requestedLoss) ? requestedLoss : balance;
    balance -= applied;
    return applied;
}

std::uint64_t ExperienceForNextLevel(int currentLevel)
{
    if (currentLevel <= 0 || currentLevel >= static_cast<int>(nextLevelExperience.size())) {
        return 0;
    }
    return nextLevelExperience[currentLevel];
}

int MonsterLevelCategory(int monsterLevel, int playerLevel)
{
    if (playerLevel < 1 || playerLevel > 100) {
        return 3;
    }
    const auto gap = monsterLevel - playerLevel;
    const auto band = (playerLevel - 1) / 10;
    const auto percentage = gap < 0 ? penaltyThresholds[band].Percent((std::min)(-gap, 20))
                                  : bonusThresholds[band].Percent((std::min)(gap, 20));
    if (gap < 0) {
        return percentage == 100 ? 0 : percentage == 50 ? 1 : percentage == 25 ? 2 : 3;
    }
    return percentage == 100 ? 6 : percentage == 50 ? 5 : percentage == 25 ? 4 : 3;
}

bool ShouldAwardMonsterRage(int monsterLevel, int playerLevel)
{
    if (monsterLevel <= 0 || playerLevel <= 0 || playerLevel > 100) {
        return false;
    }
    return monsterLevel >= playerLevel ||
        !penaltyThresholds[(playerLevel - 1) / 10].Percent((std::min)(playerLevel - monsterLevel, 20));
}

int MonsterExperienceAdjustmentPercent(int monsterLevel, int playerLevel) noexcept
{
    if (playerLevel < 1 || playerLevel > 100) return 0;
    const auto band = (playerLevel - 1) / 10;
    const auto difference = monsterLevel - playerLevel;
    return difference < 0 ? -penaltyThresholds[band].Percent((std::min)(-difference, 20))
                          : bonusThresholds[band].Percent((std::min)(difference, 20));
}

std::uint64_t ApplySoloMonsterExperienceBonuses(std::uint32_t adjusted, bool eventDouble,
                                                 std::uint64_t extendedMagicState) noexcept
{
    unsigned percent = eventDouble ? 100u : 0u;
    if (extendedMagicState & 0x38000000000ULL) percent += 10;
    if (extendedMagicState & 3u) percent += 30;
    // 43F023–43F039 uses floating point and truncates only after the total bonus.
    return static_cast<std::uint64_t>(static_cast<double>(adjusted) +
        static_cast<double>(adjusted) * (static_cast<double>(percent) / 100.0));
}

std::uint64_t CalculateMonsterExperience(int baseExperience, int monsterLevel, int playerLevel,
                                         std::uint32_t contribution, std::uint32_t totalDamage,
                                         bool doubleFromEvent, bool doubleFromSystem)
{
    if (baseExperience <= 0 || monsterLevel <= 0 || playerLevel <= 0 || playerLevel > 100 ||
        !contribution || contribution > totalDamage) {
        return 0;
    }

    const auto share = static_cast<std::int64_t>(static_cast<double>(contribution) / totalDamage *
                                                  static_cast<float>(baseExperience));
    constexpr auto maximumShare = (std::numeric_limits<std::int32_t>::max)();
    if (share > maximumShare) {
        return 0;
    }
    const auto band = (playerLevel - 1) / 10;
    const auto difference = monsterLevel - playerLevel;
    const auto percentage = difference < 0
        ? -penaltyThresholds[band].Percent((std::min)(-difference, 20))
        : bonusThresholds[band].Percent((std::min)(difference, 20));
    const auto adjusted = share * (100 + percentage) / 100;
    if (adjusted <= 0 || adjusted > maximumShare) {
        return 0;
    }

    auto award = static_cast<std::uint64_t>(adjusted);
    if (doubleFromEvent) {
        award *= 2;
    }
    if (doubleFromSystem) {
        award *= 2;
    }
    return award;
}

} // namespace mainsvrt
