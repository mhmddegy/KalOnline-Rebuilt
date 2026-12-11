#include "ClientConnection.h"

#include "mainsvrt/protocol/PairedPvp.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/PairedPvp.h"

namespace mainsvrt {
namespace {
PairedPvpParticipant Participant(const CharacterProfile& profile, std::uint32_t id, bool trading)
{
    return {id,profile.GeneralState(),profile.transientState,profile.CanAttack(),trading,
        static_cast<bool>(profile.pairedPvp.partner),static_cast<std::int32_t>(profile.properties.x),
        static_cast<std::int32_t>(profile.properties.y)};
}
}

bool CClientListener::QueuePairedPvpState(Connection& client, const CharacterProfile& profile, std::uint32_t actorId)
{
    const auto state=profile.GeneralState() | (client.entryProtected ? character_state::entryProtection : 0u);
    const auto packet=protocol::EncodePlayerState(actorId,state);
    return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
}

bool CClientListener::BroadcastPairedPvp(Connection& owner, const CharacterProfile& profile,
    const std::vector<std::uint8_t>& packet)
{
    bool queued=true;
    world_.VisitPlayersInTileSquare(profile.properties.x,profile.properties.y,5,[&](std::uint32_t id) {
        const auto recipient=FindWorldCharacter(id);
        if (!recipient || recipient->finishAfterWrite || !recipient->loadedCharacter ||
            recipient->loadedCharacter->properties.map!=profile.properties.map) return;
        const bool sent=QueueOutput(*recipient,packet.data(),static_cast<DWORD>(packet.size()),true);
        if (recipient.get()==&owner) queued=sent;
    });
    return queued;
}

bool CClientListener::HandlePairedPvpRequest(Connection& client, std::uint32_t targetId)
{
    const auto player=client.loadedCharacter;
    if (!player || targetId==client.worldCharacterId) return true;
    const auto target=FindRegisteredCharacter(targetId);
    if (!target || !target->loadedCharacter) {
        const auto packet=protocol::EncodePairedPvpTooFar();
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    const auto other=target->loadedCharacter;
    const auto admission=EvaluatePairedPvp(Participant(*player,client.worldCharacterId,!!client.trade),
        Participant(*other,targetId,!!target->trade));
    using Admission=PairedPvpAdmission;
    if (admission==Admission::Self) return true;
    if (admission==Admission::SenderUnavailable || admission==Admission::TargetUnavailable) {
        const auto packet=protocol::EncodePairedPvpUnavailable(admission==Admission::SenderUnavailable ?
            protocol::main_to_client::paired_pvp::Side::Sender : protocol::main_to_client::paired_pvp::Side::Target);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    if (admission==Admission::TooFar) {
        const auto packet=protocol::EncodePairedPvpTooFar();
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    const auto packet=protocol::EncodePairedPvpRequest(client.worldCharacterId);
    QueueOutput(*target,packet.data(),static_cast<DWORD>(packet.size()),true);
    return true;
}

bool CClientListener::HandlePairedPvpAnswer(Connection& client, std::uint8_t answer, std::uint32_t targetId)
{
    const auto player=client.loadedCharacter;
    if (!player || targetId==client.worldCharacterId) return true;
    const auto target=FindRegisteredCharacter(targetId);
    if (!target || !target->loadedCharacter) {
        const auto packet=protocol::EncodePairedPvpTooFar();
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    const auto other=target->loadedCharacter;
    const auto admission=EvaluatePairedPvp(Participant(*player,client.worldCharacterId,!!client.trade),
        Participant(*other,targetId,!!target->trade));
    using Admission=PairedPvpAdmission;
    if (admission==Admission::Self) return true;
    if (admission==Admission::SenderUnavailable || admission==Admission::TargetUnavailable) {
        const auto packet=protocol::EncodePairedPvpUnavailable(admission==Admission::SenderUnavailable ?
            protocol::main_to_client::paired_pvp::Side::Sender : protocol::main_to_client::paired_pvp::Side::Target);
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    if (admission==Admission::TooFar) {
        const auto packet=protocol::EncodePairedPvpTooFar();
        return QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    }
    if (!answer) {
        const auto packet=protocol::EncodePairedPvpDeclined(player->name);
        QueueOutput(*target,packet.data(),static_cast<DWORD>(packet.size()),true);
        return true;
    }

    // The listener mutex covers the Original's ordered pair-lock critical section.
    // Establish both lifetime holds before any output callback can retire a socket.
    LinkPairedPvp(player,client.worldCharacterId,other,targetId,++nextPairedPvpId_);
    bool queued=QueuePairedPvpState(client,*player,client.worldCharacterId);
    QueuePairedPvpState(*target,*other,targetId);
    const auto notice=protocol::EncodePairedPvpNearby(
        protocol::main_to_client::paired_pvp::Mode::NearbyAccepted,other->name,player->name);
    return BroadcastPairedPvp(client,*player,notice) && queued;
}

bool CClientListener::FinishPairedPvp(Connection& client, protocol::main_to_client::paired_pvp::Mode selfMode,
    protocol::main_to_client::paired_pvp::Mode peerMode, protocol::main_to_client::paired_pvp::Mode nearbyMode)
{
    const auto player=client.loadedCharacter;
    if (!player || !(player->GeneralState() & character_state::pairedPvp) ||
        !player->pairedPvp.partner || player->pairedPvp.terminating) return true;
    const auto other=player->pairedPvp.partner;
    const auto targetId=player->pairedPvp.partnerActorId;
    const auto actorId=client.worldCharacterId;
    player->pairedPvp.terminating=true;
    const auto own=protocol::EncodePairedPvpResult(selfMode,other->name);
    bool queued=QueueOutput(client,own.data(),static_cast<DWORD>(own.size()),true);
    const auto target=FindRegisteredCharacter(targetId);
    if (target && target->loadedCharacter==other) {
        const auto peer=protocol::EncodePairedPvpResult(peerMode,player->name);
        QueueOutput(*target,peer.data(),static_cast<DWORD>(peer.size()),true);
    }
    const auto notice=protocol::EncodePairedPvpNearby(nearbyMode,player->name,other->name);
    queued=BroadcastPairedPvp(client,*player,notice) && queued;
    // Preserve notices-before-clear and caller-only release. The local owners
    // survive any nested retirement; terminating prevents duplicate terminal work.
    UnlinkPairedPvp(*player);
    return QueuePairedPvpState(client,*player,actorId) && queued;
}

bool CClientListener::VisitPairedPvp(Connection& client)
{
    const auto player=client.loadedCharacter;
    if (!player || player->deleting || !(player->GeneralState() & character_state::pairedPvp) ||
        player->pairedPvp.terminating || !player->pairedPvp.partner) return true;
    const auto other=player->pairedPvp.partner;
    const auto targetId=player->pairedPvp.partnerActorId;
    const auto actorId=client.worldCharacterId;
    const auto visit=AdvancePairedPvp(actorId,targetId,player->pairedPvp.identifier,
        other->pairedPvp.identifier,other->CanAttack(),player->pairedPvp.visits);
    if (visit==PairedPvpVisit::PeerGone) {
        UnlinkPairedPvp(*player);
        return QueuePairedPvpState(client,*player,actorId);
    }
    if (visit==PairedPvpVisit::Expired) {
        using Mode=protocol::main_to_client::paired_pvp::Mode;
        return FinishPairedPvp(client,Mode::Expired,Mode::Expired,Mode::NearbyExpired);
    }
    if (visit==PairedPvpVisit::Quiet) return true;
    const auto target=FindRegisteredCharacter(targetId);
    if (visit==PairedPvpVisit::Countdown) {
        const auto remaining=static_cast<std::uint8_t>(4-player->pairedPvp.visits);
        const auto own=protocol::EncodePairedPvpCountdown(other->name,remaining);
        const bool queued=QueueOutput(client,own.data(),static_cast<DWORD>(own.size()),true);
        if (target && target->loadedCharacter==other) {
            const auto peer=protocol::EncodePairedPvpCountdown(player->name,remaining);
            QueueOutput(*target,peer.data(),static_cast<DWORD>(peer.size()),true);
        }
        return queued;
    }
    const auto own=protocol::EncodePairedPvpStarted(targetId);
    const bool queued=QueueOutput(client,own.data(),static_cast<DWORD>(own.size()),true);
    if (target && target->loadedCharacter==other) {
        const auto peer=protocol::EncodePairedPvpStarted(actorId);
        QueueOutput(*target,peer.data(),static_cast<DWORD>(peer.size()),true);
    }
    return queued;
}
} // namespace mainsvrt
