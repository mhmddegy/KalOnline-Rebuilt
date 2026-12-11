#include "ClientConnection.h"

#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/world/PlayerBlocking.h"
#include "mainsvrt/world/KnightPhysicalPassive.h"
#include "mainsvrt/world/ArcherPhysicalPassive.h"

#include <limits>
#include <cstring>
#include <new>
#include <utility>

namespace mainsvrt {
namespace {

using Progression = CSkillDefinitions::Progression;
std::int32_t SignedRank(std::uint32_t bits){std::int32_t result;std::memcpy(&result,&bits,sizeof result);return result;}
std::int32_t RankAdd(std::int32_t a,std::int32_t b){return SignedRank(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));}
std::int32_t RankMul(std::int32_t a,std::int32_t b){return SignedRank(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));}

bool MeetsUpgradeLevel(Progression rule, int level, int currentRank, int minimumLevel)
{
    switch (rule) {
    case Progression::Resting: return currentRank == 1 && level >= 30;
    case Progression::KnightBlocking: return MeetsKnightBlockingUpgradeLevel(level, currentRank);
    case Progression::ArcherBlocking: return MeetsArcherBlockingUpgradeLevel(level, currentRank);
    case Progression::FatalPassive: return CSkillDefinitions::MeetsFatalPassiveUpgradeLevel(level, currentRank);
    case Progression::Generic: return level > RankAdd(RankAdd(minimumLevel,currentRank),-1);
    case Progression::ReinforceVitality: return level >= RankAdd(RankMul(5,currentRank),50);
    case Progression::KnightLevel53And62:return (currentRank==1&&level>=53)||(currentRank==2&&level>=62);
    case Progression::KnightLevel56And62And70:return (currentRank==1&&level>=56)||(currentRank==2&&level>=62)||(currentRank==3&&level>=70);
    case Progression::ArcherLevel35To50:return currentRank>=1&&currentRank<=4&&level>=30+5*currentRank;
    case Progression::RankOneAtLevel64: return currentRank == 1 && level >= 64;
    case Progression::RankOneAtLevel65: return currentRank == 1 && level >= 65;
    default: return false;
    }
}

bool HasSkillPrerequisite(const CharacterProfile& profile, const CSkillDefinitions& definitions,
                          const CSkillDefinitions::Definition& skill)
{
    if (!skill.prerequisiteIndex) {
        return true;
    }
    if (!definitions.Find(profile.characterClass, skill.prerequisiteIndex)) {
        return false;
    }
    const auto slot = protocol::FindPersistedSkillSlot(profile.skills, static_cast<std::uint8_t>(skill.prerequisiteIndex));
    return slot < profile.skills.size() && profile.skills[slot].level >= skill.prerequisiteRank;
}

} // namespace

bool CClientListener::QueueKnightPhysicalPassiveProperties(Connection& client, const PhysicalAttackStats& stats)
{
    const std::pair<std::uint8_t, int> updates[] = {
        {protocol::character_property::hit, stats.hit},
        {protocol::character_property::maximumPhysicalAttack, stats.maximumAttack},
        {protocol::character_property::minimumPhysicalAttack, stats.minimumAttack}
    };
    bool queued = true;
    for (const auto& update : updates) {
        const auto packet = protocol::EncodePropertyWord(update.first, static_cast<std::uint16_t>(update.second));
        queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && queued;
    }
    return queued;
}

