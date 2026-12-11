#pragma once

#include <array>
#include <cstdint>
#include <functional>

namespace mainsvrt {

class CLog;

class PopulationCensus {
public:
    using Row = std::array<std::uint32_t, 6>;
    void Add(int level, unsigned characterClass, std::uint32_t generalState) noexcept;
    Row Totals() const noexcept;
    const Row& Band(unsigned index) const noexcept { return bands_[index]; }
    void Log(CLog& log) const;

private:
    std::array<Row, 10> bands_{};
};

void PublishPopulationCensus(const PopulationCensus& census, CLog& log,
                            const std::function<std::int32_t()>& currency,
                            const std::function<void(const PopulationCensus::Row&, std::int32_t)>& send);

} // namespace mainsvrt
