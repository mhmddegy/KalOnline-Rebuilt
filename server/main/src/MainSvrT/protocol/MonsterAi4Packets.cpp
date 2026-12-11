#include "mainsvrt/protocol/MonsterAi4Packets.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/MonsterAi4.h"

namespace mainsvrt {
namespace protocol {
std::array<std::uint8_t, 19> EncodeMonsterAi4SkillResult(int index, std::uint32_t caster, std::uint32_t target,
                                                           std::uint16_t secondary, std::uint8_t flags)
{
    std::array<std::uint8_t, 19> frame{19, 0, main_to_client::skillResult, static_cast<std::uint8_t>(index)};
    auto* out = WriteU32(frame.data() + 4, caster);
    out = WriteU32(out, target);
    *out++ = 1;
    *out++ = index == monster_ai4::sparkSkill ? 5 : 10;
    out = WriteU16(out, monster_ai4::safeAddressWord);
    out = WriteU16(out, secondary);
    *out = flags;
    return frame;
}
} // namespace protocol
} // namespace mainsvrt
