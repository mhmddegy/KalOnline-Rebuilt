#include "ClientConnection.h"

#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/ChatPackets.h"
#include "mainsvrt/protocol/PartyPackets.h"
#include "mainsvrt/system/Log.h"

#include <algorithm>
#include <new>

namespace mainsvrt {
namespace {

namespace party_message = protocol::main_to_client::party_message;

constexpr std::uint32_t partyResponseRange = 320;
constexpr DWORD partyPositionInterval = 1000;

bool InPartyRange(const CharacterProperties& a, const CharacterProperties& b)
{
    const auto dx = a.x < b.x ? b.x - a.x : a.x - b.x;
    const auto dy = a.y < b.y ? b.y - a.y : a.y - b.y;
    return dx <= partyResponseRange && dy <= partyResponseRange;
}

} // namespace

bool CClientListener::HandlePartyInvitation(Connection& client, std::uint32_t targetId)
{
    using namespace party_message;
    if (targetId == client.worldCharacterId) {
        return true;
    }
    const auto party = parties_.find(client.partyId);
    if (party != parties_.end() && party->second.members.front() != client.worldCharacterId) {
        return QueuePartyMessage(client, leaderOnly);
    }
    const auto target = FindWorldCharacter(targetId);
    if (!target || target->finishAfterWrite) {
        return QueuePartyMessage(client, unavailable);
    }
    if (target->partyId) {
        return QueuePartyNameNotice(client, alreadyGrouped, *target);
    }

    bool inserted = false;
    try {
        inserted = target->partyInviters.insert(client.worldCharacterId).second;
    } catch (const std::bad_alloc&) {
        return false;
    }
    const auto offer = protocol::EncodePartyInvitation(client.worldCharacterId);
    if (!QueueOutput(*target, offer.data(), static_cast<DWORD>(offer.size()), true)) {
        if (inserted) {
            target->partyInviters.erase(client.worldCharacterId);
        }
        return QueuePartyMessage(client, unavailable);
    }
    return QueuePartyNameNotice(client, invited, *target);
}

bool CClientListener::HandlePartyAnswer(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                       std::size_t size)
{
    protocol::PartyAnswer answer{};
    if (!protocol::DecodePartyAnswer(row, data, size, answer) || !client.partyInviters.erase(answer.inviterId)) {
        return true;
    }
    const auto inviter = FindWorldCharacter(answer.inviterId);
    if (!inviter || inviter->finishAfterWrite ||
        !InPartyRange(client.loadedCharacter->properties, inviter->loadedCharacter->properties)) {
        return QueuePartyMessage(client, party_message::unavailable);
    }
    if (!answer.accepted) {
        QueuePartyNameNotice(*inviter, party_message::declined, client);
        return true;
    }
    return JoinParty(*inviter, client);
}

bool CClientListener::JoinParty(Connection& leader, Connection& applicant)
{
    using namespace party_message;
    if (applicant.partyId) {
        QueuePartyNameNotice(leader, alreadyGrouped, applicant);
        return true;
    }

    auto partyEntry = parties_.find(leader.partyId);
    if (partyEntry == parties_.end()) {
        Party party;
        party.members[0] = leader.worldCharacterId;
        party.count = 1;
        party.maximumLevel = leader.loadedCharacter->properties.level;
        const auto id = ++nextPartyId_;
        try {
            partyEntry = parties_.emplace(id, party).first;
        } catch (const std::bad_alloc&) {
            return false;
        }
        if (!SchedulePartyTimer(id)) {
            parties_.erase(partyEntry);
            return false;
        }
        leader.partyId = id;
    }
    auto& party = partyEntry->second;
    if (party.members.front() != leader.worldCharacterId) {
        return true;
    }
    if (party.count == party.members.size()) {
        return QueuePartyMessage(applicant, full);
    }
    if (party.count == 1) {
        QueuePartyRoster(leader, party);
    }

    applicant.partyId = partyEntry->first;
    const auto joinedQueued = QueuePartyMessage(applicant, joined);
    protocol::PartyMemberNotice notice;
    const auto size = protocol::EncodePartyMemberJoined({applicant.worldCharacterId, applicant.loadedCharacter.get()}, notice);
    QueuePartyPacket(party, notice.data(), size);
    party.members[party.count++] = applicant.worldCharacterId;
    party.maximumLevel = (std::max)(party.maximumLevel, static_cast<int>(applicant.loadedCharacter->properties.level));
    return joinedQueued && QueuePartyRoster(applicant, party);
}

bool CClientListener::ClearPartyChantOnDeparture(Connection& client, Party& party)
{
    bool queued = true;
    if (party.count <= 1 && party.count) {
        const auto remaining = FindWorldCharacter(party.members.front());
        if (remaining && remaining->loadedCharacter) {
            remaining->loadedCharacter->ownedChantType = 0;
            queued = RemoveChant(*remaining, protocol::StateMarkerType::ChantProtect) && queued;
            queued = RemoveChant(*remaining, protocol::StateMarkerType::ChantHealing) && queued;
            queued = RemoveChant(*remaining, protocol::StateMarkerType::ChantLightning) && queued;
            queued = RemoveChant(*remaining, protocol::StateMarkerType::ChantIce) && queued;
            queued = RemoveChant(*remaining, protocol::StateMarkerType::ChantFire) && queued;
            queued = RemoveChant(*remaining, protocol::StateMarkerType::ChantAccuracy) && queued;
            queued = RemoveChant(*remaining, protocol::StateMarkerType::ChantBattle) && queued;
        }
    }
    if (client.loadedCharacter && protocol::IsChant(static_cast<protocol::StateMarkerType>(client.loadedCharacter->ownedChantType))) {
        const auto type=static_cast<protocol::StateMarkerType>(client.loadedCharacter->ownedChantType);
        for (std::size_t i=0; i<party.count; ++i) {
            const auto member=FindWorldCharacter(party.members[i]);
            if (member && member->loadedCharacter) queued=RemoveChant(*member, type) && queued;
        }
    }
    if (client.loadedCharacter) {
        client.loadedCharacter->ownedChantType=0;
        queued=RemoveChant(client, protocol::StateMarkerType::ChantProtect) && queued;
        queued=RemoveChant(client, protocol::StateMarkerType::ChantHealing) && queued;
        queued=RemoveChant(client, protocol::StateMarkerType::ChantLightning) && queued;
        queued=RemoveChant(client, protocol::StateMarkerType::ChantIce) && queued;
        queued=RemoveChant(client, protocol::StateMarkerType::ChantFire) && queued;
        queued=RemoveChant(client, protocol::StateMarkerType::ChantAccuracy) && queued;
        queued=RemoveChant(client, protocol::StateMarkerType::ChantBattle) && queued;
    }
    return queued;
}

bool CClientListener::LeaveParty(Connection& client, bool notifyClient)
{
    using namespace party_message;
    const auto partyEntry = parties_.find(client.partyId);
    client.partyId = 0;
    if (partyEntry == parties_.end()) {
        return true;
    }
    auto& party = partyEntry->second;
    const auto end = party.members.begin() + party.count;
    const auto member = std::find(party.members.begin(), end, client.worldCharacterId);
    if (member == end) {
        return true;
    }
    const auto wasLeader = member == party.members.begin();
    std::copy(member + 1, end, member);
    --party.count;
    if (client.loadedCharacter->properties.level >= party.maximumLevel) party.maximumLevel = MaximumPartyLevel(party);

    const auto queued = !notifyClient || QueuePartyMessage(client, left);
    const auto notice = protocol::EncodePartyMemberLeft(client.worldCharacterId);
    QueuePartyPacket(party, notice.data(), static_cast<DWORD>(notice.size()));
    if (party.count <= 1) {
        if (party.count) {
            const auto remaining = FindWorldCharacter(party.members.front());
            if (remaining) {
                remaining->partyId = 0;
                QueuePartyMessage(*remaining, dissolved);
            }
        }
        ClearPartyChantOnDeparture(client, party);
        parties_.erase(partyEntry);
    } else if (wasLeader) {
        const auto leader = FindWorldCharacter(party.members.front());
        if (leader) {
            QueuePartyMessage(*leader, newLeader);
        }
        ClearPartyChantOnDeparture(client, party);
    } else {
        ClearPartyChantOnDeparture(client, party);
    }
    return queued;
}

bool CClientListener::HandlePartyMemberRemoval(Connection& client, std::uint32_t targetId)
{
    if (targetId == client.worldCharacterId) return true;
    const auto entry = parties_.find(client.partyId);
    if (entry == parties_.end()) return true;
    const auto target = FindRegisteredCharacter(targetId);
    if (!target) return true;

    auto& party = entry->second;
    if (!party.count || party.members.front() != client.worldCharacterId) return true;
    const auto end = party.members.begin() + party.count;
    const auto member = std::find(party.members.begin(), end, targetId);
    if (member == end) {
        // The common client mutex excludes intermediate creation/deletion states.
        // Original457DED/45818B set loaded/created;45844F adds entered.
        constexpr unsigned propertiesLoadedBit = 1u << 1;
        constexpr unsigned createdBit = 1u << 2;
        constexpr unsigned enteredBit = 1u << 3;
        const auto objectBits = propertiesLoadedBit | createdBit |
            (target->phase == Connection::Phase::WorldEntered ? enteredBit : 0u);
        log_.Add(CLog::Error, "CParty::Leave() Not this party member. (bit:%x)", objectBits);
        return true;
    }

    std::copy(member + 1, end, member);
    --party.count;
    target->partyId = 0;
    const auto queued = QueuePartyMessage(*target, party_message::removed);
    const auto notice = protocol::EncodePartyMemberRemoved(targetId);
    QueuePartyPacket(party, notice.data(), static_cast<DWORD>(notice.size()));
    if (target->loadedCharacter->properties.level >= party.maximumLevel) {
        party.maximumLevel = MaximumPartyLevel(party);
    }
    if (party.count == 1) {
        const auto leader = FindRegisteredCharacter(party.members.front());
        if (leader) {
            leader->partyId = 0;
            QueuePartyMessage(*leader, party_message::dissolved);
        }
        ClearPartyChantOnDeparture(*target, party);
        parties_.erase(entry);
    } else {
        ClearPartyChantOnDeparture(*target, party);
    }
    return queued;
}

void CClientListener::ClearPartyInvitations(Connection& client)
{
    client.partyInviters.clear();
    if (client.worldCharacterId) {
        for (const auto& entry : clients_) {
            entry.second->partyInviters.erase(client.worldCharacterId);
        }
    }
}

bool CClientListener::QueuePartyMessage(Connection& client, std::uint8_t code)
{
    const auto packet = protocol::EncodePartyMessage(code);
    return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::QueuePartyNameNotice(Connection& recipient, std::uint8_t code, const Connection& subject)
{
    protocol::PartyMemberNotice packet;
    const auto size = protocol::EncodePartyNameNotice(code, subject.loadedCharacter->name, packet);
    return size && QueueOutput(recipient, packet.data(), size, true);
}

std::size_t CClientListener::CollectPartyMembers(const Party& party,
                                                std::array<protocol::PartyMember, protocol::maxPartyMembers>& rows)
{
    std::size_t count = 0;
    for (std::size_t i = 0; i < party.count; ++i) {
        const auto member = FindWorldCharacter(party.members[i]);
        if (member) {
            rows[count++] = {member->worldCharacterId, member->loadedCharacter.get()};
        }
    }
    return count;
}

bool CClientListener::QueuePartyRoster(Connection& recipient, const Party& party)
{
    std::array<protocol::PartyMember, protocol::maxPartyMembers> rows;
    const auto count = CollectPartyMembers(party, rows);
    protocol::PartyRosterFrame packet;
    const auto size = protocol::EncodePartyRoster(rows.data(), count, packet);
    return size && QueueOutput(recipient, packet.data(), size, true);
}

bool CClientListener::QueuePartyChat(Connection& client, const protocol::ChatMessage& message)
{
    const auto party = parties_.find(client.partyId);
    if (party == parties_.end()) {
        return true;
    }
    const auto packet = protocol::EncodeChat(client.loadedCharacter->name, message);
    return packet.size && QueuePartyPacket(party->second, packet.bytes.data(), packet.size, &client);
}

bool CClientListener::QueuePartyMemberHealth(Connection& client, std::uint32_t maximumHp)
{
    const auto party = parties_.find(client.partyId);
    if (party == parties_.end()) {
        return true;
    }
    const auto health = protocol::EncodePartyMemberHp(client.worldCharacterId,
                                                       client.loadedCharacter->properties.currentHp, maximumHp);
    return QueuePartyPacket(party->second, health.data(), static_cast<DWORD>(health.size()), &client);
}

int CClientListener::MaximumPartyLevel(const Party& party)
{
    int level = 0;
    for (std::size_t i = 0; i < party.count; ++i) {
        const auto member = FindWorldCharacter(party.members[i]);
        if (member) level = (std::max)(level, static_cast<int>(member->loadedCharacter->properties.level));
    }
    return level;
}

bool CClientListener::QueuePartyMemberLevel(Connection& client)
{
    const auto entry = parties_.find(client.partyId);
    if (entry == parties_.end()) return true;
    auto& party = entry->second;
    if (std::find(party.members.begin(), party.members.begin() + party.count, client.worldCharacterId) ==
        party.members.begin() + party.count) return true;
    party.maximumLevel = MaximumPartyLevel(party);
    const auto level = protocol::EncodePartyMemberLevel(client.worldCharacterId, client.loadedCharacter->properties.level);
    return QueuePartyPacket(party, level.data(), static_cast<DWORD>(level.size()), &client);
}

bool CClientListener::QueuePartyPacket(const Party& party, const std::uint8_t* packet, DWORD size,
                                       const Connection* sender)
{
    bool senderQueued = true;
    for (std::size_t i = 0; i < party.count; ++i) {
        const auto member = FindWorldCharacter(party.members[i]);
        if (member && !member->finishAfterWrite) {
            const auto queued = QueueOutput(*member, packet, size, true);
            if (member.get() == sender) {
                senderQueued = queued;
            }
        }
    }
    return senderQueued;
}

bool CClientListener::SchedulePartyTimer(std::uint64_t id)
{
    try {
        return waitLoop_ && waitLoop_->Schedule(partyPositionInterval, [this, id] { OnPartyTimer(id); });
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void CClientListener::OnPartyTimer(std::uint64_t id)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto party = parties_.find(id);
    if (!waitLoop_ || party == parties_.end()) {
        return;
    }

    std::array<protocol::PartyMember, protocol::maxPartyMembers> rows;
    const auto count = CollectPartyMembers(party->second, rows);
    protocol::PartyPositionsFrame packet;
    const auto size = protocol::EncodePartyPositions(rows.data(), count, packet);
    QueuePartyPacket(party->second, packet.data(), size);
    SchedulePartyTimer(id);
}

} // namespace mainsvrt
