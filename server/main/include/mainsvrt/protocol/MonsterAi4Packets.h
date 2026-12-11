#pragma once

#include <array>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

// The original leaks the low word of a skill object pointer here. The rebuild
// deliberately emits zero; all other fields preserve the recovered call frame.
std::array<std::uint8_t, 19> EncodeMonsterAi4SkillResult(int index, std::uint32_t caster, std::uint32_t target,
                                                           std::uint16_t secondary, std::uint8_t flags);

} // namespace protocol
} // namespace mainsvrt
