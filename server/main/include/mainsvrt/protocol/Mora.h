#pragma once

#include "mainsvrt/world/Mora.h"
#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt { namespace protocol {
namespace client_to_main { namespace mora {
enum class Mode : std::uint8_t { Query = 3, Play = 4 };
}}
namespace main_to_client { namespace mora {
enum class QueryResult : std::uint8_t { Eligible = 5, Cooldown = 6, BelowLevel = 8 };
constexpr std::uint8_t round = 7;
}}
namespace main_to_db { namespace mora {
constexpr std::uint8_t moneyReason = 24, itemReason = 2;
}}
struct MoraRequest {
    std::uint8_t mode = 0;
    std::uint8_t hand = 0;
};
// A missing required byte is bounded, not an invented Original stack value.
// Unknown modes and trailing bytes are retained/ignored like the dispatcher.
bool DecodeMoraRequest(std::uint8_t row,const std::uint8_t* data,std::size_t size,MoraRequest& request) noexcept;
std::array<std::uint8_t,4> EncodeMoraQuery(main_to_client::mora::QueryResult result);
std::array<std::uint8_t,7> EncodeMoraRound(const MoraRound& round);
}} // namespace mainsvrt::protocol
