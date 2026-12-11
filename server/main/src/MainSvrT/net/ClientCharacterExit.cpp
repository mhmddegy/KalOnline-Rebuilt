#include "ClientConnection.h"
#include "mainsvrt/peers/AuthPeer.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/net/PlayerPropertySave.h"
#include "mainsvrt/world/PlayerDeath.h"

#include <ctime>

namespace mainsvrt {
namespace {

constexpr DWORD exitQuietPeriod = 10000;

} // namespace

bool CClientListener::QueueExitPermission(Connection& client, std::uint8_t replyOpcode)
{
    const DWORD elapsedSinceDamage = GetTickCount() - client.lastDamageTick;
    const std::uint8_t allowed = elapsedSinceDamage >= exitQuietPeriod ? 1 : 0;
    const std::uint8_t packet[] = {4, 0, replyOpcode, allowed};
    return QueueOutput(client, packet, sizeof packet, true);
}

bool CClientListener::HandleCharacterRestart(Connection& client, std::uint8_t row, std::uint8_t mode)
{
    if (CClientHandshake::DecodeByte(row, mode)) {
        return QueueExitPermission(client, protocol::main_to_client::restartPermission);
    }
    if (client.guildTrialId) CancelGuildTrial(client.guildTrialId,&client);
    const auto partyNoticeQueued = LeaveParty(client);
    SaveEnteredCharacter(client);
    ReleaseCharacter(client);
    return partyNoticeQueued && RefreshCharacterRoster(client);
}

void CClientListener::SaveEnteredCharacter(Connection& client)
{
    const auto character = client.loadedCharacter;
    if (client.phase == Connection::Phase::WorldEntered && character) {
        FinishPairedPvp(client);
        if (client.loadedCharacter != character) return;
        auto& profile = *character;
        if (profile.knockedOut && !(profile.transientState & character_transient_state::pairedPvpDefeat)) {
            AttachStateMarker(client, protocol::StateMarkerType::Knockout, protocol::knockoutMarkerInitialSeconds);
            if (profile.transientState & character_transient_state::killedPlayerKiller)
                AttachStateMarker(client, protocol::StateMarkerType::PlayerKillerDefeat, protocol::knockoutMarkerInitialSeconds);
            else if (profile.transientState & character_transient_state::killedByPlayerKiller)
                AttachStateMarker(client, protocol::StateMarkerType::PlayerKillerDeath, protocol::knockoutMarkerInitialSeconds);
        }
        QueuePlayerPropertySave(database_, client.characterId, profile);
        SavePlayerEvents(client);
        SaveStateMarkers(client);
    }
}

void CClientListener::ReleaseCharacter(Connection& client)
{
    CancelTrade(client, false);
    if (client.loadedCharacter) {
        const auto character = client.loadedCharacter;
        FinishPairedPvp(client);
        if (client.loadedCharacter != character) return;
        // A loaded-only partner can also own a link before spatial entry.
        // On ordinary entered exit SaveEnteredCharacter has already unlinked it.
        if (!character->pairedPvp.terminating) UnlinkPairedPvp(*character);
        UpdateMentoringPresence(client, false);
        LeaveLoadedGuild(client);
        playerRegistry_.MarkDeleted(*client.loadedCharacter);
        ClearPartyInvitations(client);
        RemoveFromWorld(client);
        const auto name = loadedCharacterNames_.find(client.loadedCharacter->name);
        if (name != loadedCharacterNames_.end() && name->second == client.characterId) {
            loadedCharacterNames_.erase(name);
        }
        loadedCharacterSessions_.erase(client.characterId);
        client.loadedCharacter.reset();
    }
    client.savedDestinationPending = false;
    client.guildCreationCooldownPending = false;
    client.guildCreationName.clear();
    client.pendingTravel = {};
    client.savedDestinations.clear();
    client.friends.clear();
    client.mailbox.clear();
    client.privateShop = {};
    client.tradeFlags = 0;
    client.tradeOffers.clear();
    client.characterId = 0;
}

void CClientListener::OnAuthKick(std::uint32_t sessionId)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto found = clients_.find(sessionId);
    if (found == clients_.end() || found->second->socket == INVALID_SOCKET) {
        return;
    }

    const auto owner = found->second;
    auto& client = *owner;
    if (!CloseSession(client, CClientHandshake::CloseReason::AuthKick, protocol::logout_reason::authKick)) {
        Retire(client);
    }
}

bool CClientListener::CloseSession(Connection& client, CClientHandshake::CloseReason closeReason, std::uint8_t logoutReason)
{
    const auto hint = CClientHandshake::MakeCloseReply(client.sendRow, closeReason);
    const bool queued = QueueOutput(client, hint.data(), static_cast<DWORD>(hint.size()));
    LogoutClient(client, logoutReason);
    client.phase = Connection::Phase::SessionClosed;
    return queued;
}

void CClientListener::LogoutClient(Connection& client, std::uint8_t reason, bool notifyPartyDeparture)
{
    if (client.accountId) {
        auth_.Logout({client.sessionId, client.accountId, client.endpoint, client.authType, 0,
                      client.loginTime, static_cast<std::uint32_t>(std::time(nullptr)),
                      reason});
        client.accountId = 0;
    }
    CancelTrade(client, false);
    // 450EEF releases the temporary guild before the party owner at 450F46.
    if (client.guildTrialId) CancelGuildTrial(client.guildTrialId,&client);
    LeaveParty(client, notifyPartyDeparture);
    SaveEnteredCharacter(client);
    ReleaseCharacter(client);
}

} // namespace mainsvrt
