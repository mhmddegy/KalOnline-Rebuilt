#include "mainsvrt/protocol/PlayerScenePackets.h"

#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/CocoonForm.h"

#include <algorithm>

namespace mainsvrt {
namespace protocol {

PlayerCreateFrame EncodePlayerCreate(std::uint32_t id, const CharacterProfile& profile,
                                     PlayerCreateAudience audience, std::uint32_t generalState)
{
    PlayerCreateFrame frame{};
    if (!id || profile.name.empty() || profile.name.size() > CharacterProfile::maxNameLength) {
        return frame;
    }

    constexpr std::uint8_t selfClassFlag = 0x80;
    constexpr std::size_t equipmentAppearanceBytes = 14;
    const auto& title = profile.guild.title;
    const auto& guildName = profile.guild.guildName;
    const bool showGuildNames = profile.guildAssociated && profile.guild.showNames;
    if (showGuildNames && (title.size() > guild_limits::title || guildName.size() > guild_limits::name)) return frame;
    frame.size = static_cast<std::uint16_t>(guildlessPlayerCreateBaseSize + profile.name.size() +
        (showGuildNames ? title.size() + guildName.size() : 0));
    auto* cursor = WriteU16(frame.bytes.data(), frame.size);
    *cursor++ = main_to_client::playerCreated;
    cursor = WriteU32(cursor, id);
    cursor = std::copy(profile.name.begin(), profile.name.end(), cursor);
    *cursor++ = 0;
    const auto classOffset = audience == PlayerCreateAudience::Self ? selfClassFlag : 0;
    *cursor++ = static_cast<std::uint8_t>(profile.characterClass + classOffset);
    cursor = WriteU32(cursor, profile.properties.x);
    cursor = WriteU32(cursor, profile.properties.y);
    cursor = WriteU32(cursor, profile.properties.z);
    cursor = WriteU16(cursor, profile.properties.direction);
    generalState |= profile.generalState;
    if (profile.knockedOut) {
        generalState |= main_to_client::player_state::knockedOut;
    }
    if (profile.revivalPending) {
        generalState |= main_to_client::player_state::revivalPending;
    }
    cursor = WriteU32(cursor, generalState);
    cursor = WriteU16(cursor, profile.weapon.index);
    for (std::size_t slot = 1; slot < equipmentAppearanceBytes / sizeof(std::uint16_t); ++slot) {
        cursor = WriteU16(cursor, profile.armor.indices[slot]);
    }
    *cursor++ = profile.face;
    *cursor++ = profile.hair;
    cursor = WriteU64(cursor, profile.magicState); // Original player+120/+124 MState.
    if (showGuildNames) cursor = std::copy(title.begin(), title.end(), cursor);
    *cursor++ = 0;
    if (showGuildNames) cursor = std::copy(guildName.begin(), guildName.end(), cursor);
    *cursor++ = 0;
    cursor = WriteU32(cursor, profile.guildId);
    *cursor++ = CocoonAppearance(profile.cocoonSpecies, profile.cocoonTier);
    WriteU32(cursor, static_cast<std::uint32_t>(profile.guild.metadata)); // Standard.
    return frame;
}

std::array<std::uint8_t, 11> EncodePlayerState(std::uint32_t id, std::uint32_t generalState)
{
    std::array<std::uint8_t, 11> frame{11, 0, main_to_client::playerState};
    auto* cursor = WriteU32(frame.data() + 3, id);
    WriteU32(cursor, generalState);
    return frame;
}

std::array<std::uint8_t, 15> EncodePlayerMagicState(std::uint32_t id, std::uint64_t magicState)
{
    std::array<std::uint8_t, 15> frame{15, 0, main_to_client::actorMagicState};
    WriteU64(WriteU32(frame.data() + 3, id), magicState);
    return frame;
}

std::array<std::uint8_t, 7> EncodePlayerRemoved(std::uint32_t id)
{
    std::array<std::uint8_t, 7> frame;
    auto* cursor = WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    *cursor++ = main_to_client::playerRemoved;
    WriteU32(cursor, id);
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
