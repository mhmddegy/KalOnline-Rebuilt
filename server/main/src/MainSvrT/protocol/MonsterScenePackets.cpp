#include "mainsvrt/protocol/MonsterScenePackets.h"

#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/Monster.h"

namespace mainsvrt {
namespace protocol {

std::array<std::uint8_t, 46> EncodeMonsterCreated(const Monster& monster)
{
    std::array<std::uint8_t, 46> frame{46, 0, main_to_client::monsterCreated};
    auto* output = WriteU16(frame.data() + 3, static_cast<std::uint16_t>(monster.definitionIndex));
    output = WriteU32(output, monster.id);
    output = WriteU32(output, monster.x);
    output = WriteU32(output, monster.y);
    output = WriteU16(output, monster.direction);
    output = WriteU32(output, monster.currentHp);
    output = WriteU32(output, monster.maximumHp);
    output = WriteU32(output, monster.sealBoss ? monster.sealBossState : (monster.eggRole == MonsterEggRole::Egg ? 0x2000u : (monster.IsCorpse() ? 1u : 0u))); // General state.
    output = WriteU64(output, monster.MagicState());
    *output++ = 0; // Guild name.
    *output++ = static_cast<std::uint8_t>(monster.race | (monster.sealBoss ? 0x80u : 0u));
    output = WriteU32(output, 0); // Guild ID.
    *output = 0; // Operator name.
    return frame;
}

std::array<std::uint8_t, 7> EncodeMonsterRemoved(std::uint32_t worldId)
{
    std::array<std::uint8_t, 7> frame{7, 0, main_to_client::monsterRemoved};
    WriteU32(frame.data() + 3, worldId);
    return frame;
}

std::array<std::uint8_t, 10> EncodeMonsterMovement(std::uint32_t worldId, std::int8_t dx, std::int8_t dy,
                                                  main_to_client::monster_movement::Mode mode, bool stopped)
{
    std::array<std::uint8_t, 10> frame{10, 0, stopped ? main_to_client::monsterStopped : main_to_client::monsterMoved};
    WriteU32(frame.data() + 3, worldId);
    frame[7] = static_cast<std::uint8_t>(dx);
    frame[8] = static_cast<std::uint8_t>(dy);
    frame[9] = static_cast<std::uint8_t>(mode);
    return frame;
}

std::array<std::uint8_t, 12> EncodeMonsterHealth(std::uint32_t worldId, std::uint32_t hp)
{
    std::array<std::uint8_t, 12> frame{12, 0, main_to_client::updateObjectProperty};
    auto* output = WriteU32(frame.data() + 3, worldId);
    *output++ = main_to_client::monster_property::currentHp;
    WriteU32(output, hp);
    return frame;
}

std::array<std::uint8_t, 15> EncodeMonsterMagicState(std::uint32_t worldId, std::uint64_t state)
{
    std::array<std::uint8_t, 15> frame{15, 0, main_to_client::actorMagicState};
    WriteU64(WriteU32(frame.data() + 3, worldId), state);
    return frame;
}

std::array<std::uint8_t, 10> EncodeMonsterMovementModifier(std::uint32_t worldId, std::int32_t modifier)
{
    std::array<std::uint8_t, 10> frame{10, 0, main_to_client::updateObjectProperty};
    auto* output = WriteU32(frame.data() + 3, worldId);
    *output++ = main_to_client::monster_property::movementModifier;
    WriteU16(output, static_cast<std::uint16_t>(modifier));
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
