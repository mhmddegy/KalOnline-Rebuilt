#pragma once

#include <cstdint>

namespace mainsvrt {

struct RevivalPoint {
    std::uint32_t map;
    std::uint32_t x;
    std::uint32_t y;
    std::uint32_t z;
};

enum class RevivalPointStatus { Unprotected, ProtectedUnresolved, Invalid };

// Original table 4D77C8 and bound initialized at 496313. Protected rows
// and the inclusive alias row11 require castle/guild ownership evidence.
inline RevivalPointStatus LookupRevivalPoint(std::uint8_t index, RevivalPoint& point) noexcept
{
    switch (index) {
    case 0: point = {0, 257330, 259390, 16168}; break;
    case 1: point = {0, 264923, 262168, 16170}; break;
    case 2: point = {0, 265671, 285439, 22640}; break;
    case 3: point = {0, 256323, 288442, 27050}; break;
    case 4: point = {0, 267835, 242252, 19630}; break;
    case 5: point = {0, 273175, 232090, 20350}; break;
    case 9: point = {0, 232954, 294672, 45300}; break;
    case 10: point = {0, 281035, 248966, 16390}; break;
    case 6: case 7: case 8: case 11:
        return RevivalPointStatus::ProtectedUnresolved;
    default:
        return RevivalPointStatus::Invalid;
    }
    return RevivalPointStatus::Unprotected;
}

} // namespace mainsvrt
