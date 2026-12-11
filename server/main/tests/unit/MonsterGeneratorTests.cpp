#include "mainsvrt/world/MonsterGenerator.h"

#include <array>
#include <tuple>
#include <vector>

namespace {

using mainsvrt::CMonsterDefinitions;
using mainsvrt::CMonsterGenerator;
using SpawnCall = std::tuple<int, int, int>;

bool CheckAreaOrderAndClock()
{
    CMonsterDefinitions definitions;
    if (!definitions.Register(CMonsterDefinitions::Area{9, 100, 0, 32, 64, 32, 32, 1, 3000}) ||
        !definitions.Register(CMonsterDefinitions::Area{0, 100, 0, 64, 96, 64, 96, 1, 1000}) ||
        !definitions.Register(CMonsterDefinitions::Area{-9, 100, 0, 96, 128, 96, 128, 1, 2000})) {
        return false;
    }

    CMonsterGenerator generator;
    generator.Start(definitions, 100);
    std::vector<SpawnCall> calls;
    const auto spawn = [&](const CMonsterDefinitions::Area& area, int x, int y) {
        calls.emplace_back(area.id, x, y);
        return true;
    };
    unsigned reads = 0;
    unsigned draws = 0;
    const auto draw = [&] { return ++draws; };
    generator.Advance([&] { return ++reads == 3 ? 100u : 99u; }, spawn, draw);
    if (reads != 3 || draws != 0 || calls != std::vector<SpawnCall>{{0, 64, 96}, {9, 32, 64}}) return false;

    generator.Advance([] { return 101u; }, spawn, draw);
    generator.Advance([] { return 4100u; }, spawn, draw);
    return draws == 0 && calls == std::vector<SpawnCall>{{0, 64, 96}, {9, 32, 64}, {-9, 96, 128}};
}

bool CheckFailureBudget()
{
    CMonsterDefinitions definitions;
    if (!definitions.Register(CMonsterDefinitions::Area{-2, 101, 0, -32, 90, 32, 94, 2, 4000}) ||
        !definitions.Register(CMonsterDefinitions::Area{4, 102, 0, 160, 192, 160, 192, 1, 1000})) {
        return false;
    }

    CMonsterGenerator generator;
    generator.Start(definitions, 100);
    std::vector<SpawnCall> calls;
    unsigned attempts = 0;
    const auto spawn = [&](const CMonsterDefinitions::Area& area, int x, int y) {
        calls.emplace_back(area.id, x, y);
        if (area.id == 4) return true;
        ++attempts;
        return attempts == 2 || attempts == 6;
    };
    const std::array<std::uint32_t, 12> sequence{{0, 4, 64, 5, 65, 9, 66, 12, 67, 13, 68, 14}};
    std::size_t draws = 0;
    const auto draw = [&] {
        const auto index = draws++;
        return index < sequence.size() ? sequence[index] : 0u;
    };
    generator.Advance([] { return 105u; }, spawn, draw);
    const std::vector<SpawnCall> first{{-2, -32, 94}, {-2, 32, 90}, {-2, -32, 94}, {-2, -31, 92}, {4, 160, 192}};
    if (draws != 8 || attempts != 4 || calls != first) return false;

    // The unsuccessful area remains due, and a successful callback reserves a slot even without a resident.
    generator.Advance([] { return 106u; }, spawn, draw);
    generator.Advance([] { return 4106u; }, spawn, draw);
    auto expected = first;
    expected.emplace_back(-2, -30, 93);
    expected.emplace_back(-2, -29, 94);
    return draws == sequence.size() && attempts == 6 && calls == expected;
}

bool CheckClockWrapAndReset()
{
    CMonsterDefinitions definitions;
    if (!definitions.Register(CMonsterDefinitions::Area{1, 103, 0, 0, 0, 0, 0, 1, 20}) ||
        !definitions.Register(CMonsterDefinitions::Area{2, 104, 0, 0, 0, 0, 0, 0, 1000}) ||
        !definitions.Register(CMonsterDefinitions::Area{3, 105, 0, 0, 0, 0, 0, -1, 1000})) {
        return false;
    }

    CMonsterGenerator generator;
    generator.Start(definitions, 7);
    std::vector<int> calls;
    const auto spawn = [&](const CMonsterDefinitions::Area& area, int, int) {
        calls.push_back(area.id);
        return true;
    };
    unsigned draws = 0;
    const auto draw = [&] { return ++draws; };
    generator.Advance([] { return 0xfffffff8u; }, spawn, draw);
    if (!calls.empty()) return false;
    generator.Advance([] { return 7u; }, spawn, draw);
    if (calls != std::vector<int>{1}) return false;

    generator.Reset();
    unsigned reads = 0;
    generator.Advance([&] { return ++reads; }, spawn, draw);
    if (reads != 0 || calls != std::vector<int>{1}) return false;

    generator.Start(definitions, 0x80000000u);
    generator.Advance([] { return 0u; }, spawn, draw);
    return draws == 0 && calls == std::vector<int>{1, 1};
}

} // namespace

bool RunMonsterGeneratorTests()
{
    return CheckAreaOrderAndClock() && CheckFailureBudget() && CheckClockWrapAndReset();
}
