#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/world/CharacterExperience.h"
#include "mainsvrt/world/CharacterPoints.h"
#include "mainsvrt/world/CocoonForm.h"
#include "mainsvrt/world/PartyExperience.h"

#include <map>

namespace mainsvrt {

std::int32_t CClientListener::AwardPartyMonsterExperience(Party& party, const Monster& monster, int baseExperience,
    std::uint32_t contribution, bool doubleFromEvent, Connection* attacker, bool& attackerQueued)
{
    std::array<PartyExperienceMember, protocol::maxPartyMembers> inputs{};
    std::array<std::shared_ptr<Connection>, protocol::maxPartyMembers> members{};
    const auto count = party.count;
    const auto maximumLevel = party.maximumLevel;
    const auto raw = MonsterExperienceShare(baseExperience, contribution, monster.totalDamage);
    const auto adjusted = AdjustPartyMonsterExperience(raw, monster.level, maximumLevel);
    for (std::size_t i = 0; i < count; ++i) {
        members[i] = FindWorldCharacter(party.members[i]);
        if (!members[i]) continue;
        const auto& profile = *members[i]->loadedCharacter;
        const auto& position = profile.properties;
        inputs[i] = {position.level,
            profile.CanAttack() && IsInPartyMonsterRange(position.x, position.y, monster.x, monster.y), 0};
    }
    const auto result = DistributePartyExperience(adjusted, maximumLevel, inputs.data(), count, doubleFromEvent);
    // CParty snapshots a CPlayer-pointer map before any property25 grant can promote or retire a member.
    std::map<const CharacterProfile*, std::pair<std::shared_ptr<Connection>, std::int32_t>> recipients;
    for (std::size_t i = 0; i < count; ++i) {
        if (members[i] && result.shares[i]) {
            recipients.emplace(members[i]->loadedCharacter.get(), std::make_pair(members[i], result.shares[i]));
        }
    }
    for (const auto& recipient : recipients) {
        auto& member = *recipient.second.first;
        // 44E363 reads bonuses only after taking this recipient from the pre-bonus share map.
        std::uint32_t percent = (config_.eventFlags & protocol::event_flag::doubleExperience) ? 100u : 0u;
        const auto magic = member.loadedCharacter->extendedMagicState;
        if (magic & 0x38000000000ULL) percent += 10;
        if (magic & 3u) percent += 30;
        const auto share = recipient.second.second;
        const std::uint32_t product = static_cast<std::uint32_t>(share) * percent;
        const auto signedProduct = static_cast<std::int64_t>(product) -
            ((product & 0x80000000u) ? (std::int64_t{1} << 32) : 0);
        const auto granted = AddCharacterPoints(share, static_cast<std::int32_t>(signedProduct / 100));
        const auto award = static_cast<std::uint64_t>(static_cast<std::int64_t>(granted));
        if (!GrantExperience(member, award)) {
            if (&member == attacker) attackerQueued = false;
            else Retire(member);
        }
    }
    return result.total;
}

bool CClientListener::VisitPartyCocoonGrowth(std::uint64_t partyId, const Monster& monster, Connection* attacker)
{
    const auto entry = parties_.find(partyId);
    if (entry == parties_.end() || MonsterLevelCategory(monster.level, entry->second.maximumLevel) < 3) return true;
    std::array<std::shared_ptr<Connection>, protocol::maxPartyMembers> recipients{};
    std::size_t count = 0;
    const auto& party = entry->second;
    for (std::size_t index = 0; index < party.count; ++index) {
        auto member = FindWorldCharacter(party.members[index]);
        if (!member || member->finishAfterWrite || !member->loadedCharacter->CanAttack()) continue;
        const auto& position = member->loadedCharacter->properties;
        if (IsInPartyMonsterRange(position.x, position.y, monster.x, monster.y))
            recipients[count++] = std::move(member);
    }

    bool queued = true;
    // The original snapshots roster order by pushing each retained member onto a list.
    while (count) {
        auto& member = *recipients[--count];
        if (!member.loadedCharacter || member.loadedCharacter->deleting) continue;
        if (!VisitCocoonGrowth(member, CocoonGrowthSource::MonsterDefeat)) {
            if (&member == attacker) queued = false;
            else Retire(member);
        }
    }
    return queued;
}

} // namespace mainsvrt
