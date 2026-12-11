#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/system/Log.h"

#include <algorithm>
#include <utility>

namespace mainsvrt {
namespace {
using Error = protocol::main_to_client::guild_message::Error;
using Mode = protocol::main_to_client::guild_message::Mode;

constexpr std::uint32_t noviceGuildFlag = 0x100;
constexpr std::uint8_t minimumGuildLevel = 30;
constexpr std::size_t minimumGuildParty = 6;
constexpr std::uint8_t leaderRank = 1, acceptedRank = 7, pendingRank = 8, ordinaryMemberRank = 6;

std::uint32_t GuildCreationFee(bool novice)
{
    return novice ? 100 : 100000;
}

bool GuildCreationFunded(CharacterProfile& profile,std::uint32_t fee)
{
    const auto wallet = protocol::FindFundedWallet(profile.inventory,profile.currencyItemId,fee);
    return wallet != profile.inventory.end() && wallet->SupportsGenericItemOperations();
}
}

bool CClientListener::SendGuildTrialPacket(Connection& client,const std::vector<std::uint8_t>& packet)
{
    if (client.socket == INVALID_SOCKET || client.finishAfterWrite) return true;
    return !packet.empty() && QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
}

std::shared_ptr<CClientListener::Connection> CClientListener::FindGuildTrialMember(
    std::uint32_t trialId,std::uint32_t sessionId) const
{
    const auto found = clients_.find(sessionId);
    if (found == clients_.end() || found->second->guildTrialId != trialId || !found->second->loadedCharacter)
        return {};
    return found->second;
}

void CClientListener::CancelGuildTrial(std::uint32_t trialId,Connection* departing)
{
    const auto found = guildTrials_.find(trialId);
    if (found == guildTrials_.end()) return;
    const auto trial = std::move(found->second);
    guildTrials_.erase(found);
    // Unlink every participant before an attempted departure notice can trigger retirement.
    std::array<std::shared_ptr<Connection>,protocol::maxPartyMembers> recipients{};
    std::size_t count = 0;
    for (const auto& member : trial.members) {
        const auto participant = FindGuildTrialMember(trialId,member.sessionId);
        if (!participant) continue;
        participant->guildTrialId = 0;
        participant->loadedCharacter->guildId = 0;
        participant->loadedCharacter->guild = {};
        if (participant.get() != departing) recipients[count++] = participant;
    }
    if (!departing || !sessionsEnabled_) return;
    const auto notice = protocol::EncodeGuildLeft(departing->loadedCharacter->name);
    for (std::size_t i = 0; i < count; ++i)
        if (!SendGuildTrialPacket(*recipients[i],notice)) Retire(*recipients[i]);
}

bool CClientListener::BeginGuildTrial(Connection& client)
{
    const auto deny = [&](Error error) { return SendGuildTrialPacket(client,protocol::EncodeGuildError(error)); };
    auto& profile = *client.loadedCharacter;
    if (profile.guildId) return deny(Error::CreationAlreadyInGuild);
    if (profile.properties.level < minimumGuildLevel) return deny(Error::CreationLevel);

    const auto group = parties_.find(client.partyId);
    if (group == parties_.end()) return deny(Error::CreationPartySize);
    if (group->second.members.front() != client.worldCharacterId) return deny(Error::CreationPartyLeader);
    if (group->second.count < minimumGuildParty) return deny(Error::CreationPartySize);
    const bool novice = (config_.systemFlags & noviceGuildFlag) != 0;
    if (!GuildCreationFunded(profile,GuildCreationFee(novice))) return deny(Error::CreationFunds);

    GuildTrial trial;
    std::array<std::shared_ptr<Connection>,protocol::maxPartyMembers> participants{};
    std::vector<std::uint32_t> partyOrder;
    partyOrder.reserve(group->second.count);
    trial.members.reserve(group->second.count);
    std::int64_t contribution = 0;
    for (std::size_t i = 0; i < group->second.count; ++i) {
        auto participant = FindWorldCharacter(group->second.members[i]);
        if (!participant || !participant->loadedCharacter) return deny(Error::CreationPartySize);
        const auto& member = *participant->loadedCharacter;
        if (member.guildId) return deny(Error::CreationAlreadyInGuild);
        contribution += member.properties.contribution;
        const bool founder = participant.get() == &client;
        partyOrder.push_back(participant->characterId);
        trial.members.push_back({participant->characterId,participant->sessionId,founder ? leaderRank : pendingRank,member.name});
        participants[i] = std::move(participant);
    }
    if (contribution < (novice ? 1 : 60)) return deny(Error::CreationContribution);
    const auto guildId = client.characterId;
    if (client.guildCreationCooldownPending || !client.guildCreationName.empty() || guildRegistry_.Contains(guildId))
        return deny(Error::NoGuild);
    for (std::size_t i = 0; i < trial.titles.size(); ++i) {
        const int key = protocol::client_to_main::guild_message::firstRankTitleLanguage + static_cast<int>(i);
        const auto word = config_.language.find(key);
        if (word != config_.language.end()) trial.titles[i] = word->second;
        else log_.Add(CLog::Error,"Can't find words in LanguageMap. (index:%d)",key);
    }
    std::sort(trial.members.begin(),trial.members.end(),[](const GuildTrialMember& a,const GuildTrialMember& b) {
        return (a.playerId ^ 0x80000000u) < (b.playerId ^ 0x80000000u);
    });
    if (!guildTrials_.emplace(guildId,std::move(trial)).second) return deny(Error::NoGuild);
    for (std::size_t i = 0; i < partyOrder.size(); ++i) {
        participants[i]->guildTrialId = guildId;
        participants[i]->loadedCharacter->guildId = guildId;
    }
    client.guildCreationCooldownPending = database_.RequestGuildCreationCooldown(client.worldCharacterId,partyOrder);
    if (client.guildCreationCooldownPending) return true;
    CancelGuildTrial(guildId);
    return deny(Error::NoGuild);
}

bool CClientListener::HandleGuildTrialConsent(Connection& client,std::uint8_t consent)
{
    const auto deny = [&](Error error) { return SendGuildTrialPacket(client,protocol::EncodeGuildError(error)); };
    const auto guildId = client.guildTrialId;
    const auto found = guildTrials_.find(guildId);
    if (found == guildTrials_.end()) return deny(Error::NoGuild);
    auto& trial = found->second;
    const auto member = std::find_if(trial.members.begin(),trial.members.end(),
        [&](const GuildTrialMember& entry) { return entry.sessionId == client.sessionId; });
    if (member == trial.members.end()) return deny(Error::CreationMemberMissing);
    if (member->rank != leaderRank && member->rank != pendingRank) return deny(Error::CreationAlreadyConsented);
    if (!trial.cooldownApproved) return true;
    if (member->rank == pendingRank) member->rank = acceptedRank;
    const auto notice = protocol::EncodeGuildCreationConsent(member->name,consent);
    std::array<std::shared_ptr<Connection>,protocol::maxPartyMembers> failed{};
    std::size_t failedCount = 0;
    bool authorQueued = true;
    for (const auto& entry : trial.members) {
        const auto participant = FindGuildTrialMember(guildId,entry.sessionId);
        if (!participant || SendGuildTrialPacket(*participant,notice)) continue;
        if (participant.get() == &client) authorQueued = false;
        else failed[failedCount++] = participant;
    }
    if (!consent) CancelGuildTrial(guildId);
    else if (!failedCount && authorQueued && std::none_of(trial.members.begin(),trial.members.end(),
        [](const GuildTrialMember& entry) { return entry.rank == pendingRank; })) {
        const auto leader = std::find_if(trial.members.begin(),trial.members.end(),
            [](const GuildTrialMember& entry) { return entry.rank == leaderRank; });
        const auto participant = leader == trial.members.end() ? std::shared_ptr<Connection>{} :
            FindGuildTrialMember(guildId,leader->sessionId);
        if (!participant) {
            CancelGuildTrial(guildId);
            authorQueued = deny(Error::NoGuild);
        } else if (!SendGuildTrialPacket(*participant,protocol::EncodeGuildCreationPrompt(Mode::CreationNamePrompt))) {
            if (participant.get() == &client) authorQueued = false;
            else failed[failedCount++] = participant;
        }
    }
    for (std::size_t i = 0; i < failedCount; ++i) Retire(*failed[i]);
    return authorQueued;
}

bool CClientListener::HandleGuildTrialName(Connection& client,std::string name)
{
    const auto deny = [&](Error error) { return SendGuildTrialPacket(client,protocol::EncodeGuildError(error)); };
    const auto found = guildTrials_.find(client.guildTrialId);
    if (found == guildTrials_.end()) return deny(Error::NoGuild);
    if (client.characterId != client.guildTrialId) return deny(Error::NotLeader);
    if (!protocol::IsValidGuildCreationName(name,config_.country)) return deny(Error::CreationInvalidName);
    if (guildRegistry_.HasName(name)) return deny(Error::CreationDuplicateName);
    if (!found->second.cooldownApproved || !client.guildCreationName.empty()) return true;
    if (!database_.RequestGuildCreationName(client.worldCharacterId,name)) return deny(Error::NoGuild);
    client.guildCreationName = std::move(name);
    return true;
}

void CClientListener::OnDbGuildCreationCooldown(const protocol::GuildCreationCooldownReply& reply)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindRegisteredCharacter(reply.actorId);
    if (!owner || !owner->guildCreationCooldownPending) return;
    owner->guildCreationCooldownPending = false;
    const auto guildId = owner->guildTrialId;
    const auto found = guildTrials_.find(guildId);
    if (found == guildTrials_.end() || owner->characterId != guildId) return;
    auto& trial = found->second;
    if (reply.offenderId) {
        const auto offender = std::find_if(trial.members.begin(),trial.members.end(),
            [&](const GuildTrialMember& entry) { return entry.playerId == reply.offenderId; });
        const auto packet = offender == trial.members.end() ? protocol::EncodeGuildError(Error::NoGuild) :
            protocol::EncodeGuildInvitationDatabaseError(offender->name,reply.deadline);
        CancelGuildTrial(guildId);
        if (!SendGuildTrialPacket(*owner,packet)) Retire(*owner);
        return;
    }
    trial.cooldownApproved = true;
    const auto prompt = protocol::EncodeGuildCreationPrompt(Mode::CreationPrompt);
    std::array<std::shared_ptr<Connection>,protocol::maxPartyMembers> failed{};
    std::size_t failedCount = 0;
    for (const auto& entry : trial.members) {
        const auto participant = FindGuildTrialMember(guildId,entry.sessionId);
        if (participant && participant != owner && !SendGuildTrialPacket(*participant,prompt))
            failed[failedCount++] = participant;
    }
    if (!SendGuildTrialPacket(*owner,protocol::EncodeGuildCreationAdmitted())) failed[failedCount++] = owner;
    for (std::size_t i = 0; i < failedCount; ++i) Retire(*failed[i]);
}

