#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/protocol/Friends.h"
#include "mainsvrt/system/Log.h"

#include <new>

namespace mainsvrt {

void CClientListener::RequestFriendRoster(const Connection& client)
{
    if (config_.systemFlags & protocol::system_flag::friends) {
        database_.RequestFriendRoster(client.characterId);
    }
}

bool CClientListener::HandleFriendRequest(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (!(config_.systemFlags & protocol::system_flag::friends)) {
        return true;
    }
    const auto mode = CClientHandshake::DecodeByte(row, data[0]);
    if (mode == protocol::client_to_main::friend_mode::presence) {
        return QueueFriendPresence(client);
    }
    if (mode == protocol::client_to_main::friend_mode::add) {
        return AddFriendByName(client, row, data + 1, size - 1);
    }
    protocol::FriendRemovals requested{};
    if (mode != protocol::client_to_main::friend_mode::remove ||
        !protocol::DecodeFriendRemoval(row, data + 1, size - 1, requested)) {
        return true;
    }
    protocol::FriendRemovals removed{};
    for (std::size_t index = 0; index < requested.count; ++index) {
        const auto id = requested.ids[index];
        if (client.friends.erase(static_cast<std::int32_t>(id))) {
            removed.ids[removed.count++] = id;
        }
    }
    if (!removed.count) {
        return true;
    }
    database_.RemoveFriends(client.characterId, removed);
    std::array<std::uint8_t, protocol::maxFriendRemovalNoticeSize> packet;
    const auto replySize = protocol::EncodeFriendRemovalNotice(removed, packet.data(), packet.size());
    return replySize && QueueOutput(client, packet.data(), replySize, true);
}

bool CClientListener::QueueFriendPresence(Connection& client)
{
    if (client.friends.empty()) {
        return true;
    }
    std::vector<protocol::FriendPresence> entries;
    try {
        entries.reserve(client.friends.size());
        for (const auto& entry : client.friends) {
            const auto characterId = static_cast<std::uint32_t>(entry.first);
            entries.push_back({characterId, loadedCharacterSessions_.count(characterId) != 0});
        }
    } catch (const std::bad_alloc&) {
        return false;
    }
    std::array<std::uint8_t, protocol::maxFriendPresencePacketSize> packet;
    const auto size = protocol::EncodeFriendPresence(entries, packet.data(), packet.size());
    return size && QueueOutput(client, packet.data(), size, true);
}

bool CClientListener::AddFriendByName(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    protocol::FriendRecord entry{};
    if (!protocol::DecodeFriendName(row, data, size, entry.name) || client.loadedCharacter->name == entry.name) {
        return true;
    }
    if (const auto owner = FindLoadedCharacterByName(entry.name.c_str())) {
        entry.characterId = owner->characterId;
        return CompleteFriendAdd(client, entry, true);
    }
    database_.LookupFriend(client.characterId, entry.name);
    return true;
}

bool CClientListener::CompleteFriendAdd(Connection& client, const protocol::FriendRecord& entry, bool online)
{
    std::array<std::uint8_t, protocol::maxFriendAddPacketSize> packet;
    auto result = protocol::main_to_client::friend_add_notice::missing;
    if (entry.characterId) {
        if (client.friends.size() >= protocol::maxFriendRows) {
            result = protocol::main_to_client::friend_add_notice::full;
        } else {
            try {
                if (client.friends.emplace(static_cast<std::int32_t>(entry.characterId), entry.name).second) {
                    database_.AddFriend(client.characterId, entry);
                    const auto size = protocol::EncodeFriendAdded(entry, online, packet.data(), packet.size());
                    return size && QueueOutput(client, packet.data(), size, true);
                }
            } catch (const std::bad_alloc&) {
                return false;
            }
            result = protocol::main_to_client::friend_add_notice::duplicate;
        }
    }
    const auto size = protocol::EncodeFriendAddResult(result, entry.name, packet.data(), packet.size());
    return size && QueueOutput(client, packet.data(), size, true);
}

void CClientListener::OnDbFriendLookup(const DbFriendLookup& result)
{
    protocol::FriendRecord entry{};
    if (!protocol::DecodeFriendLookup(result.payload, result.size, entry)) {
        return;
    }
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindLoadedCharacter(result.characterId);
    if (owner) {
        const bool online = entry.characterId && FindLoadedCharacterByName(entry.name.c_str());
        if (!CompleteFriendAdd(*owner, entry, online)) {
            Retire(*owner);
        }
    }
}

void CClientListener::OnDbFriendRoster(const DbFriendRoster& result)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindLoadedCharacter(result.characterId);
    if (!owner) {
        return;
    }
    auto& client = *owner;
    if (!result.count) {
        log_.Add(CLog::Error, "byCount <= 0 at FRD_M_LOAD  PID(%d) UID(%d) Count(%d) ",
                 static_cast<int>(result.characterId), static_cast<int>(client.accountId), 0);
        return;
    }
    std::vector<protocol::FriendRecord> roster;
    if (!protocol::DecodeFriendRoster(result.rows, result.size, result.count, roster)) {
        return;
    }

    try {
        auto updated = client.friends;
        for (const auto& entry : roster) {
            const char* error = nullptr;
            const auto id = static_cast<std::int32_t>(entry.characterId);
            if (updated.size() >= protocol::maxFriendRows) {
                error = "m_mapFrd.size() < MAX_FRD at FRD_M_LOAD  (%d, %s)  PID(%d) UID(%d)  ";
            } else if (!updated.emplace(id, entry.name).second) {
                error = "!r.second at FRD_M_LOAD  (%d, %s)  PID(%d) UID(%d)  ";
            }
            if (error) {
                log_.Add(CLog::Error, error, static_cast<int>(id), entry.name.c_str(),
                         static_cast<int>(result.characterId), static_cast<int>(client.accountId));
                if (!CloseSession(client, CClientHandshake::CloseReason::InvalidFriendRoster,
                                  protocol::logout_reason::invalidFriendRoster)) {
                    Retire(client);
                }
                return;
            }
        }
        client.friends.swap(updated);
    } catch (const std::bad_alloc&) {
        return;
    }
    std::array<std::uint8_t, protocol::maxFriendRosterPacketSize> packet;
    const auto size = protocol::EncodeFriendRoster(roster, packet.data(), packet.size());
    if (!size || !QueueOutput(client, packet.data(), size, true)) {
        Retire(client);
    }
}

} // namespace mainsvrt
