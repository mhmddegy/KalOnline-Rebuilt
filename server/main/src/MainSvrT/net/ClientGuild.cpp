#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/CharacterExperience.h"

#include <ctime>
#include <new>
#include <utility>

namespace mainsvrt {
namespace {

using AllianceStatus=GuildAllianceStatus;
using GuildError=protocol::main_to_client::guild_message::Error;

GuildError AllianceError(AllianceStatus status)
{
    switch (status) {
    case AllianceStatus::NotLeader: return GuildError::NotLeader;
    case AllianceStatus::GuildLevel: return GuildError::AllianceGuildLevel;
    case AllianceStatus::FounderOnly: return GuildError::AllianceFounder;
    case AllianceStatus::Duration: return GuildError::AllianceDuration;
    case AllianceStatus::TargetMissing: return GuildError::AllianceTargetMissing;
    case AllianceStatus::TargetAllied: return GuildError::AllianceTargetAllied;
    case AllianceStatus::Capacity: return GuildError::AllianceCapacity;
    default: return GuildError::NoGuild;
    }
}

} // namespace

bool CClientListener::InstallCastleGuild(const GuildSnapshot& snapshot)
{
    if (snapshot.allianceId) return false;
    CharacterProfile profile;
    profile.guildTrailer.id = snapshot.id;
    profile.guildTrailer.hasSnapshot = true;
    profile.guildTrailer.snapshot = snapshot;
    return InstallLoadedGuild(profile);
}

bool CClientListener::InstallLoadedGuild(const CharacterProfile& profile)
{
    const auto& trailer = profile.guildTrailer;
    if (!trailer.hasSnapshot || guildRegistry_.Contains(trailer.id)) return true;
    //4114A0 resolves these defaults before411C80 overwrites all six titles.
    // Keep the lookup/log effects even though a complete wire snapshot follows.
    auto snapshot = trailer.snapshot;
    snapshot.titles = {};
    for (int index = 0; index != 6; ++index) {
        const auto word = config_.language.find(912 + index);
        if (word == config_.language.end())
            log_.Add(CLog::Error, "Can't find words in LanguageMap. (index:%d)", 912 + index);
        else snapshot.titles[index] = word->second;
    }
    snapshot.titles = trailer.snapshot.titles;
    const auto result = guildRegistry_.Install(snapshot, (config_.systemFlags & 0x100u) != 0,
        GuildLoadSource::Character,static_cast<std::int32_t>(std::time(nullptr)));
    if (result.expiredAllianceId) database_.DeleteGuildAlliance(result.expiredAllianceId);
    for (const auto playerId : result.duplicateMemberIds) {
        log_.Add(CLog::Error, "CGuild::Load() member insert error (gid:%d, pid:%d,count:%d)",
                 trailer.id, playerId, static_cast<int>(trailer.snapshot.members.size()));
    }
    return result.status == GuildInstallStatus::Installed || result.status == GuildInstallStatus::AlreadyCached;
}

bool CClientListener::AssociateLoadedGuild(Connection& client)
{
    auto& profile = *client.loadedCharacter;
    if (!profile.guildId) return true;
    const auto association = guildRegistry_.Associate(profile.guildId, client.characterId,
                                                       client.sessionId, profile.properties.level);
    if (association.status == GuildAssociationStatus::MissingGuild ||
        association.status == GuildAssociationStatus::MissingMember) {
        log_.Add(CLog::Error, association.status == GuildAssociationStatus::MissingGuild
                 ? "CGuild::Login() guild key error (gid:%d,pid:%d)"
                 : "CGuild::Login() guild member error (gid:%d,pid:%d)", profile.guildId, client.characterId);
        profile.guildId = 0;
        profile.guild = {};
        return true;
    }
    // Simultaneous sessions for the same member need their own Original probe;
    // do not overwrite an existing session or manufacture a guild result code.
    if (association.status != GuildAssociationStatus::Associated) return false;
    profile.guildAssociated = true;
    profile.guild = association.presentation;
    const auto send = [&](const protocol::GuildPacket& packet) {
        return !packet.empty() && QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    };
    if (!send(protocol::EncodeGuildInfo(association.info)) || !send(protocol::EncodeGuildStatus(association.info))) return false;
    if (const auto* alliance=guildRegistry_.GetAlliance(profile.guildId)) {
        if (!send(protocol::EncodeGuildAlliance(*alliance))) return false;
    }
    if (association.connectTell) {
        const auto joined = protocol::EncodeGuildJoined(profile.name, profile.properties.level);
        for (const auto sessionId : association.joinRecipients) {
            const auto recipient = clients_.find(sessionId);
            if (recipient == clients_.end()) continue;
            const auto owner = recipient->second;
            if (owner->socket != INVALID_SOCKET &&
                !QueueOutput(*owner, joined.data(), static_cast<DWORD>(joined.size()), true)) Retire(*owner);
        }
    }
    return association.info.todayMessage.empty() || send(protocol::EncodeGuildTodayMessage(association.info.todayMessage));
}

void CClientListener::LeaveLoadedGuild(Connection& client)
{
    if (client.guildTrialId) {
        CancelGuildTrial(client.guildTrialId,&client);
        return;
    }
    if (!client.loadedCharacter || !client.loadedCharacter->guildAssociated) return;
    auto& profile = *client.loadedCharacter;
    const auto departure = guildRegistry_.Leave(profile.guildId, client.characterId, client.sessionId, tickSource_());
    profile.guildAssociated = false;
    profile.guild = {};
    if (!departure.left || !departure.connectTell) return;
    const auto packet = protocol::EncodeGuildLeft(departure.name);
    for (const auto sessionId : departure.recipients) {
        const auto recipient = clients_.find(sessionId);
        if (recipient == clients_.end()) continue;
        const auto owner = recipient->second;
        if (owner->socket != INVALID_SOCKET &&
            !QueueOutput(*owner, packet.data(), static_cast<DWORD>(packet.size()), true)) Retire(*owner);
    }
    //4117E0's strict expiry runs at the shared calendar's logical minute boundary.
    // The long natural-expiry Original observation remains a separate audit case.
}

bool CClientListener::HandleGuildAllianceProposal(Connection& client,const protocol::GuildAllianceCommand& command)
{
    const auto& profile=*client.loadedCharacter;
    if (!profile.guildAssociated) return true;
    const auto offer=guildRegistry_.ProposeAlliance(profile.guildId,client.characterId,client.sessionId,command.guildName,
        command.period,static_cast<std::int32_t>(std::time(nullptr)),(config_.systemFlags & 0x100u)!=0);
    if (offer.status==AllianceStatus::Quiet) return true;
    const auto sendError=[&](GuildError code) {
        const auto packet=protocol::EncodeGuildError(code);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    if (offer.status!=AllianceStatus::Offered) return sendError(AllianceError(offer.status));
    const auto found=clients_.find(offer.targetSession);
    if (found==clients_.end() || found->second->finishAfterWrite) return sendError(GuildError::AllianceTargetMissing);
    const auto target=found->second;
    const auto invitation=protocol::EncodeGuildAllianceOffer(client.characterId,offer.issuerName,offer.expiration);
    if (invitation.empty() || !QueueOutput(*target,invitation.data(),static_cast<DWORD>(invitation.size()),true))
        Retire(*target);
    const auto acknowledgment=protocol::EncodeGuildAllianceAcknowledgment(offer.targetName);
    return !acknowledgment.empty() && QueueOutput(client,acknowledgment.data(),static_cast<DWORD>(acknowledgment.size()),true);
}

bool CClientListener::HandleGuildAllianceAnswer(Connection& client,std::uint8_t row,const std::uint8_t* data,std::size_t size)
{
    protocol::GuildAllianceAnswer answer;
    const auto& profile=*client.loadedCharacter;
    if (!profile.guildAssociated || !protocol::DecodeGuildAllianceAnswer(row,data,size,answer)) return true;
    const auto result=guildRegistry_.AnswerAlliance(profile.guildId,client.characterId,client.sessionId,answer.issuerId,
        answer.expiration,answer.accepted,static_cast<std::int32_t>(std::time(nullptr)),(config_.systemFlags & 0x100u)!=0);
    if (result.status==AllianceStatus::Quiet) return true;
    bool answered=true;
    const auto send=[&](std::uint32_t session,const protocol::GuildPacket& packet) {
        const auto found=clients_.find(session);
        if (found==clients_.end() || found->second->finishAfterWrite) return;
        const auto recipient=found->second;
        const bool queued=!packet.empty() && QueueOutput(*recipient,packet.data(),static_cast<DWORD>(packet.size()),true);
        if (recipient.get()==&client) answered=queued && answered;
        else if (!queued) Retire(*recipient);
    };
    if (result.status==AllianceStatus::Declined) {
        const auto packet=protocol::EncodeGuildAllianceDeclined(result.member.guildName);
        send(result.issuerSession,packet);
        send(client.sessionId,packet);
        return answered;
    }
    if (result.status!=AllianceStatus::Joined) {
        send(client.sessionId,protocol::EncodeGuildError(AllianceError(result.status)));
        return answered;
    }

    const auto* alliance=guildRegistry_.GetAlliance(result.member.guildId);
    if (!alliance) return false;
    if (result.founded) {
        database_.CreateGuildAlliance(result.issuer.guildId,result.expiration);
        const auto packet=protocol::EncodeGuildAlliance({alliance->expiration,{result.issuer}});
        for (const auto recipient:result.foundingRecipients) send(recipient,packet);
    }
    database_.JoinGuildAlliance(result.issuer.guildId,result.member.guildId,result.slot);
    const auto roster=protocol::EncodeGuildAlliance(*alliance);
    for (const auto recipient:result.memberRecipients) send(recipient,roster);
    const auto joined=protocol::EncodeGuildAllianceJoined(result.issuer.guildName,result.member,result.expiration);
    for (const auto recipient:result.allianceRecipients) send(recipient,joined);
    return answered;
}

bool CClientListener::HandleGuildRequest(Connection& client, std::uint8_t row,
                                         const std::uint8_t* data, std::size_t size)
{
    if (!size || !client.loadedCharacter) return true;
    const auto decodedMode=CClientHandshake::DecodeByte(row,*data);
    using Creation = protocol::client_to_main::guild_message::MutationMode;
    if (decodedMode == static_cast<std::uint8_t>(Creation::BeginCreation)) return BeginGuildTrial(client);
    if (decodedMode == static_cast<std::uint8_t>(Creation::CreationConsent))
        return size < 2 || HandleGuildTrialConsent(client,CClientHandshake::DecodeByte(row,data[1]));
    if (decodedMode == static_cast<std::uint8_t>(Creation::CreationName))
        return HandleGuildTrialName(client,protocol::DecodeGuildCreationName(row,data+1,size-1));
    if(decodedMode==static_cast<std::uint8_t>(protocol::client_to_main::guild_message::MutationMode::Secession))
        return HandleGuildSecession(client);
    if(decodedMode==static_cast<std::uint8_t>(protocol::client_to_main::guild_message::MutationMode::TodayMessage))
        return HandleGuildTodayMessage(client,row,data+1,size-1);
    if (decodedMode == static_cast<std::uint8_t>(protocol::client_to_main::guild_message::MutationMode::Experience))
        return size < 2 || HandleGuildExperience(client,CClientHandshake::DecodeByte(row,data[1]));
    if(decodedMode==static_cast<std::uint8_t>(protocol::client_to_main::guild_message::MutationMode::InvitationAnswer))
        return HandleGuildInvitationAnswer(client,row,data+1,size-1);
    if (decodedMode == static_cast<std::uint8_t>(protocol::client_to_main::guild_message::MutationMode::Dissolution))
        return HandleGuildDissolution(client,true);
    if (decodedMode == static_cast<std::uint8_t>(protocol::client_to_main::guild_message::MutationMode::AllianceAnswer))
        return HandleGuildAllianceAnswer(client,row,data+1,size-1);
    if (decodedMode == static_cast<std::uint8_t>(protocol::client_to_main::guild_message::MutationMode::RankPermissions)) {
        std::array<std::int32_t,5> permissions{};
        if (!protocol::DecodeGuildRankPermissions(row, data + 1, size - 1, permissions)) return true;
        const auto& profile = *client.loadedCharacter;
        const auto result = profile.guildAssociated
            ? guildRegistry_.UpdateRankPermissions(profile.guildId, client.characterId, client.sessionId, permissions)
            : GuildPermissionResult::NoGuild;
        if (result == GuildPermissionResult::Allowed) {
            database_.PersistGuildRankPermissions(profile.guildId, permissions);
            const auto packet = protocol::EncodeGuildRankPermissionsChanged();
            return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
        }
        using Error = protocol::main_to_client::guild_message::Error;
        const auto packet = protocol::EncodeGuildError(result == GuildPermissionResult::NotLeader ? Error::NotLeader : Error::NoGuild);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    const auto mode = static_cast<protocol::client_to_main::guild_message::ReadMode>(decodedMode);
    if (mode != protocol::client_to_main::guild_message::ReadMode::Permissions &&
        mode != protocol::client_to_main::guild_message::ReadMode::Status) return true; // Other guild producers unresolved.
    auto& profile = *client.loadedCharacter;
    protocol::GuildPacket packet;
    if (!profile.guildAssociated) packet = protocol::EncodeGuildError(protocol::main_to_client::guild_message::Error::NoGuild);
    else if (mode == protocol::client_to_main::guild_message::ReadMode::Permissions) {
        std::array<std::int32_t, 5> permissions{};
        const auto result = guildRegistry_.ReadPermissions(profile.guildId, client.characterId, permissions);
        packet = result == GuildPermissionResult::Allowed ? protocol::EncodeGuildPermissions(permissions)
            : protocol::EncodeGuildError(result == GuildPermissionResult::NotLeader
                ? protocol::main_to_client::guild_message::Error::NotLeader
                : protocol::main_to_client::guild_message::Error::NoGuild);
    } else {
        GuildInfo info;
        packet = guildRegistry_.GetInfo(profile.guildId, info) ? protocol::EncodeGuildStatus(info)
            : protocol::EncodeGuildError(protocol::main_to_client::guild_message::Error::NoGuild);
    }
    return !packet.empty() && QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::HandleGuildConnectTell(Connection& client,bool enabled)
{
    const auto& character=*client.loadedCharacter;
    if (!character.guildAssociated) return true;
    const auto setting=guildRegistry_.SetConnectTell(character.guildId,client.characterId,client.sessionId,enabled);
    using Status=GuildConnectTellStatus;
    if (setting.status==Status::MissingGuild) return true;
    if (setting.status==Status::MissingMember) {
        log_.Add(CLog::Error,"CGuild::SetConnectTell() member find error (gid:%d,pid:%d)",
                 character.guildId,client.characterId);
        const auto error=protocol::EncodeGuildError(protocol::main_to_client::guild_message::Error::NoGuild);
        return QueueOutput(client,error.data(),static_cast<DWORD>(error.size()),true);
    }

    if (setting.status==Status::Changed) {
        const auto notice=enabled?protocol::EncodeGuildJoined(character.name,character.properties.level):
                                  protocol::EncodeGuildLeft(character.name);
        for (const auto recipient:setting.recipients) {
            const auto found=clients_.find(recipient);
            if (found==clients_.end()) continue;
            const auto owner=found->second;
            if (owner->socket!=INVALID_SOCKET && !owner->finishAfterWrite &&
                !QueueOutput(*owner,notice.data(),static_cast<DWORD>(notice.size()),true)) Retire(*owner);
        }
    }
    const auto reply=protocol::EncodeGuildConnectTellResult(setting.status==Status::Changed);
    return QueueOutput(client,reply.data(),static_cast<DWORD>(reply.size()),true);
}

bool CClientListener::HandleGuildTodayMessageRead(Connection& client)
{
    const auto& character=*client.loadedCharacter;
    if (!character.guildAssociated) return true;
    const auto* message=guildRegistry_.FindTodayMessage(character.guildId);
    if (!message) return true;
    const auto packet=protocol::EncodeGuildTodayMessage(*message);
    return !packet.empty() && QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
}

bool CClientListener::HandleGuildTodayMessage(Connection& client, std::uint8_t row,
    const std::uint8_t* data, std::size_t size)
{
    using Error = protocol::main_to_client::guild_message::Error;
    using Status = GuildTodayMessageStatus;
    const auto sendError = [&](Error error) {
        const auto packet = protocol::EncodeGuildError(error);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    };
    try {
        std::string message;
        if (!protocol::DecodeGuildTodayMessage(row, data, size, message)) return true;
        const auto character = client.loadedCharacter;
        if (!character->guildAssociated) return sendError(Error::NoGuild);
        const auto guildId = character->guildId;
        const bool validText = protocol::IsValidGuildTodayMessage(message, config_.country);
        const auto packet = validText ? protocol::EncodeGuildTodayMessage(message) : protocol::GuildPacket{};
        const auto change = guildRegistry_.UpdateTodayMessage(guildId, client.characterId, client.sessionId,
            message, validText);
        switch (change.status) {
        case Status::MissingMember:
            log_.Add(CLog::Error, "CGuild::TitelChange() member find error (gid:%d,pid:%d)", guildId, client.characterId);
            return sendError(Error::NoGuild);
        case Status::MissingGuild:
            return sendError(Error::NoGuild);
        case Status::NotPermitted:
            return sendError(Error::NotLeader);
        case Status::InvalidText:
            return sendError(Error::InvalidTodayMessage);
        case Status::Changed:
            break;
        }

        bool authorQueued = true;
        for (const auto sessionId : change.recipients) {
            const auto found = clients_.find(sessionId);
            if (found == clients_.end()) continue;
            const auto owner = found->second;
            if (owner->socket == INVALID_SOCKET || owner->finishAfterWrite) continue;
            if (!QueueOutput(*owner, packet.data(), static_cast<DWORD>(packet.size()), true)) {
                if (owner.get() == &client) authorQueued = false;
                else Retire(*owner);
            }
        }
        database_.PersistGuildTodayMessage(guildId, message);
        return authorQueued;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

bool CClientListener::HandleGuildExperience(Connection& client, std::uint8_t selector)
{
    namespace messages = protocol::main_to_client::guild_message;
    using Status = GuildExperienceStatus;
    const auto sendError = [&](messages::Error code) {
        const auto packet = protocol::EncodeGuildError(code);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    auto& profile = *client.loadedCharacter;
    if (!profile.guildAssociated) return sendError(messages::Error::NoGuild);
    const auto threshold = ExperienceForNextLevel(profile.properties.level);
    const bool tenth = selector == protocol::client_to_main::guild_message::contributeThresholdTenth;
    const auto result = guildRegistry_.ContributeExperience(profile.guildId,profile.properties.experience,
        threshold,tenth,(config_.systemFlags & 0x100u) != 0);
    switch (result.status) {
    case Status::MissingGuild: return sendError(messages::Error::NoGuild);
    case Status::NoExperience: return sendError(messages::Error::NoExperience);
    case Status::InvalidAmount:
        // The three format fields consume the selector and the low and high threshold DWORDs.
        log_.Add(CLog::Error,"CGuild::SetExpADD() exp cal error (exppercent:%d,nextlevelexp:%d,exp:%d)",
            static_cast<int>(selector),static_cast<int>(threshold),static_cast<int>(threshold >> 32));
        return sendError(messages::Error::NoGuild);
    case Status::GuildFull: return sendError(messages::Error::GuildExperienceFull);
    case Status::Added: break;
    }

    bool donorQueued = true;
    for (const auto& update : result.levelUpdates) {
        const auto found = clients_.find(update.sessionId);
        if (found == clients_.end() || !found->second->loadedCharacter) continue;
        const auto owner = found->second;
        auto& affected = *owner->loadedCharacter;
        affected.guild.level = update.level;
        affected.guild.showNames = update.showNames;
        if (!update.sightChanged || owner->phase != Connection::Phase::WorldEntered) continue;
        auto projection = affected.guild;
        if (!projection.showNames || projection.level < 3) projection.metadata = 0;
        const auto packet = protocol::EncodeGuildPresentation(owner->worldCharacterId,projection,
            messages::PresentationChange::LevelChanged);
        if (!BroadcastPlayerSightPacket(*owner,packet.data(),static_cast<DWORD>(packet.size()),
            affected.properties.x,affected.properties.y)) {
            if (owner.get() == &client) donorQueued = false;
            else Retire(*owner);
        }
    }
    database_.PersistGuildExperience(profile.guildId,client.characterId,result.amount);
    auto& balance = profile.properties.experience;
    const auto loss = ConsumeExperience(balance,result.amount);
    const auto experience = protocol::EncodeExperienceNotice(balance,std::uint64_t{0} - loss);
    const bool experienceQueued = QueueOutput(client,experience.data(),static_cast<DWORD>(experience.size()),true);
    const auto acknowledgment = protocol::EncodeGuildExperienceContributed(result.amount);
    return QueueOutput(client,acknowledgment.data(),static_cast<DWORD>(acknowledgment.size()),true) &&
        experienceQueued && donorQueued;
}

bool CClientListener::QueueCurrentGuildSight(Connection& owner)
{
    if (owner.phase != Connection::Phase::WorldEntered) return true;
    const auto& profile = *owner.loadedCharacter;
    auto projection = profile.guild;
    if (!projection.showNames || projection.level < 3) projection.metadata = 0;
    const auto packet = protocol::EncodeGuildPresentation(owner.worldCharacterId,projection,
        protocol::main_to_client::guild_message::PresentationChange::LevelChanged);
    return BroadcastPlayerSightPacket(owner,packet.data(),static_cast<DWORD>(packet.size()),
        profile.properties.x,profile.properties.y);
}

bool CClientListener::QueueClearedGuildSight(Connection& owner)
{
    if (owner.phase != Connection::Phase::WorldEntered) return true;
    const auto& profile = *owner.loadedCharacter;
    const auto clear = protocol::EncodeGuildPresentation(owner.worldCharacterId,profile.guild,
        protocol::main_to_client::guild_message::PresentationChange::Cleared);
    return BroadcastPlayerSightPacket(owner,clear.data(),static_cast<DWORD>(clear.size()),
        profile.properties.x,profile.properties.y);
}

bool CClientListener::ApplyGuildLevelChanges(Connection& actor,const std::vector<GuildLevelUpdate>& updates)
{
    bool actorQueued = true;
    for (const auto& update : updates) {
        const auto found = clients_.find(update.sessionId);
        if (found == clients_.end() || !found->second->loadedCharacter) continue;
        const auto owner = found->second;
        auto& presentation = owner->loadedCharacter->guild;
        presentation.level = update.level;
        presentation.showNames = update.level >= 2 && update.level <= 4 && presentation.memberRank < 6;
        if (update.sightChanged && !QueueCurrentGuildSight(*owner)) {
            if (owner.get() == &actor) actorQueued = false;
            else Retire(*owner);
        }
    }
    return actorQueued;
}

bool CClientListener::HandleGuildRemovalCommand(Connection& client,const std::string& targetName)
{
    namespace messages = protocol::main_to_client::guild_message;
    using Status = GuildRemovalStatus;
    if (!client.loadedCharacter || !client.loadedCharacter->guildAssociated) return true;
    const auto guildId = client.loadedCharacter->guildId;
    const auto sendError = [&](messages::Error code) {
        const auto packet = protocol::EncodeGuildError(code);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    const auto result = guildRegistry_.Remove(guildId,client.characterId,client.sessionId,targetName,
        (config_.systemFlags & 0x100u) != 0);
    switch (result.status) {
    case Status::MissingGuild: return true;
    case Status::MissingMember:
        log_.Add(CLog::Error,"CGuild::Banish() member find error (gid:%d,pid:%d)",guildId,client.characterId);
        return sendError(messages::Error::NoGuild);
    case Status::NotPermitted: return sendError(messages::Error::NotLeader);
    case Status::MissingTarget: return sendError(messages::Error::MemberNameMissing);
    case Status::LeaderProtected: return sendError(messages::Error::RemovalLeaderProtected);
    case Status::Removed: break;
    }
    bool authorQueued = true;
    // The 414173 member broadcast includes the target before presentation clears.
    const auto notice = protocol::EncodeGuildMemberRemoved(targetName);
    for (const auto sessionId : result.recipients) {
        const auto found = clients_.find(sessionId);
        if (found == clients_.end()) continue;
        const auto owner = found->second;
        if (owner->socket == INVALID_SOCKET || owner->finishAfterWrite) continue;
        if (!QueueOutput(*owner,notice.data(),static_cast<DWORD>(notice.size()),true)) {
            if (owner.get() == &client) authorQueued = false;
            else Retire(*owner);
        }
    }
    const auto target = clients_.find(result.targetSession);
    if (target != clients_.end() && target->second->loadedCharacter) {
        const auto owner = target->second;
        auto& profile = *owner->loadedCharacter;
        profile.guildAssociated = false;
        profile.guildId = 0;
        profile.guild = {};
        if (!QueueClearedGuildSight(*owner)) {
            if (owner.get() == &client) authorQueued = false;
            else Retire(*owner);
        }
    }
    if (result.lastLinked) log_.Add(CLog::Error,"CGuild::Banish() player reference error");
    const auto deadline = static_cast<std::uint32_t>(std::time(nullptr)) + 259200u;
    database_.PersistGuildSecession(result.targetId,deadline);
    const bool levelQueued = ApplyGuildLevelChanges(client,result.levelUpdates);
    const auto completed = protocol::EncodeGuildRemovalResult();
    return QueueOutput(client,completed.data(),static_cast<DWORD>(completed.size()),true) && authorQueued && levelQueued;
}

bool CClientListener::HandleGuildDissolution(Connection& client,bool menuRequest)
{
    using Error = protocol::main_to_client::guild_message::Error;
    using Status = GuildDissolutionStatus;
    const auto sendError = [&](Error code) {
        const auto packet = protocol::EncodeGuildError(code);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    if (!client.loadedCharacter || !client.loadedCharacter->guildAssociated)
        return !menuRequest || sendError(Error::NoGuild);
    const auto guildId = client.loadedCharacter->guildId;
    const auto result = guildRegistry_.Dissolve(guildId,client.characterId,client.sessionId,
        database_.IsCastleGuild(guildId),tickSource_());
    switch (result.status) {
    case Status::MissingGuild: return !menuRequest || sendError(Error::NoGuild);
    case Status::MissingMember:
        log_.Add(CLog::Error,"CGuild::Dissolution() member find error (gid:%d,pid:%d)",guildId,client.characterId);
        return sendError(Error::NoGuild);
    case Status::NotLeader: return sendError(Error::NotLeader);
    case Status::CastleRestricted: return sendError(Error::DissolutionCastleRestricted);
    case Status::Dissolved: break;
    }

    const auto deadline = static_cast<std::uint32_t>(std::time(nullptr)) + 259200u;
    const auto notice = protocol::EncodeGuildDissolutionEvent(false);
    bool authorQueued = true;
    for (const auto sessionId : result.recipients) {
        const auto found = clients_.find(sessionId);
        if (found == clients_.end() || !found->second->loadedCharacter) continue;
        const auto owner = found->second;
        auto& profile = *owner->loadedCharacter;
        profile.guildAssociated = false;
        profile.guildId = 0;
        profile.guild = {};
        if (owner->socket == INVALID_SOCKET || owner->finishAfterWrite) continue;
        const bool noticeQueued = QueueOutput(*owner,notice.data(),static_cast<DWORD>(notice.size()),true);
        const bool sightQueued = QueueClearedGuildSight(*owner);
        if (!noticeQueued || !sightQueued) {
            if (owner.get() == &client) authorQueued = false;
            else Retire(*owner);
        }
    }
    database_.PersistGuildDissolution(client.characterId,deadline);
    const auto completed = protocol::EncodeGuildDissolutionEvent(true);
    return QueueOutput(client,completed.data(),static_cast<DWORD>(completed.size()),true) && authorQueued;
}

bool CClientListener::HandleGuildAppointmentCommand(Connection& client, const protocol::GuildAppointmentCommand& command)
{
    namespace messages = protocol::main_to_client::guild_message;
    using Status = GuildAppointmentStatus;
    const auto sendError = [&](messages::Error code) {
        const auto packet = protocol::EncodeGuildError(code);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    const auto character = client.loadedCharacter;
    if (!character || !character->guildAssociated) return true;
    const auto guildId = character->guildId;
    constexpr auto firstLanguage = protocol::client_to_main::guild_message::firstRankTitleLanguage;
    std::array<const std::string*,6> defaults{};
    for (std::size_t index = 0; index != defaults.size(); ++index) {
        const auto word = config_.language.find(firstLanguage + static_cast<int>(index));
        if (word != config_.language.end()) defaults[index] = &word->second;
    }
    auto result = guildRegistry_.Appoint(guildId,client.characterId,client.sessionId,command.targetName,command.selector,
        defaults,static_cast<std::uint32_t>(std::time(nullptr)),(config_.systemFlags & 0x100u) != 0);
    for (std::size_t index = 0; index != defaults.size(); ++index) {
        if (result.missingLanguageMask & (1u << index))
            log_.Add(CLog::Error,"Can't find words in LanguageMap. (index:%d)",firstLanguage + static_cast<int>(index));
    }
    switch (result.status) {
    case Status::MissingGuild: return true;
    case Status::MissingMember:
        log_.Add(CLog::Error,"CGuild::Appointment() member find error (gid:%d,pid:%d)",guildId,client.characterId);
        return sendError(messages::Error::NoGuild);
    case Status::NotPermitted: return sendError(messages::Error::NotLeader);
    case Status::MissingTarget: return sendError(messages::Error::MemberNameMissing);
    case Status::LeaderProtected: return sendError(messages::Error::AppointmentLeaderProtected);
    case Status::Reserved: {
        const auto packet = protocol::EncodeGuildAppointmentReservation(result.date);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    case Status::UnknownRank: return sendError(messages::Error::UnknownRank);
    case Status::UnchangedRank: return sendError(messages::Error::AppointmentUnchangedRank);
    case Status::RegularCapacity: return sendError(messages::Error::AppointmentRegularCapacity);
    case Status::RoleCapacity: return sendError(messages::Error::AppointmentRoleCapacity);
    case Status::Changed: break;
    }

    // The level sight walk at 4167E0 precedes the rank/title mutation at 414742.
    bool authorQueued = ApplyGuildLevelChanges(client,result.levelUpdates);
    const auto target = clients_.find(result.targetSession);
    if (target != clients_.end() && target->second->loadedCharacter) {
        const auto owner = target->second;
        auto& presentation = owner->loadedCharacter->guild;
        presentation.memberRank = result.rank;
        presentation.title = std::move(result.title);
        presentation.showNames = result.rank < 6;
        if (!QueueCurrentGuildSight(*owner)) {
            if (owner.get() == &client) authorQueued = false;
            else Retire(*owner);
        }
    }
    database_.PersistGuildAppointment(result.targetId,result.rank,result.date);
    const auto notice = protocol::EncodeGuildAppointmentNotice(result.targetName,result.rank);
    for (const auto sessionId : result.recipients) {
        const auto found = clients_.find(sessionId);
        if (found == clients_.end()) continue;
        const auto owner = found->second;
        if (owner->socket == INVALID_SOCKET || owner->finishAfterWrite) continue;
        if (!QueueOutput(*owner,notice.data(),static_cast<DWORD>(notice.size()),true)) {
            if (owner.get() == &client) authorQueued = false;
            else Retire(*owner);
        }
    }
    return authorQueued;
}

bool CClientListener::HandleGuildTitleChangeCommand(Connection& client, const protocol::GuildTitleCommand& command)
{
    namespace messages = protocol::main_to_client::guild_message;
    using Status = GuildTitleChangeStatus;
    const auto sendError = [&](messages::Error code) {
        const auto packet = protocol::EncodeGuildError(code);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    if (!protocol::IsValidGuildTitle(command.title,config_.country)) return sendError(messages::Error::InvalidTitle);
    const auto character = client.loadedCharacter;
    if (!character || !character->guildAssociated) return true;
    const auto guildId = character->guildId;
    const auto firstLanguage = protocol::client_to_main::guild_message::firstRankTitleLanguage;
    std::array<const std::string*,6> defaults{};
    for (std::size_t index = 0; index != defaults.size(); ++index) {
        const auto word = config_.language.find(firstLanguage + static_cast<int>(index));
        if (word != config_.language.end()) defaults[index] = &word->second;
    }
    const auto result = guildRegistry_.UpdateTitle(guildId,client.characterId,client.sessionId,
        command.selector,command.title,defaults);
    for (std::size_t index = 0; index != defaults.size(); ++index) {
        if (result.missingLanguageMask & (1u << index))
            log_.Add(CLog::Error,"Can't find words in LanguageMap. (index:%d)",firstLanguage + static_cast<int>(index));
    }
    switch (result.status) {
    case Status::MissingGuild: return true;
    case Status::MissingMember:
        log_.Add(CLog::Error,"CGuild::TitelChange() member find error (gid:%d,pid:%d)",guildId,client.characterId);
        return sendError(messages::Error::NoGuild);
    case Status::NotPermitted: return sendError(messages::Error::NotLeader);
    case Status::UnknownRank: return sendError(messages::Error::UnknownRank);
    case Status::InvalidTitle: return sendError(messages::Error::InvalidTitle);
    case Status::Changed: break;
    }

    protocol::GuildTitleNotice notice{};
    const auto size = protocol::EncodeGuildTitleNotice(result.rank,command.title,notice);
    bool authorQueued = true;
    for (const auto sessionId : result.recipients) {
        const auto found = clients_.find(sessionId);
        if (found == clients_.end()) continue;
        const auto owner = found->second;
        if (owner->socket == INVALID_SOCKET || owner->finishAfterWrite) continue;
        if (!QueueOutput(*owner,notice.data(),static_cast<DWORD>(size),true)) {
            if (owner.get() == &client) authorQueued = false;
            else Retire(*owner);
        }
    }
    for (const auto sessionId : result.affected) {
        const auto found = clients_.find(sessionId);
        if (found == clients_.end() || !found->second->loadedCharacter) continue;
        const auto owner = found->second;
        auto& affected = *owner->loadedCharacter;
        affected.guild.title = command.title;
        if (!result.sightUpdate || owner->phase != Connection::Phase::WorldEntered) continue;
        auto projection = affected.guild;
        // 46AD20 carries a standard only for ordinary ranks at guild levels 3 and 4.
        if (!projection.showNames || projection.level < 3) projection.metadata = 0;
        const auto packet = protocol::EncodeGuildPresentation(owner->worldCharacterId,projection,
            messages::PresentationChange::LevelChanged);
        if (!BroadcastPlayerSightPacket(*owner,packet.data(),static_cast<DWORD>(packet.size()),
            affected.properties.x,affected.properties.y)) {
            if (owner.get() == &client) authorQueued = false;
            else Retire(*owner);
        }
    }
    database_.PersistGuildTitle(guildId,result.rank,command.title);
    return authorQueued;
}

bool CClientListener::HandleGuildSecession(Connection& client)
{
    // Sight delivery can retire the sender; retain its player through the handler.
    const auto character=client.loadedCharacter;
    auto& profile=*character;
    using Error=protocol::main_to_client::guild_message::Error;
    const auto error=[&](Error code){
        const auto packet=protocol::EncodeGuildError(code);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    if(!profile.guildAssociated)return error(Error::NoGuild);
    const auto guildId=profile.guildId;
    const auto result=guildRegistry_.Secede(guildId,client.characterId,client.sessionId,tickSource_(),
                                           (config_.systemFlags&0x100u)!=0);
    if(result.status==GuildSecessionStatus::MasterRefused)return error(Error::MasterCannotSecede);
    if(result.status==GuildSecessionStatus::MissingMember){
        log_.Add(CLog::Error,"CGuild::Secession() member delete error (gid:%d,pid:%d)",guildId,client.characterId);
        return error(Error::NoGuild);
    }
    if(result.status==GuildSecessionStatus::MissingGuild)return error(Error::NoGuild);
    if(result.status!=GuildSecessionStatus::Seceded)return false;

    profile.guildAssociated=false;profile.guildId=0;profile.guild={};
    // The Original additionally removes an active ride through46BBF0. Such
    // items have no admitted runtime implementation here; no ride parity claim.
    for(const auto& update:result.levelUpdates){
        const auto found=clients_.find(update.sessionId);
        if(found==clients_.end())continue;
        const auto owner=found->second; // Own recipient through possible retirement.
        if(!owner->loadedCharacter || !owner->loadedCharacter->guildAssociated ||
           owner->loadedCharacter->guildId!=guildId)continue;
        auto& remaining=*owner->loadedCharacter;
        remaining.guild.level=update.level;remaining.guild.showNames=update.showNames;
        if(update.sightChanged){
            const auto packet=protocol::EncodeGuildPresentation(owner->worldCharacterId,remaining.guild,
                protocol::main_to_client::guild_message::PresentationChange::LevelChanged);
            if(packet.empty() || !BroadcastPlayerSightPacket(*owner,packet.data(),static_cast<DWORD>(packet.size()),
                remaining.properties.x,remaining.properties.y))Retire(*owner);
        }
    }
    //413E30 uses epoch time, independently of the cache's DWORD tick deadline.
    const auto deadline=static_cast<std::uint32_t>(std::time(nullptr))+259200u;
    database_.PersistGuildSecession(client.characterId,deadline);
    const auto cleared=protocol::EncodeGuildPresentation(client.worldCharacterId,profile.guild,
        protocol::main_to_client::guild_message::PresentationChange::Cleared);
    const bool sightQueued=!cleared.empty() && BroadcastPlayerSightPacket(client,cleared.data(),
        static_cast<DWORD>(cleared.size()),profile.properties.x,profile.properties.y);
    const auto notice=protocol::EncodeGuildMemberSeceded(profile.name);
    for(const auto sessionId:result.recipients){
        const auto found=clients_.find(sessionId);
        if(found==clients_.end())continue;
        const auto owner=found->second;
        if(owner->socket!=INVALID_SOCKET && (notice.empty() ||
           !QueueOutput(*owner,notice.data(),static_cast<DWORD>(notice.size()),true)))Retire(*owner);
    }
    const auto completed=protocol::EncodeGuildSecessionResult();
    const bool resultQueued=QueueOutput(client,completed.data(),static_cast<DWORD>(completed.size()),true);
    return sightQueued && resultQueued;
}

} // namespace mainsvrt
