#pragma once

#include <array>
#include <cstdint>

namespace mainsvrt {

struct CharacterProfile;

namespace protocol {

namespace character_property {
constexpr std::uint8_t strength = 0;
constexpr std::uint8_t health = 1;
constexpr std::uint8_t intelligence = 2;
constexpr std::uint8_t wisdom = 3;
constexpr std::uint8_t dexterity = 4;
constexpr std::uint8_t maximumHp = 5;
constexpr std::uint8_t maximumMp = 6;
constexpr std::uint8_t currentHp = 7;
constexpr std::uint8_t currentMp = 8;
constexpr std::uint8_t hit = 9;
constexpr std::uint8_t dodge = 10;
constexpr std::uint8_t minimumPhysicalAttack = 11;
constexpr std::uint8_t maximumPhysicalAttack = 12;
constexpr std::uint8_t defense = 15;
constexpr std::uint8_t absorption = 16;
constexpr std::uint8_t attackSpeed = 17;
constexpr std::uint8_t unspentPoints = 23;
constexpr std::uint8_t unspentSkillPoints = 24;
constexpr std::uint8_t experience = 25;
constexpr std::uint8_t level = 26;
constexpr std::uint8_t physicalAttack = 27;
constexpr std::uint8_t magicAttack = 28;
constexpr std::uint8_t contribution = 30;
constexpr std::uint8_t rage = 35;
}

namespace main_to_client {
namespace player_action {
constexpr std::uint8_t levelUp = 3;
}
namespace item_use {
constexpr std::uint8_t partyTeleportBlocked = 114;
}
}

struct BasePropertyNotice {
    std::array<std::uint8_t, 15> bytes;
    std::uint8_t size;
};

std::array<std::uint8_t, 57> EncodeCharacterPropertySnapshot(const CharacterProfile& profile);
std::array<std::uint8_t, 5> EncodePropertyAllocationDenied(std::uint8_t cost);
std::array<std::uint8_t, 5> EncodePropertyByte(std::uint8_t property, std::uint8_t value);
std::array<std::uint8_t, 6> EncodePropertyWord(std::uint8_t property, std::uint16_t value);
std::array<std::uint8_t, 8> EncodePropertyWords(std::uint8_t property, std::uint16_t first, std::uint16_t second);
std::array<std::uint8_t, 8> EncodeMaximumHpNotice(std::uint32_t currentHp, std::uint32_t maximumHp);
std::array<std::uint8_t, 20> EncodeExperienceNotice(std::uint64_t experience, std::uint64_t award);
std::array<std::uint8_t, 8> EncodeRageNotice(std::uint32_t value);
std::array<std::uint8_t, 8> EncodeLevelUpEffect(std::uint32_t worldId);
std::array<std::uint8_t, 8> EncodeItemUseEffect(std::uint32_t worldId, std::uint8_t effect);
BasePropertyNotice EncodeBasePropertyNotice(std::uint8_t property, std::uint8_t value, const CharacterProfile& profile);
std::array<std::uint8_t, 12> EncodeBasePropertyUpdate(std::uint32_t characterId, std::uint16_t points,
                                                     std::uint8_t property, std::uint8_t value);
std::array<std::uint8_t, 16> EncodePartyMemberHp(std::uint32_t worldId, std::uint32_t currentHp, std::uint32_t maximumHp);

} // namespace protocol
} // namespace mainsvrt