void CClientListener::OnDbGuildCreationName(const protocol::GuildCreationNameReply& reply)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindRegisteredCharacter(reply.actorId);
    if (!owner || owner->guildCreationName.empty() || owner->guildCreationName != reply.name) return;
    owner->guildCreationName.clear();
    const auto guildId = owner->guildTrialId;
    const auto found = guildTrials_.find(guildId);
    if (found == guildTrials_.end() || owner->characterId != guildId) return;
    const auto deny = [&](Error error) {
        if (!SendGuildTrialPacket(*owner,protocol::EncodeGuildError(error))) Retire(*owner);
    };
    if (reply.result) {
        deny(reply.result == 2 ? Error::NoGuild : Error::CreationDuplicateName);
        return;
    }
    const auto& trial = found->second;
    if (std::any_of(trial.members.begin(),trial.members.end(),
        [](const GuildTrialMember& member) { return member.rank == pendingRank; })) {
        deny(Error::CreationConsentPending);
        return;
    }

    const bool novice = (config_.systemFlags & noviceGuildFlag) != 0;
    const auto fee = GuildCreationFee(novice);
    if (!GuildCreationFunded(*owner->loadedCharacter,fee)) {
        deny(Error::CreationFunds);
        return;
    }
    GuildSnapshot snapshot;
    snapshot.id = guildId;
    snapshot.name = reply.name;
    snapshot.titles = trial.titles;
    std::vector<GuildCreationLink> links;
    std::array<std::shared_ptr<Connection>,protocol::maxPartyMembers> participants{};
    std::size_t count = 0;
    for (const auto& entry : trial.members) {
        auto participant = FindGuildTrialMember(guildId,entry.sessionId);
        if (!participant || participant->socket == INVALID_SOCKET || participant->finishAfterWrite) {
            CancelGuildTrial(guildId);
            deny(Error::NoGuild);
            return;
        }
        const auto& profile = *participant->loadedCharacter;
        const auto rank = participant == owner ? leaderRank : ordinaryMemberRank;
        snapshot.members.push_back({entry.playerId,entry.name,static_cast<std::uint16_t>(profile.properties.contribution),rank,1,0});
        links.push_back({entry.playerId,entry.sessionId,profile.properties.level});
        participants[count++] = std::move(participant);
    }
    auto promoted = guildRegistry_.Promote(snapshot,links,novice);
    if (!promoted.promoted) {
        log_.Add(CLog::Error,"CGuild::CreateGuildName() guild insert error (gid:%d)",guildId);
        CancelGuildTrial(guildId);
        deny(Error::NoGuild);
        return;
    }

    guildTrials_.erase(found);
    for (std::size_t i = 0; i < count; ++i) {
        auto& participant = *participants[i];
        participant.guildTrialId = 0;
        participant.loadedCharacter->guildAssociated = true;
        participant.loadedCharacter->guild = std::move(promoted.presentations[i]);
    }
    const bool debitQueued = ChangeOwnedItem(*owner,owner->loadedCharacter->currencyItemId,-static_cast<std::int32_t>(fee),
        protocol::main_to_db::guild_creation::feeReason);
    const auto created = protocol::EncodeGuildCreated(snapshot.name);
    const auto info = protocol::EncodeGuildInfo(promoted.info);
    const auto status = protocol::EncodeGuildStatus(promoted.info);
    std::array<bool,protocol::maxPartyMembers> queued{};
    for (std::size_t i = 0; i < count; ++i) {
        auto& participant = *participants[i];
        const bool createdQueued = SendGuildTrialPacket(participant,created);
        const bool infoQueued = SendGuildTrialPacket(participant,info);
        const bool statusQueued = SendGuildTrialPacket(participant,status);
        queued[i] = createdQueued && infoQueued && statusQueued && (&participant != owner.get() || debitQueued);
    }
    database_.PersistGuildCreation(guildId,snapshot.name);
    for (const auto& entry : snapshot.members) {
        if (entry.rank != leaderRank) database_.PersistGuildMember(guildId,entry.playerId);
    }
    for (std::size_t i = 0; i < count; ++i) {
        if (!queued[i]) Retire(*participants[i]);
    }
}

} // namespace mainsvrt

