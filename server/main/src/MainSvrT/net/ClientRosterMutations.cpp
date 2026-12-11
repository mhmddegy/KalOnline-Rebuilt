#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/AuthPeer.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterRoster.h"
#include "mainsvrt/protocol/ClientMessages.h"

#include <algorithm>

namespace mainsvrt {

bool CClientListener::RefreshCharacterRoster(Connection& client)
{
    client.deletedCharacters.fill(0);
    client.deletedRosterReady = false;
    client.phase = Connection::Phase::AwaitingRoster;
    return database_.RequestCharacterList(client.sessionId, client.accountId);
}

bool CClientListener::HandleCharacterCreation(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                              std::size_t size)
{
    if (!client.accountId || client.rosterMutationCharacterId || client.deferredRestoreCharacterId) {
        return true;
    }
    protocol::CharacterCreationRequest request{};
    const auto status = protocol::DecodeCharacterCreation(row, data, size, config_.country, request);
    if (status == protocol::CharacterCreationRead::InvalidName) {
        const std::uint8_t message[] = {4, 0, protocol::main_to_client::message,
                                       protocol::client_message::invalidCharacterName};
        return QueueOutput(client, message, sizeof message, true);
    }
    if (status == protocol::CharacterCreationRead::Truncated) {
        return true;
    }
    if (!database_.RequestCharacterCreation(client.sessionId, client.accountId, request)) {
        return false;
    }
    client.characterCreationPending = true;
    return true;
}

void CClientListener::OnDbCharacterCreation(const protocol::CharacterCreationResult& result)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto found = clients_.find(result.sessionId);
    if (found == clients_.end() || found->second->socket == INVALID_SOCKET) {
        return;
    }
    const auto owner = found->second;
    auto& client = *owner;
    if (client.phase != Connection::Phase::CharacterSelection || !client.characterCreationPending) {
        return;
    }
    client.characterCreationPending = false;

    if (result.outcome == protocol::character_creation_result::created) {
        if (!RefreshCharacterRoster(client)) {
            Retire(client);
        }
        return;
    }
    const std::uint8_t packet[] = {4, 0, protocol::main_to_client::characterCreationResult, result.outcome};
    if (!QueueOutput(client, packet, sizeof packet, true)) {
        Retire(client);
    }
}

bool CClientListener::HandleRosterMutation(Connection& client, protocol::RosterMutation operation,
                                           std::uint32_t characterId)
{
    if (!client.accountId || client.rosterMutationCharacterId || client.deferredRestoreCharacterId) {
        return true;
    }
    if (operation == protocol::RosterMutation::Restore) {
        if (characterId && !client.deletedRosterReady) {
            client.deferredRestoreCharacterId = characterId;
            return true;
        }
        // The sibling restore handler trusts Main to authorize the character ID.
        const auto& deleted = client.deletedCharacters;
        if (!characterId || std::find(deleted.begin(), deleted.end(), characterId) == deleted.end()) {
            return QueueRestoreResult(client, protocol::character_restore_result::notFound);
        }
    } else if (!characterId) {
        return true;
    }

    if (!database_.RequestRosterMutation(operation, client.sessionId, client.accountId, characterId)) {
        return false;
    }
    client.rosterMutation = operation;
    client.rosterMutationCharacterId = characterId;
    return true;
}

void CClientListener::OnDbRosterMutation(const protocol::RosterMutationResult& result)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto found = clients_.find(result.sessionId);
    if (found == clients_.end() || found->second->socket == INVALID_SOCKET) {
        return;
    }
    const auto owner = found->second;
    auto& client = *owner;
    if (client.phase != Connection::Phase::CharacterSelection || !client.rosterMutationCharacterId ||
        client.rosterMutation != result.operation) {
        return;
    }
    const auto characterId = client.rosterMutationCharacterId;
    client.rosterMutationCharacterId = 0;

    if (result.operation == protocol::RosterMutation::Restore) {
        if (result.outcome == protocol::character_restore_result::restored) {
            std::replace(client.deletedCharacters.begin(), client.deletedCharacters.end(), characterId, std::uint32_t{0});
        }
        if (!QueueRestoreResult(client, result.outcome)) {
            Retire(client);
        }
        return;
    }

    const auto outcome = result.outcome;
    if (outcome == protocol::character_delete_result::mentoringCleanup) {
        auth_.NotifyMentoringCharacterDeletion(client.accountId);
    }
    if (outcome == protocol::character_delete_result::deleted ||
        outcome == protocol::character_delete_result::mentoringCleanup) {
        if (!RefreshCharacterRoster(client)) {
            Retire(client);
        }
    } else if (outcome == protocol::character_delete_result::restricted) {
        const std::uint8_t message[] = {4, 0, protocol::main_to_client::message,
                                       protocol::client_message::characterDeletionRestricted};
        if (!QueueOutput(client, message, sizeof message, true)) {
            Retire(client);
        }
    }
}

bool CClientListener::QueueRestoreResult(Connection& client, std::uint8_t outcome)
{
    const std::uint8_t packet[] = {4, 0, protocol::main_to_client::restoreCharacterResult, outcome};
    if (!QueueOutput(client, packet, sizeof packet, true)) {
        return false;
    }
    if (outcome != protocol::character_restore_result::restored) {
        return true;
    }
    const auto close = CClientHandshake::MakeCloseReply(client.sendRow, CClientHandshake::CloseReason::CharacterRestored);
    return QueueOutput(client, close.data(), static_cast<DWORD>(close.size()));
}

} // namespace mainsvrt
