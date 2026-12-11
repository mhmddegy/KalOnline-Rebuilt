#include "ClientConnection.h"

#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/system/Log.h"

namespace mainsvrt {

bool CClientListener::HandleGuildInvitationCommand(Connection& client, const std::string& targetName)
{
    const auto character=client.loadedCharacter;
    if (!character || !character->guildAssociated) return true; //46113E: null guild pointer is quiet.
    using Error=protocol::main_to_client::guild_message::Error;
    const auto error=[&](Error code) {
        const auto packet=protocol::EncodeGuildError(code);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    const auto guildId=character->guildId;
    const auto context=guildRegistry_.InspectInvitation(guildId,client.characterId);
    if (!context.guildFound) return error(Error::NoGuild);
    if (!context.memberFound) {
        log_.Add(CLog::Error,"CGuild::Conflux() member find error (gid:%d,pid:%d)",guildId,client.characterId);
        return error(Error::NoGuild);
    }
    if (!context.permitted) return error(Error::InvitationNotPermitted);
    if (context.capacityReached) return error(Error::InvitationCapacity);
    //413850 also checks active castle/alliance membership during war phases2/4.
    //Their live registry integration remains explicit work beyond this neutral flow.
    const auto target=FindLoadedCharacterByName(targetName.c_str());
    if (!target || !target->loadedCharacter) return error(Error::InvitationTargetMissing);
    const auto other=target->loadedCharacter;
    if (other->GeneralState() & character_state::playerKilling) {
        const auto packet=protocol::EncodeGuildInvitationTargetBlocked();
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    if (other->guildId) return error(Error::InvitationTargetHasGuild);
    const auto acknowledgment=protocol::EncodeGuildInvitationAcknowledgment(targetName);
    const auto invitation=protocol::EncodeGuildInvitation(guildId,client.characterId,context.guildName);
    const bool senderQueued=!acknowledgment.empty() &&
        QueueOutput(client,acknowledgment.data(),static_cast<DWORD>(acknowledgment.size()),true);
    if (invitation.empty() || !QueueOutput(*target,invitation.data(),static_cast<DWORD>(invitation.size()),true))
        Retire(*target);
    return senderQueued;
}

bool CClientListener::HandleGuildInvitationAnswer(Connection& client, std::uint8_t row,
    const std::uint8_t* data, std::size_t size)
{
    protocol::GuildInvitationAnswer answer;
    if (!protocol::DecodeGuildInvitationAnswer(row,data,size,answer)) return true;
    const auto character=client.loadedCharacter;
    if (!character) return true;
    using Error=protocol::main_to_client::guild_message::Error;
    const auto error=[&](Error code) {
        const auto packet=protocol::EncodeGuildError(code);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    //413A50 tests the saved DWORD GID, independently of the retained guild link.
    if (character->guildId) return error(Error::InvitationAlreadyInGuild);
    const auto context=guildRegistry_.InspectInvitation(answer.guildId,answer.inviterId);
    if (!context.guildFound || !context.memberFound) return error(Error::NoGuild);
    const auto found=clients_.find(context.inviterSessionId);
    const auto inviter=found==clients_.end()?std::shared_ptr<Connection>{}:found->second;
    if (!inviter || !inviter->loadedCharacter || inviter->socket==INVALID_SOCKET)
        return error(Error::InvitationTargetMissing);
    //No permission recheck or request token exists in413A50. Its active-war gate
    //belongs to the same unresolved castle/alliance owners as the command.
    if (answer.accepted) {
        if (context.capacityReached) return error(Error::InvitationCapacity);
        database_.RequestGuildInvitation(client.worldCharacterId,client.characterId,answer.guildId);
    } else {
        const auto packet=protocol::EncodeGuildInvitationDeclined(character->name);
        if (packet.empty() || !QueueOutput(*inviter,packet.data(),static_cast<DWORD>(packet.size()),true))
            Retire(*inviter);
    }
    return true;
}

void CClientListener::OnDbGuildInvitation(const protocol::GuildInvitationReply& reply)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    //40D196 resolves a registered runtime ID. No invented pending-request lookup.
    const auto owner=FindRegisteredCharacter(reply.actorId);
    if (!owner || !owner->loadedCharacter || owner->guildTrialId) return;
    const auto character=owner->loadedCharacter;
    const auto send=[&](const protocol::GuildPacket& packet) {
        return !packet.empty() && QueueOutput(*owner,packet.data(),static_cast<DWORD>(packet.size()),true);
    };
    if (reply.error) {
        if (!send(protocol::EncodeGuildInvitationDatabaseError(character->name,reply.error))) Retire(*owner);
        return;
    }
    const auto result=guildRegistry_.AddInvitedMember(reply.guildId,owner->characterId,owner->sessionId,
        character->name,character->properties.level,static_cast<std::uint16_t>(character->properties.contribution));
    if (result.status!=GuildMemberAddStatus::Added) {
        if (result.status!=GuildMemberAddStatus::MissingGuild)
            log_.Add(CLog::Error,"CGuild::ConfluxSecedeAnswer() member add error (gid:%d,pid:%d)",
                reply.guildId,owner->characterId);
        if (!send(protocol::EncodeGuildError(protocol::main_to_client::guild_message::Error::NoGuild))) Retire(*owner);
        return;
    }
    character->guildId=reply.guildId;
    character->guildAssociated=true;
    character->guild=result.association.presentation;
    database_.PersistGuildMember(reply.guildId,owner->characterId); //Before414F40's two client writes.
    const bool infoQueued=send(protocol::EncodeGuildInfo(result.association.info));
    const bool statusQueued=send(protocol::EncodeGuildStatus(result.association.info));
    const auto joined=protocol::EncodeGuildMemberAdded(character->name,character->properties.level);
    for (const auto sessionId:result.recipients) {
        const auto found=clients_.find(sessionId);
        if (found==clients_.end()) continue;
        const auto recipient=found->second; //Own each connection through possible retirement.
        if (recipient->socket!=INVALID_SOCKET && (joined.empty() ||
            !QueueOutput(*recipient,joined.data(),static_cast<DWORD>(joined.size()),true))) Retire(*recipient);
    }
    //413C20 uses neither login event2 nor the ordinary login TodayMessage path;
    //416CF0 includes the joiner and ignores the member's ConnectTell flag.
    if ((!infoQueued || !statusQueued) && owner->socket!=INVALID_SOCKET) Retire(*owner);
}

} // namespace mainsvrt
