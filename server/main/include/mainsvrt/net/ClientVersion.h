#pragma once

#include <cstdint>

namespace mainsvrt {

constexpr int defaultClientVersionSeed = 3793;

constexpr bool MatchesClientVersion(std::int32_t challenge, std::uint32_t version, int configuredSeed)
{
    constexpr int baseVersion = 9052;
    const int seed = configuredSeed ? configuredSeed : defaultClientVersionSeed;
    return version == static_cast<std::uint32_t>(baseVersion + challenge % seed);
}

} // namespace mainsvrt
