#include "mainsvrt/protocol/CharacterPropertyPackets.h"

#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/CharacterProfile.h"

#include <initializer_list>

namespace mainsvrt {
namespace protocol {
namespace {

BasePropertyNotice MakeBasePropertyNotice(std::uint8_t property, std::uint8_t value,
                                         std::initializer_list<std::uint16_t> derived)
{
    BasePropertyNotice notice{};
    notice.size = static_cast<std::uint8_t>(5 + derived.size() * sizeof(std::uint16_t));
    auto* output = WriteU16(notice.bytes.data(), notice.size);
    *output++ = main_to_client::updateProperty;
    *output++ = property;
    *output++ = value;
    for (const auto word : derived) {
        output = WriteU16(output, word);
    }
    return notice;
}

} // namespace

std::array<std::uint8_t, 57> EncodeCharacterPropertySnapshot(const CharacterProfile& profile)
{
    const auto& properties = profile.properties;
    const auto physical = profile.PhysicalAttack();
    const auto magic = profile.MagicAttack();
    std::array<std::uint8_t, 57> packet{57, 0, main_to_client::propertySnapshot};
    auto* output = packet.data() + 3;
    *output++ = properties.specialty;
    *output++ = 0;  // Empty string in the activation writer.
    *output++ = static_cast<std::uint8_t>(properties.combatRole);
    output = WriteU16(output, static_cast<std::uint16_t>(properties.contribution));
    *output++ = static_cast<std::uint8_t>(profile.EffectiveAttribute(PlayerAttribute::Strength));
    *output++ = static_cast<std::uint8_t>(profile.EffectiveAttribute(PlayerAttribute::Health));
    *output++ = static_cast<std::uint8_t>(profile.EffectiveAttribute(PlayerAttribute::Intelligence));
    *output++ = static_cast<std::uint8_t>(profile.EffectiveAttribute(PlayerAttribute::Wisdom));
    *output++ = static_cast<std::uint8_t>(profile.EffectiveAttribute(PlayerAttribute::Dexterity));
    output = WriteU16(output, static_cast<std::uint16_t>(properties.currentHp));
    output = WriteU16(output, static_cast<std::uint16_t>(profile.MaximumHp()));
    output = WriteU16(output, static_cast<std::uint16_t>(properties.currentMp));
    output = WriteU16(output, static_cast<std::uint16_t>(profile.MaximumMp()));
    output = WriteU16(output, static_cast<std::uint16_t>(physical.hit));
    output = WriteU16(output, static_cast<std::uint16_t>(physical.dodge));
    output = WriteU16(output, static_cast<std::uint16_t>(profile.PhysicalDefense(0)));
    *output++ = static_cast<std::uint8_t>(profile.PhysicalAbsorption());
    output = WriteU64(output, properties.experience);
    output = WriteU16(output, static_cast<std::uint16_t>(physical.minimumAttack));
    output = WriteU16(output, static_cast<std::uint16_t>(physical.maximumAttack));
    output = WriteU16(output, static_cast<std::uint16_t>(magic.minimumMagic));
    output = WriteU16(output, static_cast<std::uint16_t>(magic.maximumMagic));
    output = WriteU16(output, static_cast<std::uint16_t>(properties.propertyPoints));
    output = WriteU16(output, static_cast<std::uint16_t>(properties.skillPoints));
    const auto elementalResistance = static_cast<std::uint8_t>(profile.ElementalResistance(0));
    *output++ = elementalResistance;
    *output++ = static_cast<std::uint8_t>(profile.ElementalResistance(1));
    *output++ = static_cast<std::uint8_t>(profile.ElementalResistance(2));
    *output++ = static_cast<std::uint8_t>(profile.ElementalResistance(3));
    *output++ = static_cast<std::uint8_t>(profile.ElementalResistance(4));
    WriteU32(output, properties.rage);
    return packet;
}

std::array<std::uint8_t, 5> EncodePropertyAllocationDenied(std::uint8_t cost)
{
    return {5, 0, main_to_client::messageWithValue, client_message::propertyAllocationDenied, cost};
}

std::array<std::uint8_t, 5> EncodePropertyByte(std::uint8_t property, std::uint8_t value)
{
    return {5, 0, main_to_client::updateProperty, property, value};
}

std::array<std::uint8_t, 6> EncodePropertyWord(std::uint8_t property, std::uint16_t value)
{
    std::array<std::uint8_t, 6> packet{6, 0, main_to_client::updateProperty, property};
    WriteU16(packet.data() + 4, value);
    return packet;
}

std::array<std::uint8_t, 8> EncodePropertyWords(std::uint8_t property, std::uint16_t first, std::uint16_t second)
{
    std::array<std::uint8_t, 8> packet{8, 0, main_to_client::updateProperty, property};
    auto* output = WriteU16(packet.data() + 4, first);
    WriteU16(output, second);
    return packet;
}

std::array<std::uint8_t, 8> EncodeMaximumHpNotice(std::uint32_t currentHp, std::uint32_t maximumHp)
{
    return EncodePropertyWords(character_property::maximumHp, static_cast<std::uint16_t>(currentHp),
                                static_cast<std::uint16_t>(maximumHp));
}

std::array<std::uint8_t, 20> EncodeExperienceNotice(std::uint64_t experience, std::uint64_t award)
{
    std::array<std::uint8_t, 20> packet{20, 0, main_to_client::updateProperty, character_property::experience};
    auto* output = WriteU64(packet.data() + 4, experience);
    WriteU64(output, award);
    return packet;
}

std::array<std::uint8_t, 8> EncodeRageNotice(std::uint32_t value)
{
    std::array<std::uint8_t, 8> packet{8, 0, main_to_client::updateProperty, character_property::rage};
    WriteU32(packet.data() + 4, value);
    return packet;
}

std::array<std::uint8_t, 8> EncodeLevelUpEffect(std::uint32_t worldId)
{
    std::array<std::uint8_t, 8> packet{8, 0, main_to_client::playerAction};
    *WriteU32(packet.data() + 3, worldId) = main_to_client::player_action::levelUp;
    return packet;
}

std::array<std::uint8_t, 8> EncodeItemUseEffect(std::uint32_t worldId, std::uint8_t effect)
{
    std::array<std::uint8_t, 8> packet{8, 0, main_to_client::playerAction};
    *WriteU32(packet.data() + 3, worldId) = effect;
    return packet;
}

BasePropertyNotice EncodeBasePropertyNotice(std::uint8_t property, std::uint8_t value, const CharacterProfile& profile)
{
    switch (property) {
    case character_property::strength: {
        const auto attack = profile.PhysicalAttack();
        return MakeBasePropertyNotice(property, value, {static_cast<std::uint16_t>(attack.hit),
                                      static_cast<std::uint16_t>(attack.minimumAttack), static_cast<std::uint16_t>(attack.maximumAttack)});
    }
    case character_property::health:
        return MakeBasePropertyNotice(property, value, {static_cast<std::uint16_t>(profile.properties.currentHp),
                                      static_cast<std::uint16_t>(profile.MaximumHp()), static_cast<std::uint16_t>(profile.ElementalResistance(4))});
    case character_property::intelligence: {
        const auto attack = profile.MagicAttack();
        return MakeBasePropertyNotice(property, value,
                                      {static_cast<std::uint16_t>(attack.minimumMagic), static_cast<std::uint16_t>(attack.maximumMagic),
                                        static_cast<std::uint16_t>(profile.ElementalResistance(0)),
                                        static_cast<std::uint16_t>(profile.ElementalResistance(1)), static_cast<std::uint16_t>(profile.ElementalResistance(2))});
    }
    case character_property::wisdom:
        return MakeBasePropertyNotice(property, value, {static_cast<std::uint16_t>(profile.properties.currentMp),
                                      static_cast<std::uint16_t>(profile.MaximumMp()), static_cast<std::uint16_t>(profile.ElementalResistance(3))});
    case character_property::dexterity: {
        const auto attack = profile.PhysicalAttack();
        return MakeBasePropertyNotice(property, value,
                                      {static_cast<std::uint16_t>(attack.hit), static_cast<std::uint16_t>(attack.dodge),
                                        static_cast<std::uint16_t>(attack.minimumAttack), static_cast<std::uint16_t>(attack.maximumAttack)});
    }
    default:
        return {};
    }
}

std::array<std::uint8_t, 12> EncodeBasePropertyUpdate(std::uint32_t characterId, std::uint16_t points,
                                                     std::uint8_t property, std::uint8_t value)
{
    std::array<std::uint8_t, 12> packet{12, 0, main_to_db::updateCharacterProperty};
    auto* output = WriteU32(packet.data() + 3, characterId);
    *output++ = character_property::unspentPoints;
    output = WriteU16(output, points);
    *output++ = property;
    *output = value;
    return packet;
}

std::array<std::uint8_t, 16> EncodePartyMemberHp(std::uint32_t worldId, std::uint32_t currentHp, std::uint32_t maximumHp)
{
    std::array<std::uint8_t, 16> packet{16, 0, main_to_client::updateParty};
    auto* output = WriteU32(packet.data() + 3, worldId);
    *output++ = character_property::currentHp;
    output = WriteU32(output, currentHp);
    WriteU32(output, maximumHp);
    return packet;
}

} // namespace protocol
} // namespace mainsvrt
