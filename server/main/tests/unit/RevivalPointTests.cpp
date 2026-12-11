#include "mainsvrt/world/RevivalPoints.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/RevivalPointPackets.h"

#include <array>
#include <initializer_list>

bool RunRevivalPointTests()
{
    using namespace mainsvrt;
    struct Expected { std::uint8_t index; RevivalPoint point; };
    const std::array<Expected, 8> expected{{
        {0,{0,257330,259390,16168}}, {1,{0,264923,262168,16170}},
        {2,{0,265671,285439,22640}}, {3,{0,256323,288442,27050}},
        {4,{0,267835,242252,19630}}, {5,{0,273175,232090,20350}},
        {9,{0,232954,294672,45300}}, {10,{0,281035,248966,16390}}
    }};
    for (const auto& row : expected) {
        RevivalPoint point{};
        if (LookupRevivalPoint(row.index, point) != RevivalPointStatus::Unprotected ||
            point.map != row.point.map || point.x != row.point.x ||
            point.y != row.point.y || point.z != row.point.z) return false;
    }
    RevivalPoint untouched{9,8,7,6};
    for (auto index : {6,7,8,11}) {
        if (LookupRevivalPoint(static_cast<std::uint8_t>(index), untouched) != RevivalPointStatus::ProtectedUnresolved ||
            untouched.map != 9 || untouched.x != 8 || untouched.y != 7 || untouched.z != 6) return false;
    }
    if (LookupRevivalPoint(12, untouched) != RevivalPointStatus::Invalid ||
        LookupRevivalPoint(255, untouched) != RevivalPointStatus::Invalid) return false;
    std::uint8_t index = 99;
    const std::uint8_t wire[] = {CClientHandshake::EncodeByte(7, 4), 1, 2, 3, 4};
    if (protocol::DecodeRevivalPointSelection(7, wire, 4, index) || index != 99 ||
        !protocol::DecodeRevivalPointSelection(7, wire, sizeof wire, index) || index != 4) return false;
    return protocol::EncodeRevivalPointSave(0x12345678u, 4) ==
        std::array<std::uint8_t, 8>{{8, 0, 36, 0x78, 0x56, 0x34, 0x12, 4}};
}
