#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/net/PlayerPropertySave.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/PartyPackets.h"
#include "mainsvrt/world/CharacterExperience.h"
#include "mainsvrt/world/CharacterPoints.h"
#include "mainsvrt/world/PartyExperience.h"

#include <map>

namespace mainsvrt {

bool CClientListener::AwardMonsterExperience(Connection* attacker, const Monster& monster, int baseExperience,
                                            MonsterExperienceOwner& dropOwner)
{
    const bool doubleFromEvent = (config_.eventFlags & protocol::event_flag::doubleExperience) != 0;
    bool attackerQueued = true;
    std::int32_t highestShare = 0;
    std::int32_t adjustedTotal = 0;
    struct GroupContribution { std::uint64_t id; std::uint32_t damage; };
    std::map<Party*, GroupContribution> groups;
    dropOwner = {};
    for (const auto& contribution : monster.hostility) {
        const auto player = FindWorldCharacter(contribution.first);
        // Departed-player shares remain in the denominator (their retained-object settlement is separate).
        if (!player || player->finishAfterWrite) {
            continue;
        }
        const auto party = parties_.find(player->partyId);
        if (party != parties_.end()) {
            const auto inserted = groups.emplace(&party->second, GroupContribution{party->first, contribution.second});
            if (!inserted.second) inserted.first->second.damage += contribution.second;
            continue;
        }
        const auto adjusted = CalculateMonsterExperience(baseExperience, monster.level, player->loadedCharacter->properties.level,
                                                          contribution.second, monster.totalDamage, false, false);
        adjustedTotal = AddCharacterPoints(adjustedTotal, static_cast<std::int32_t>(adjusted));
        if (static_cast<std::int32_t>(adjusted) > highestShare) {
            highestShare = static_cast<std::int32_t>(adjusted);
            dropOwner = {MonsterExperienceOwner::Kind::Player, contribution.first};
        }
        const auto award = ApplySoloMonsterExperienceBonuses(static_cast<std::uint32_t>(adjusted), doubleFromEvent,
                                                             player->loadedCharacter->extendedMagicState);
        if (award && !GrantExperience(*player, award)) {
            if (player.get() == attacker) {
                attackerQueued = false;
            } else {
                Retire(*player);
            }
        }
    }
    for (const auto& group : groups) {
        const auto id = group.second.id;
        const auto adjusted = AwardPartyMonsterExperience(*group.first, monster, baseExperience,
            group.second.damage, doubleFromEvent, attacker, attackerQueued);
        if (highestShare < adjusted) {
            highestShare = adjusted;
            dropOwner = {MonsterExperienceOwner::Kind::Party, id};
        }
        adjustedTotal = AddCharacterPoints(adjustedTotal, adjusted);
    }
    if (AddCharacterPoints(AddCharacterPoints(adjustedTotal, adjustedTotal), 1) < baseExperience) {
        dropOwner = {};
    }
    return attackerQueued;
}

bool CClientListener::GrantExperience(Connection& client, std::uint64_t award)
{
    auto& properties = client.loadedCharacter->properties;
    if (config_.systemFlags & protocol::system_flag::doubleExperience) {
        award *= 2; // Shared property25 applies System100 exactly once, including quest awards.
    }
    properties.experience += award; // ADD/ADC modulo2^64, including sign-extended negative deltas.
    auto nextLevel = ExperienceForNextLevel(properties.level);
    bool queued = true;
    while (nextLevel && ExperienceAtLeast(properties.experience, nextLevel)) {
        properties.experience -= nextLevel;
        queued = IncreaseCharacterLevel(client) && queued;
        nextLevel = ExperienceForNextLevel(properties.level);
    }
    const auto response = protocol::EncodeExperienceNotice(properties.experience, award);
    return QueueOutput(client, response.data(), static_cast<DWORD>(response.size()), true) && queued;
}

bool CClientListener::IncreaseCharacterLevel(Connection& client)
{
    using namespace protocol::character_property;
    auto& profile = *client.loadedCharacter;
    auto& properties = profile.properties;
    ++properties.level;
    if (profile.guildAssociated)
        guildRegistry_.UpdateLevel(profile.guildId, client.characterId, client.sessionId, properties.level);
    profile.RebaseModifierLevel();
    properties.currentHp = profile.MaximumHp();
    properties.currentMp = profile.MaximumMp();
    const auto stats = profile.PhysicalAttack();

    bool queued = true;
    const auto notify = [&](const auto& packet) {
        queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && queued;
    };
    notify(protocol::EncodePropertyByte(level, properties.level));
    notify(protocol::EncodeMaximumHpNotice(properties.currentHp, properties.currentHp));
    const auto mp = static_cast<std::uint16_t>(properties.currentMp);
    notify(protocol::EncodePropertyWords(maximumMp, mp, mp));
    notify(protocol::EncodePropertyWords(physicalAttack, static_cast<std::uint16_t>(stats.minimumAttack),
                                         static_cast<std::uint16_t>(stats.maximumAttack)));
    const auto effect = protocol::EncodeLevelUpEffect(client.worldCharacterId);
    const bool effectQueued = BroadcastPlayerSightPacket(client, effect.data(), static_cast<DWORD>(effect.size()),
                                                          properties.x, properties.y);
    const bool partyHpQueued = QueuePartyMemberHealth(client, properties.currentHp);
    const bool partyLevelQueued = QueuePartyMemberLevel(client);

    properties.propertyPoints = AddCharacterPoints(properties.propertyPoints, 5);
    notify(protocol::EncodePropertyWord(unspentPoints, static_cast<std::uint16_t>(properties.propertyPoints)));
    properties.skillPoints = AddCharacterPoints(properties.skillPoints, 1);
    notify(protocol::EncodePropertyWord(unspentSkillPoints, static_cast<std::uint16_t>(properties.skillPoints)));
    properties.killed = 0;
    QueuePlayerPropertySave(database_, client.characterId, profile,
                                                          protocol::main_to_db::CharacterSaveMode::LevelChanged);
    UpdateMentoringLevel(client);
    return queued && effectQueued && partyHpQueued && partyLevelQueued;
}

} // namespace mainsvrt
