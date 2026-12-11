#pragma once
#include <array>
#include <cstdint>
namespace mainsvrt {
struct CharacterProfile;
namespace protocol {
namespace main_to_db {namespace stat_respec {constexpr std::uint8_t itemReason=16;}}
namespace main_to_client {namespace stat_respec {constexpr std::uint8_t completed=59;}}
std::array<std::uint8_t,6> EncodeStatRespecPoints(std::int32_t points);
std::array<std::uint8_t,57> EncodeStatRespecSnapshot(const CharacterProfile& profile);
std::array<std::uint8_t,4> EncodeStatRespecCompleted();
}
}
