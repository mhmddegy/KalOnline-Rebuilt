#pragma once

#include "mainsvrt/net/ClientListener.h"
#include "mainsvrt/protocol/Mailbox.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/PlayerTrade.h"
#include "mainsvrt/world/PrivateShop.h"

#include <array>
#include <deque>
#include <map>
#include <unordered_set>
#include <vector>

namespace mainsvrt {

struct CClientListener::Connection final : CIOCompletionTarget, std::enable_shared_from_this<Connection> {
    enum class Phase {
        AwaitingVersion,
        LoginReady,
        AwaitingAuth,
        AwaitingRoster,
        CharacterSelection,
        CharacterLoading,
        CharacterLoaded,
        WorldEntered,
        SessionClosed
    };

    struct PendingTravel {
        std::uint32_t x = 0;
        std::uint32_t y = 0;
        std::uint8_t map = 0;
        bool offered = false;
    };

    static constexpr DWORD bufferSize = 8000;
    static constexpr std::size_t maxPendingOutput = 0xffff;
    static constexpr std::uint32_t entryProtectionDuration = 10000;

    Connection(CClientListener& listener, SOCKET socket, std::uint32_t sessionId, ClientEndpoint endpoint,
               std::uint64_t acceptanceOrder)
        : listener(listener), socket(socket), sessionId(sessionId), endpoint(endpoint), acceptanceOrder(acceptanceOrder) {}
    ~Connection() { Close(true); }

    void OnCompletion(bool success, DWORD transferred, OVERLAPPED* operation) noexcept override
    {
        const auto keepAlive = shared_from_this();
        listener.OnClientCompletion(*this, success, transferred, operation);
    }

    SOCKET InvalidateSocket() noexcept
    {
        const auto previous = socket;
        socket = INVALID_SOCKET;
        return previous;
    }

    static void CloseSocket(SOCKET handle, bool abortive)
    {
        if (handle != INVALID_SOCKET) {
            if (abortive) {
                const linger immediate{1, 0};
                setsockopt(handle, SOL_SOCKET, SO_LINGER, reinterpret_cast<const char*>(&immediate), sizeof immediate);
            }
            closesocket(handle);
        }
    }

    void Close(bool abortive) { CloseSocket(InvalidateSocket(), abortive); }

    CClientListener& listener;
    SOCKET socket;
    const std::uint32_t sessionId;
    const ClientEndpoint endpoint;
    const std::uint64_t acceptanceOrder;
    OVERLAPPED read = {};
    OVERLAPPED write = {};
    std::array<std::uint8_t, bufferSize> buffer;
    std::deque<std::vector<std::uint8_t>> output;
    std::shared_ptr<CharacterProfile> loadedCharacter;
    std::shared_ptr<PlayerTrade> trade;
    std::vector<PlayerTradeOffer> tradeOffers;
    std::uint32_t tradeFlags = 0;
    PrivateShop privateShop;
    std::vector<SavedDestination> savedDestinations;
    PendingTravel pendingTravel;
    std::map<std::int32_t, std::string> friends;
    std::unordered_map<std::uint32_t, protocol::MailboxReference> mailbox;
    protocol::DeletedCharacterIds deletedCharacters{};
    DWORD used = 0;
    DWORD sent = 0;
    std::size_t pendingOutput = 0;
    std::uint32_t clientTickOffset = 0;
    std::uint32_t accountId = 0;
    std::uint32_t customerId = 0;
    std::uint32_t characterId = 0;
    std::uint32_t worldCharacterId = 0;
    std::uint64_t partyId = 0;
    std::uint32_t guildTrialId = 0;
    bool guildCreationCooldownPending = false;
    std::string guildCreationName;
    std::unordered_set<std::uint32_t> partyInviters;
    std::uint32_t nextChatTick = 0;
    // The original shares this clock with the protection deadline while entryProtected is set.
    std::uint32_t nextAttackAt = 0;
    std::uint32_t revivalDeadline = 0;
    DWORD lastDamageTick = 0;
    std::uint32_t nextHpRecovery = 0;
    std::uint32_t nextMpRecovery = 0;
    std::uint32_t nextRestRecovery = 0;
    std::uint32_t nextCocoonRage = 0;
    std::uint32_t nextItemUse = 0;
    bool sceneAnnounced = false;
    bool entryProtected = false;
    bool savedDestinationPending = false;
    std::uint32_t rosterMutationCharacterId = 0;
    std::uint32_t deferredRestoreCharacterId = 0;
    std::uint32_t loginTime = 0;
    std::uint32_t expiration = 0;
    std::int32_t challenge = 0;
    std::uint8_t receiveRow = 0;
    std::uint8_t sendRow = 0;
    std::uint8_t authType = 0;
    Phase phase = Phase::AwaitingVersion;
    protocol::RosterMutation rosterMutation = protocol::RosterMutation::Delete;
    unsigned missedProbes = 0;
    bool readPending = false;
    bool writePending = false;
    bool initialFrame = true;
    bool admitted = false;
    bool finishAfterWrite = false;
    bool deletedRosterReady = false;
    bool characterCreationPending = false;
};

} // namespace mainsvrt
