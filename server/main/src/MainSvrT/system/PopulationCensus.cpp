#include "mainsvrt/system/PopulationCensus.h"
#include "mainsvrt/system/Log.h"

namespace mainsvrt {

void PopulationCensus::Add(int level, unsigned characterClass, std::uint32_t state) noexcept
{
    // Normal load supports classes0..2. Malformed original aliases are out of scope.
    if (level > 100 || level < 0 || characterClass > 2) return;
    auto& band = bands_[static_cast<unsigned>((level - 1) / 10)];
    ++band[characterClass];
    ++band[3];
    if (state & 32) ++band[4];
    if (state & 16) ++band[5];
}

PopulationCensus::Row PopulationCensus::Totals() const noexcept
{
    Row sum{};
    for (const auto& band : bands_)
        for (unsigned column = 0; column < sum.size(); ++column) sum[column] += band[column];
    return sum;
}

void PopulationCensus::Log(CLog& log) const
{
    for (unsigned index = 0; index < bands_.size(); ++index) {
        const auto& row = bands_[index];
        log.Add(CLog::Normal, "##%02d ~ %02d : %d %d %d : %d", index * 10 + 1, index * 10 + 10,
                static_cast<int>(row[0]), static_cast<int>(row[1]), static_cast<int>(row[2]), static_cast<int>(row[3]));
        log.Add(CLog::Normal, "@@%02d ~ %02d : %d %d", index * 10 + 1, index * 10 + 10,
                static_cast<int>(row[4]), static_cast<int>(row[5]));
    }
    const auto sum = Totals();
    log.Add(CLog::Normal, "##Total Sum : %d %d %d : %d", static_cast<int>(sum[0]), static_cast<int>(sum[1]),
            static_cast<int>(sum[2]), static_cast<int>(sum[3]));
    log.Add(CLog::Normal, "@@Total Sum : %d %d", static_cast<int>(sum[4]), static_cast<int>(sum[5]));
}

void PublishPopulationCensus(const PopulationCensus& census, CLog& log,
                            const std::function<std::int32_t()>& currency,
                            const std::function<void(const PopulationCensus::Row&, std::int32_t)>& send)
{
    census.Log(log);
    log.Add(CLog::Normal, "$$Currency Increment : %d", currency());
    send(census.Totals(), currency());
}

} // namespace mainsvrt
