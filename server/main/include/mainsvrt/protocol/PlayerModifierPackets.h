#pragma once

#include <cstdint>
#include <vector>

namespace mainsvrt {
struct PlayerModifierNotice;
namespace protocol {
std::vector<std::uint8_t> EncodePlayerModifierNotice(const PlayerModifierNotice& notice,
    std::uint32_t actorWorldId = 0);
} // namespace protocol
} // namespace mainsvrt