bool CClientListener::HandleSkillProgression(Connection& client, std::uint8_t index, bool upgrade, bool automatic)
{
    auto& profile = *client.loadedCharacter;
    auto& properties = profile.properties;
    auto& skills = profile.skills;
    const auto rule = CSkillDefinitions::ProgressionFor(profile.characterClass, index, upgrade);
    if ((!automatic && properties.skillPoints <= 0) || rule == Progression::Unsupported) {
        return true;
    }
    const auto* definition = skillDefinitions_.Find(profile.characterClass, index);
    if (!definition) {
        return true;
    }

    const auto slot = protocol::FindPersistedSkillSlot(skills, index);
    const bool vitality = rule == Progression::ReinforceVitality;
    std::int32_t rank = 1;
    if (upgrade) {
        if (slot == skills.size()) {
            return true;
        }
        const auto currentRank = skills[slot].level;
        if ((rule == Progression::Resting && !(properties.specialty & 2u)) ||
            (rule != Progression::Resting && currentRank >= definition->maximumRank) ||
            !MeetsUpgradeLevel(rule, properties.level, currentRank, definition->minimumLevel)) {
            return true;
        }
        rank = currentRank + 1;
    } else {
        const bool meetsSpecialty = vitality ? properties.specialty > 3 : (properties.specialty & definition->specialtyMask) != 0;
        if (slot != skills.size() || properties.level < definition->minimumLevel || !meetsSpecialty ||
            !HasSkillPrerequisite(profile, skillDefinitions_, *definition)) {
            return true;
        }
        try {
            skills.reserve(skills.size() + 1);
        } catch (const std::bad_alloc&) {
            return false;
        }
    }

    const bool spendsPoint = CSkillDefinitions::SpendsPoint(profile.characterClass, index, properties.specialty, rank);
    const auto remaining = static_cast<std::int32_t>(static_cast<std::uint32_t>(properties.skillPoints) - spendsPoint);
    const auto wirePoints = static_cast<std::uint16_t>(remaining);
    const auto previousBlocking = LearnedBlockingContribution(profile);
    if (upgrade) {
        skills[slot].level = rank;
    } else {
        skills.push_back({index, rank});
    }
    profile.blocking += LearnedBlockingContribution(profile) - previousBlocking;
    properties.skillPoints = remaining;
    profile.RefreshModifierSources();

    bool clientQueued = true;
    if (profile.characterClass == 0 && index == knight_skill::physicalPassive) {
        clientQueued = QueueKnightPhysicalPassiveProperties(client, profile.PhysicalAttack()) && clientQueued;
    }
    if (profile.characterClass == 2 && index == archer_skill::physicalPassive) {
        clientQueued = QueueArcherPhysicalPassiveProperties(client, profile.PhysicalAttack()) && clientQueued;
    }
    if (profile.characterClass == 2 && index == archer_skill::concentration) {
        const auto hit = protocol::EncodePropertyWord(protocol::character_property::hit,
            static_cast<std::uint16_t>(profile.PhysicalAttack().hit));
        clientQueued = QueueOutput(client, hit.data(), static_cast<DWORD>(hit.size()), true) && clientQueued;
    }
    if (vitality) {
        const auto maximum = profile.MaximumHp();
        const auto health = protocol::EncodeMaximumHpNotice(properties.currentHp, maximum);
        clientQueued = QueueOutput(client, health.data(), static_cast<DWORD>(health.size()), true) && clientQueued;
        clientQueued = QueuePartyMemberHealth(client, maximum) && clientQueued;
    }
    if (spendsPoint) {
        const auto points = protocol::EncodePropertyWord(protocol::character_property::unspentSkillPoints, wirePoints);
        clientQueued = QueueOutput(client, points.data(), static_cast<DWORD>(points.size()), true) && clientQueued;
    }
    const auto skill = protocol::EncodeSkillUpdate(index, rank);
    clientQueued = QueueOutput(client, skill.data(), static_cast<DWORD>(skill.size()), true) && clientQueued;
    // Original47F7A0/47F970 commit local effects and notices before the one-way write.
    // A failed Data queue does not roll back the learned rank, points or passive.
    if (upgrade) {
        database_.UpgradeSkill(client.characterId, index, rank, wirePoints);
    } else {
        database_.LearnSkill(client.characterId, index, wirePoints);
    }
    return clientQueued;
}

} // namespace mainsvrt
