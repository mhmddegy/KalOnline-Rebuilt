#include "ClientConnection.h"

#include "mainsvrt/peers/AuthPeer.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/world/GeneratedItems.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <algorithm>
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/MentoringPackets.h"

namespace mainsvrt {

void CClientListener::UpdateMentoringPresence(Connection& client, bool online)
{
    if (!client.loadedCharacter) return;
    for (auto& relation : client.loadedCharacter->mentoring) {
        if (relation.type < 2 || relation.type > 4 || relation.characterId == client.characterId) continue;
        const auto peer = FindLoadedCharacter(relation.characterId);
        relation.online = online && static_cast<bool>(peer);
        if (!peer || !peer->loadedCharacter) continue;
        auto& peers = peer->loadedCharacter->mentoring;
        const auto other = std::find_if(peers.begin(), peers.end(), [&](const protocol::MentoringRelation& candidate) {
            return candidate.type != 0 && candidate.characterId == client.characterId;
        });
        if (other == peers.end()) continue;
        other->online = online;
        if (online) {
            std::vector<std::uint8_t> packet{0, 0, protocol::main_to_client::messageWithValue, 73, other->type};
            packet.insert(packet.end(), other->name.begin(), other->name.end()); packet.push_back(0);
            protocol::WriteU16(packet.data(), static_cast<std::uint16_t>(packet.size()));
            QueueOutput(*peer, packet.data(), static_cast<DWORD>(packet.size()), true);
        }
    }
}

void CClientListener::UpdateMentoringLevel(Connection& client)
{
    if (!client.loadedCharacter) return;
    for (const auto& relation : client.loadedCharacter->mentoring) {
        if (relation.type < 2 || relation.type > 4) continue;
        const auto peer = FindLoadedCharacter(relation.characterId);
        if (!peer || !peer->loadedCharacter) continue;
        auto& peers = peer->loadedCharacter->mentoring;
        const auto other = std::find_if(peers.begin(), peers.end(), [&](const protocol::MentoringRelation& candidate) {
            return candidate.type != 0 && candidate.characterId == client.characterId;
        });
        if (other != peers.end()) other->level = client.loadedCharacter->properties.level;
    }
}

bool CClientListener::HandleMentoringRequest(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                              std::size_t size)
{
    using protocol::MentoringAuthAction;
    using protocol::MentoringMode;
    using protocol::MentoringResult;
    protocol::MentoringRequest request;
    if (!protocol::DecodeMentoringRequest(row, data, size, request)) return true;

    const auto sendResult = [&](Connection& owner, MentoringResult result) {
        const auto packet = protocol::EncodeMentoringResult(result);
        const bool queued = QueueOutput(owner, packet.data(), static_cast<DWORD>(packet.size()), true);
        return queued || &owner != &client;
    };
    const auto sendMissing = [&] {
        const std::uint8_t packet[] = {4, 0, protocol::main_to_client::message, protocol::client_message::chatRecipientNotFound};
        return QueueOutput(client, packet, sizeof packet, true);
    };

    constexpr std::uint8_t mentorLevel = 16;
    switch (request.mode) {
    case MentoringMode::Invite: {
        if (client.loadedCharacter->properties.level >= mentorLevel) return sendResult(client, MentoringResult::RequesterLevel);
        const auto& relations = client.loadedCharacter->mentoring;
        if (std::any_of(relations.begin(), relations.end(), [](const protocol::MentoringRelation& relation) { return relation.type == 2; }))
            return sendResult(client, MentoringResult::ConsentDeclined);
        const auto mentor = FindLoadedCharacterByName(request.name.data());
        if (!mentor) return sendMissing();
        if (mentor->loadedCharacter->properties.level < mentorLevel) return sendResult(client, MentoringResult::CandidateLevel);
        const auto& candidates = mentor->loadedCharacter->mentoring;
        if (std::count_if(candidates.begin(), candidates.end(), [](const protocol::MentoringRelation& relation) { return relation.type == 4; }) >= 20)
            return sendResult(client, MentoringResult::CandidateFull);
        auth_.SendMentoringEvent(MentoringAuthAction::Invite, client.worldCharacterId, client.accountId, mentor->worldCharacterId);
        return true;
    }
    case MentoringMode::Answer: {
        const auto requester = FindRegisteredCharacter(request.actorId);
        if (!requester) return true;
        if (!request.accepted) return sendResult(*requester, MentoringResult::InvitationRefused);
        auth_.SendMentoringEvent(MentoringAuthAction::Answer, requester->worldCharacterId, requester->accountId, client.worldCharacterId);
        return true;
    }
    case MentoringMode::Consent: {
        const auto mentor = FindRegisteredCharacter(request.actorId);
        if (!request.accepted) {
            if (!mentor) return true;
            const bool notified = sendResult(*mentor, MentoringResult::ConsentRefused);
            return sendResult(client, MentoringResult::ConsentDeclined) && notified;
        }
        const auto cancel = [&] {
            auth_.SendMentoringEvent(MentoringAuthAction::Cancel, 0, client.accountId, 0);
            return true;
        };
        if (!mentor) return cancel();
        auto& mine = client.loadedCharacter->mentoring;
        auto& theirs = mentor->loadedCharacter->mentoring;
        if (std::any_of(mine.begin(), mine.end(), [](const protocol::MentoringRelation& relation) { return relation.type == 2; }))
            return cancel();
        const auto makeRelation = [](std::uint8_t type, const Connection& owner) {
            protocol::MentoringRelation relation;
            relation.type = type; relation.characterId = owner.characterId; relation.accountId = owner.accountId;
            relation.name = owner.loadedCharacter->name; relation.characterClass = owner.loadedCharacter->characterClass;
            relation.level = owner.loadedCharacter->properties.level; relation.online = true;
            return relation;
        };
        const auto append = [&](Connection& owner, protocol::MentoringRelation relation) {
            database_.AddMentoringRelation(owner.characterId, relation);
            protocol::InsertMentoringRelation(owner.loadedCharacter->mentoring, std::move(relation));
        };
        // Snapshot first: inserting in another list must not invalidate the traversal.
        const auto previous = theirs;
        const auto grand = std::find_if(previous.begin(), previous.end(), [](const protocol::MentoringRelation& relation) { return relation.type == 2; });
        if (grand != previous.end()) {
            auto relation = *grand; relation.type = 1; relation.online = false;
            append(client, std::move(relation));
        }
        append(client, makeRelation(2, *mentor));
        for (const auto& sibling : previous) if (sibling.type == 4) {
            auto relation = sibling; relation.type = 3;
            append(client, std::move(relation));
            auto reverse = makeRelation(3, client);
            database_.AddMentoringRelation(sibling.characterId, reverse);
            if (sibling.online) if (auto online = FindLoadedCharacter(sibling.characterId)) {
                protocol::InsertMentoringRelation(online->loadedCharacter->mentoring, std::move(reverse));
            }
        }
        append(*mentor, makeRelation(4, client));
        bool queued = true;
        if (request.accepted == 1 && client.loadedCharacter->characterClass < 3) {
            static constexpr std::uint16_t items[3][5] = {{6,7,8,9,10},{70,71,72,73,74},{32,33,34,35,36}};
            for (const auto index : items[client.loadedCharacter->characterClass]) {
                protocol::InventoryItem item;
                if (CreateGeneratedItem(itemDefinitions_, config_.country, config_.itemVersion,
                    GeneratedItemRequest{index, 0, 1, -1}, item) == GeneratedItemStatus::Created)
                    InsertOwnedItem(client, item, protocol::mentoring_wire::insertReason, queued, false);
            }
        }
        const auto count = static_cast<std::uint8_t>(std::count_if(theirs.begin(), theirs.end(),
            [](const protocol::MentoringRelation& relation) { return relation.type == 4; }));
        const auto peerResult = protocol::EncodeMentoringNamedResult(17, count, client.loadedCharacter->name);
        const auto ownResult = protocol::EncodeMentoringNamedResult(18, 0, mentor->loadedCharacter->name);
        if (!peerResult.empty()) QueueOutput(*mentor, peerResult.data(), static_cast<DWORD>(peerResult.size()), true);
        return queued && !ownResult.empty() && QueueOutput(client, ownResult.data(), static_cast<DWORD>(ownResult.size()), true);
    }
    case MentoringMode::Roster: {
        const auto packet = protocol::EncodeMentoringRoster(client.loadedCharacter->mentoring);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    case MentoringMode::Prompt: {
        const auto target = FindRegisteredCharacter(request.actorId);
        if (!target) return sendMissing();
        const auto prompt = protocol::EncodeMentoringPrompt(request.alternatePrompt, client.worldCharacterId,
            client.loadedCharacter->name);
        const bool queued = prompt.size && QueueOutput(*target, prompt.bytes.data(), prompt.size, true);
        return queued || target.get() != &client;
    }
    }
    return true;
}

} // namespace mainsvrt
