#pragma once

#include "mainsvrt/world/MonsterDefinitions.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace mainsvrt {

class CMonsterGenerator {
public:
    using Tick = std::function<std::uint32_t()>;
    using Spawn = std::function<bool(const CMonsterDefinitions::Area&, int x, int y)>;
    using RandomDraw = std::function<std::uint32_t()>;

    void Start(const CMonsterDefinitions& definitions, std::uint32_t tick);
    void Reset() noexcept;
    void Advance(const Tick& tick, const Spawn& spawn, const RandomDraw& draw);
    void Release(int areaId) noexcept;

private:
    struct AreaState {
        CMonsterDefinitions::Area area;
        std::uint32_t nextTick;
        int live;
    };

    std::vector<AreaState> areas_;
};

} // namespace mainsvrt
