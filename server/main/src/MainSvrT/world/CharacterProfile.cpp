#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/world/KnightPhysicalPassive.h"
#include "mainsvrt/world/ArcherPhysicalPassive.h"
#include "mainsvrt/world/PlayerBlocking.h"
#include "mainsvrt/world/PlayerDeath.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/PlayerEvents.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <new>
#include <utility>

namespace mainsvrt {
namespace {

// Offsets relative to the byte immediately after the name terminator.
constexpr std::size_t experienceOffset = 3 + sizeof(std::uint16_t);
constexpr std::size_t guildIdOffset = experienceOffset + sizeof(std::uint64_t);
constexpr std::size_t guildFieldsSize = sizeof(std::uint32_t) + 1;
constexpr std::size_t combatRoleOffset = guildIdOffset + sizeof(std::uint32_t);
constexpr std::size_t statsOffset = guildIdOffset + guildFieldsSize;
constexpr std::size_t healthAndPointsOffset = statsOffset + 5;
constexpr std::size_t killedOffset = healthAndPointsOffset + 4 * sizeof(std::uint16_t);
constexpr std::size_t mapOffset = killedOffset + 1;
constexpr std::size_t coordinatesOffset = mapOffset + 1;
constexpr std::size_t appearanceOffset = coordinatesOffset + 3 * sizeof(std::uint32_t);
// Face, hair and revival ID precede rage.
constexpr std::size_t rageOffset = appearanceOffset + 3;
constexpr std::size_t fixedFieldsSize = rageOffset + sizeof(std::uint32_t);

constexpr std::size_t loadGuildIdSize = sizeof(std::uint32_t);
constexpr std::size_t collectionCountSize = 4; // Skills, inventory, storage and quest counts.
constexpr std::uint32_t eventSectionFlag = 4;

std::int32_t SignedModifierBits(std::uint32_t bits)
{
    std::int32_t value;
    std::memcpy(&value,&bits,sizeof(value));
    return value;
}

std::int32_t AddModifierSources(std::int32_t left,std::int32_t right)
{
    return SignedModifierBits(static_cast<std::uint32_t>(left)+static_cast<std::uint32_t>(right));
}

} // namespace

const protocol::PersistedSkill* CharacterProfile::ReinforceVitality() const
{
    if (characterClass >= 3) {
        return nullptr;
    }
    const auto slot = protocol::FindPersistedSkillSlot(skills, protocol::passive_skill::reinforceVitality);
    return slot == skills.size() ? nullptr : &skills[slot];
}

std::uint32_t CharacterProfile::MaximumHp() const
{
    if (modifiersActive) return static_cast<std::uint32_t>(modifiers.MaximumHp());
    constexpr int healthDivisors[] = {10, 14, 13};
    const auto health = properties.health;
    const auto base = 52 * properties.level / 3 + 115;
    const auto healthBonus = characterClass < 3 ? 2 * health * health / healthDivisors[characterClass] : 0;
    const auto passives=ProjectRegisteredSkillPassives(*this);
    return static_cast<std::uint32_t>(AddModifierSources(base+healthBonus,passives.external.flatMaximumHp));
}

std::uint32_t CharacterProfile::MaximumMp() const
{
    if (modifiersActive) return static_cast<std::uint32_t>(modifiers.MaximumMp());
    constexpr int wisdomDivisors[] = {13, 10, 12};
    const auto wisdom = properties.wisdom;
    const auto base = 8 * properties.level + 140 + wisdom;
    const auto maximum = characterClass < 3 ? base + 2 * wisdom * wisdom / wisdomDivisors[characterClass] : base;
    return static_cast<std::uint32_t>(maximum);
}

bool CharacterProfile::EnsureModifierState()
{
    if (modifiersActive) return true;
    PlayerModifierBase base;
    base.attributes = {properties.strength,properties.health,properties.intelligence,
        properties.wisdom,properties.dexterity};
    base.level = properties.level;
    base.characterClass = characterClass;
    base.currentHp = SignedModifierBits(properties.currentHp);
    base.currentMp = SignedModifierBits(properties.currentMp);
    if (!modifiers.Initialize(base)) return false;
    modifiersActive = true;
    RefreshModifierSources();
    return true;
}

void CharacterProfile::RefreshModifierSources()
{
    if (!modifiersActive) return;
    PlayerModifierExternalChannels external;
    const auto passives=ProjectRegisteredSkillPassives(*this);
    const auto& channels=passives.external;
    external.combat.hit=AddModifierSources(weapon.hit,channels.combat.hit);
    external.combat.dodge=armor.dodge;
    external.combat.minimumPhysical=AddModifierSources(weapon.minimumAttack,channels.combat.minimumPhysical);
    external.combat.maximumPhysical=AddModifierSources(weapon.maximumAttack,channels.combat.maximumPhysical);
    external.combat.minimumMagic=weapon.minimumMagic;external.combat.maximumMagic=weapon.maximumMagic;
    external.combat.defense={{armor.defense[0],armor.defense[1]}};external.combat.absorption=armor.absorption;
    external.combat.attackSpeed=weapon.attackSpeed;
    // Passive resource contribution is outside the base HP percent channel.
    external.flatMaximumHp=channels.flatMaximumHp;
    external.absoluteInternal31=channels.absoluteInternal31;external.percentInternal31=channels.percentInternal31;
    modifiers.SetExternalChannels(external);
}

void CharacterProfile::RebaseModifierAttribute(std::uint8_t property)
{
    if (!modifiersActive) return;
    const auto* saved = properties.BaseProperty(property);
    if (!saved) return;
    modifiers.RebaseAttribute(static_cast<PlayerAttribute>(property),*saved);
    RefreshModifierSources();
}

void CharacterProfile::RebaseModifierLevel()
{
    if (!modifiersActive) return;
    modifiers.RebaseLevel(properties.level);
    RefreshModifierSources();
}

std::int32_t CharacterProfile::EffectiveAttribute(PlayerAttribute attribute) const
{
    if (modifiersActive) return modifiers.Attribute(attribute);
    switch (attribute) {
    case PlayerAttribute::Strength: return properties.strength;
    case PlayerAttribute::Health: return properties.health;
    case PlayerAttribute::Intelligence: return properties.intelligence;
    case PlayerAttribute::Wisdom: return properties.wisdom;
    case PlayerAttribute::Dexterity: return properties.dexterity;
    }
    return 0;
}

std::int32_t CharacterProfile::ElementalResistance(std::size_t channel) const
{
    if (modifiersActive) return modifiers.Resistance(channel);
    if (channel < 3) return properties.intelligence/9;
    if (channel == 3) return properties.wisdom/9;
    return channel == 4 ? properties.health/9 : 0;
}

std::int32_t CharacterProfile::AttackSpeed() const
{
    if (modifiersActive) return modifiers.AttackSpeed();
    return weapon.attackSpeed ? weapon.attackSpeed : (std::numeric_limits<std::int32_t>::max)();
}

std::int32_t CharacterProfile::SkillInternal31(bool percent) const
{
    const auto source=ProjectRegisteredSkillPassives(*this).external;
    return AddModifierSources(percent?source.percentInternal31:source.absoluteInternal31,
        modifiersActive?(percent?modifiers.percentInternal31:modifiers.absoluteInternal31):0);
}
std::int32_t CharacterProfile::MagePassiveChannel(std::size_t channel) const
{
    const auto source=ProjectRegisteredSkillPassives(*this);
    return channel<source.mageChannels.size()?source.mageChannels[channel]:0;
}
std::int32_t CharacterProfile::RestingSkillRank() const
{return ProjectRegisteredSkillPassives(*this).restingRank;}

std::uint8_t* CharacterProperties::BaseProperty(std::uint8_t property)
{
    switch (property) {
    case protocol::character_property::strength: return &strength;
    case protocol::character_property::health: return &health;
    case protocol::character_property::intelligence: return &intelligence;
    case protocol::character_property::wisdom: return &wisdom;
    case protocol::character_property::dexterity: return &dexterity;
    default: return nullptr;
    }
}

std::uint8_t CharacterProfile::BasePropertyPointCost(std::uint8_t property, std::uint8_t value) const
{
    constexpr std::uint8_t statLimit = 250;
    constexpr std::array<std::uint8_t, 7> regularThresholds{{50, 70, 90, 110, 130, 150, 200}};
    constexpr std::array<std::uint8_t, 7> favoredThresholds{{60, 90, 120, 150, 180, 210, 240}};
    if (value >= statLimit) {
        return 0;
    }
    const bool favored = (characterClass == 0 && property == protocol::character_property::strength) ||
        (characterClass == 1 && property == protocol::character_property::intelligence) ||
        (characterClass == 2 && property == protocol::character_property::dexterity);
    const auto& thresholds = favored ? favoredThresholds : regularThresholds;
    const auto next = std::upper_bound(thresholds.begin(), thresholds.end(), value);
    return static_cast<std::uint8_t>(1 + (next - thresholds.begin()));
}

PhysicalAttackStats CharacterProfile::PhysicalAttack() const
{
    if (modifiersActive) return {modifiers.Hit(),modifiers.Dodge(),
        modifiers.MinimumPhysicalAttack(),modifiers.MaximumPhysicalAttack()};
    auto stats = UnequippedPhysicalAttack();
    stats.hit += weapon.hit;
    stats.dodge += armor.dodge;
    stats.minimumAttack += weapon.minimumAttack;
    stats.maximumAttack += weapon.maximumAttack;
    return stats;
}

PhysicalAttackStats CharacterProfile::UnequippedPhysicalAttack() const
{
    const int strength = properties.strength;
    const int dexterity = properties.dexterity;
    const int level = properties.level;
    const auto passive=ProjectRegisteredSkillPassives(*this).external.combat;
    return {
        AddModifierSources(dexterity/8+15*strength/54,passive.hit),
        dexterity/3,
        AddModifierSources((dexterity-5)/11+(11*strength-80)/30+7*level/10+1,passive.minimumPhysical),
        AddModifierSources(18*dexterity/77+(8*strength-25)/15+level,passive.maximumPhysical)
    };
}

int CharacterProfile::PhysicalDefense(int attackType) const
{
    if (modifiersActive) return modifiers.Defense(attackType == 1 ? 1 : 0);
    return armor.defense[attackType == 1 ? 1 : 0];
}

int CharacterProfile::PhysicalAbsorption() const
{
    if (modifiersActive) return modifiers.Absorption();
    return armor.absorption;
}

MagicAttackStats CharacterProfile::MagicAttack() const
{
    if (modifiersActive) return {modifiers.MinimumMagicAttack(),modifiers.MaximumMagicAttack()};
    const int intelligence = properties.intelligence;
    const int wisdom = properties.wisdom;
    return {
        wisdom / 7 + (7 * intelligence - 20) / 12 - 3 + weapon.minimumMagic,
        14 * wisdom / 45 + 7 * intelligence / 12 - 3 + weapon.maximumMagic
    };
}

bool DecodeCharacterProfile(const std::uint8_t* data, std::size_t size, std::uint32_t eventFlags,
                            const CItemDefinitions& itemDefinitions, int country, CharacterProfile& result)
{
    if (!data || size < 3 || data[0] == 1) {
        return false;
    }
    const auto* name = data + 1;
    const auto nameSearchSize = (std::min)(size - 1, CharacterProfile::maxNameLength + 1);
    const auto* nameEnd = static_cast<const std::uint8_t*>(std::memchr(name, 0, nameSearchSize));
    if (!nameEnd || nameEnd == name) {
        return false;
    }

    const auto* fields = nameEnd + 1;
    const std::size_t minimumCountSize = (eventFlags & eventSectionFlag) != 0 ? 2 : 1; // Event and mentoring counts.
    const auto minimumFooterSize = minimumCountSize + 1 + loadGuildIdSize; // Include the buff count.
    if (size - static_cast<std::size_t>(fields - data) < fixedFieldsSize + collectionCountSize + minimumFooterSize) {
        return false;
    }

    const auto* end = data + size;
    const auto* collections = fields + fixedFieldsSize;
    const auto x = protocol::ReadU32(fields + coordinatesOffset);
    if (x > static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)())) {
        return false;
    }
    CharacterProfile decoded;
    try {
        if (!protocol::DecodePersistedSkills(collections, end, decoded.skills) ||
            !protocol::DecodeCharacterInventory(collections, end, itemDefinitions, country, decoded.inventory,
                                              &decoded.currencyItemId, &decoded.armorModifierCorrections,
                                              &decoded.loadedEnforcedOptionInfos) ||
            !protocol::DecodeStoredInventory(collections, end, decoded.storage) ||
            !protocol::DecodeQuestFlags(collections, end, decoded.questFlags)) {
            return false;
        }
        decoded.questItemCount = std::count_if(decoded.inventory.begin(), decoded.inventory.end(),
            [](const protocol::InventoryItem& item) { return item.questCommon; });
        if ((eventFlags & eventSectionFlag) != 0 &&
            !protocol::DecodePlayerEvents(collections, end, decoded.playerEvents)) return false;
        if (!protocol::DecodeMentoringRelations(collections, end, decoded.mentoring)) return false;
        for (const auto& relation : decoded.mentoring) {
            if (relation.type == 0 && static_cast<std::int32_t>(relation.characterId) > 20000000)
                decoded.mentorRewardLimit = true;
        }
        if (!protocol::DecodeStateMarkers(collections, end, decoded.stateMarkers) ||
            protocol::DecodeGuildTrailer(collections, end, decoded.guildTrailer) != protocol::GuildDecodeStatus::Complete ||
            collections != end) {
            return false;
        }
        decoded.name.assign(reinterpret_cast<const char*>(name), static_cast<std::size_t>(nameEnd - name));
    } catch (const std::bad_alloc&) {
        return false;
    }
    decoded.admin = data[0];
    decoded.characterClass = fields[0];
    decoded.face = fields[appearanceOffset];
    decoded.hair = fields[appearanceOffset + 1];
    decoded.revivalId = fields[appearanceOffset + 2];
    decoded.guildId = protocol::ReadU32(fields + guildIdOffset);
    decoded.knockedOut = decoded.stateMarkers.Find(protocol::StateMarkerType::Knockout) != nullptr;
    if (decoded.stateMarkers.Find(protocol::StateMarkerType::PlayerKillerDefeat)) decoded.transientState |= character_transient_state::killedPlayerKiller;
    if (decoded.stateMarkers.Find(protocol::StateMarkerType::PlayerKillerDeath)) decoded.transientState |= character_transient_state::killedByPlayerKiller;
    auto& properties = decoded.properties;
    properties.level = fields[2];
    properties.specialty = fields[1];
    properties.contribution = protocol::ReadU16(fields + 3);
    properties.experience = protocol::ReadU64(fields + experienceOffset);
    properties.combatRole = fields[combatRoleOffset];
    properties.strength = fields[statsOffset];
    properties.health = fields[statsOffset + 1];
    properties.intelligence = fields[statsOffset + 2];
    properties.wisdom = fields[statsOffset + 3];
    properties.dexterity = fields[statsOffset + 4];
    properties.currentHp = protocol::ReadU16(fields + healthAndPointsOffset);
    properties.currentMp = protocol::ReadU16(fields + healthAndPointsOffset + sizeof(std::uint16_t));
    properties.propertyPoints = protocol::ReadU16(fields + healthAndPointsOffset + 2 * sizeof(std::uint16_t));
    properties.skillPoints = protocol::ReadU16(fields + healthAndPointsOffset + 3 * sizeof(std::uint16_t));
    properties.killed = fields[killedOffset];
    properties.map = fields[mapOffset];
    properties.x = x;
    properties.y = protocol::ReadU32(fields + coordinatesOffset + sizeof(std::uint32_t));
    properties.z = protocol::ReadU32(fields + coordinatesOffset + 2 * sizeof(std::uint32_t));
    properties.rage = protocol::ReadU32(fields + rageOffset);
    for (const auto& quest : decoded.questFlags) {
        decoded.questProgress.emplace(quest.questId, QuestProgress{quest.flag, quest.cleared});
    }
    decoded.blocking = LearnedBlockingContribution(decoded);
    result = std::move(decoded);
    return true;
}

} // namespace mainsvrt
