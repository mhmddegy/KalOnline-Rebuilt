#include "mainsvrt/protocol/CharacterPersistence.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/CharacterProfile.h"

namespace mainsvrt {
namespace protocol {

CharacterSavePacket EncodeCharacterSave(std::uint32_t characterId, const CharacterProperties& properties,
                                        main_to_db::CharacterSaveMode mode)
{
    CharacterSavePacket packet{};
    auto* out = WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
    *out++ = main_to_db::saveCharacterProperties;
    out = WriteU32(out, characterId);
    *out++ = properties.level;
    *out++ = properties.specialty;
    out = WriteU16(out, static_cast<std::uint16_t>(properties.contribution));
    out = WriteU64(out, properties.experience);
    *out++ = static_cast<std::uint8_t>(properties.combatRole);
    *out++ = properties.strength;
    *out++ = properties.health;
    *out++ = properties.intelligence;
    *out++ = properties.wisdom;
    *out++ = properties.dexterity;
    out = WriteU16(out, static_cast<std::uint16_t>(properties.currentHp));
    out = WriteU16(out, static_cast<std::uint16_t>(properties.currentMp));
    out = WriteU16(out, static_cast<std::uint16_t>(properties.propertyPoints));
    out = WriteU16(out, static_cast<std::uint16_t>(properties.skillPoints));
    *out++ = static_cast<std::uint8_t>(properties.killed);
    *out++ = properties.map;
    out = WriteU32(out, properties.x);
    out = WriteU32(out, properties.y);
    out = WriteU32(out, properties.z);
    out = WriteU32(out, properties.rage);
    *out = static_cast<std::uint8_t>(mode);
    return packet;
}

} // namespace protocol
} // namespace mainsvrt
