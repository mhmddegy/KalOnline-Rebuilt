#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/net/ClientVersion.h"
#include "mainsvrt/peers/AuthPeer.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/protocol/CharacterRoster.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/PairedPvp.h"
#include "mainsvrt/protocol/NpcInteraction.h"
#include "mainsvrt/protocol/WorldEntry.h"
#include "mainsvrt/world/ServiceActors.h"
#include "mainsvrt/world/RewardBoxes.h"

#include <algorithm>
#include <cstring>
#include <ctime>
#include <new>
#include <string>

namespace mainsvrt {
namespace {

constexpr std::uint32_t billingSystemFlag = 0x04;
constexpr std::uint32_t testServerSystemFlag = 0x08;

bool ReadLoginField(std::uint8_t row, const std::uint8_t*& cursor, const std::uint8_t* end,
                    std::size_t limit, std::string& value)
{
    while (cursor != end) {
        const auto character = CClientHandshake::DecodeByte(row, *cursor++);
        if (!character) {
            return true;
        }
        if (value.size() == limit) {
            return false;
        }
        value.push_back(static_cast<char>(character));
    }
    return false;
}

bool ValidAccount(const std::string& name, bool testServer)
{
    if (name.empty()) {
        return false;
    }
    for (std::size_t i = 0; i < name.size(); ++i) {
        const auto character = static_cast<unsigned char>(name[i]);
        if (character >= 0x80) {
            if (++i == name.size() || (testServer && static_cast<unsigned char>(name[i]) < 0x80)) {
                return false;
            }
        } else if (testServer) {
            if (character <= ' ' || std::strchr("',\"", character)) {
                return false;
            }
        } else if (!((character >= '0' && character <= '9') ||
                     (character >= 'A' && character <= 'Z') ||
                     (character >= 'a' && character <= 'z') ||
                     std::strchr("_<>", character))) {
            return false;
        }
    }
    return true;
}

} // namespace

bool CClientListener::DispatchClientPacket(Connection& client, std::uint8_t row,
                                           const std::uint8_t* frame, std::size_t size)
{
    const auto opcode = CClientHandshake::DecodeByte(row, frame[2]);
    const auto* payload = frame + 3;
    using Phase = Connection::Phase;

    if (size == 7 && client.initialFrame && opcode == protocol::client_to_main::connect) {
        client.clientTickOffset = CClientHandshake::DecodeDword(row, payload) - GetTickCount();
        const auto greeting = CClientHandshake::MakeGreeting(config_, serverStarted_, random_);
        if (!QueueOutput(client, greeting.bytes.data(), static_cast<DWORD>(greeting.bytes.size()))) {
            return false;
        }
        client.receiveRow = greeting.row;
        client.sendRow = greeting.row;
        client.challenge = greeting.challenge;
        return true;
    }
    if (size == 8 && opcode == protocol::client_to_main::version && client.sendRow &&
        (client.phase == Phase::AwaitingVersion || client.phase == Phase::LoginReady)) {
        if (!CClientHandshake::DecodeByte(row, payload[0])) {
            return false;
        }
        const auto version = CClientHandshake::DecodeDword(row, payload + 1);
        if (MatchesClientVersion(client.challenge, version, ProtocolSeed())) {
            client.phase = Phase::LoginReady;
            return true;
        }
        const auto reply = CClientHandshake::MakeCloseReply(client.sendRow, CClientHandshake::CloseReason::Version);
        if (!QueueOutput(client, reply.data(), static_cast<DWORD>(reply.size()))) {
            return false;
        }
        client.phase = Phase::SessionClosed;
        return true;
    }
    if (opcode == protocol::client_to_main::keepalive && size == 7) {
        return HandleKeepaliveReply(client, CClientHandshake::DecodeDword(row, payload));
    }
    // Original 494F9E checks the login state mask independently of opcode 9;
    // a successful version request does not set a prerequisite state bit.
    if (opcode == protocol::client_to_main::login &&
        (client.phase == Phase::AwaitingVersion || client.phase == Phase::LoginReady) && sessionsEnabled_) {
        return HandleLogin(client, row, payload, frame + size);
    }
    if (client.phase == Phase::CharacterSelection && !client.characterCreationPending) {
        if (opcode == protocol::client_to_main::createCharacter) {
            return HandleCharacterCreation(client, row, payload, size - 3);
        }
        // The original scans PID and GID only. The Rework client appends a third DWORD.
        if (opcode == protocol::client_to_main::selectCharacter && size >= 11 &&
            !client.rosterMutationCharacterId && !client.deferredRestoreCharacterId) {
            return HandleCharacterSelection(client, row, payload);
        }
        if (size == 7 && (opcode == protocol::client_to_main::deleteCharacter ||
                          opcode == protocol::client_to_main::restoreCharacter)) {
            const auto operation = opcode == protocol::client_to_main::deleteCharacter ?
                protocol::RosterMutation::Delete : protocol::RosterMutation::Restore;
            return HandleRosterMutation(client, operation, CClientHandshake::DecodeDword(row, payload));
        }
    }
    if (opcode == protocol::client_to_main::enterWorld && client.phase == Phase::CharacterLoaded) {
        return HandleWorldEntry(client, row, payload, size - 3);
    }
    if (client.phase != Phase::WorldEntered) {
        return true;
    }

    switch (opcode) {
    case protocol::client_to_main::requestPlayerRename:
        return HandlePlayerRename(client,row,payload,size-3);
    case protocol::client_to_main::requestGuildRename:
        return HandleGuildRename(client,row,payload,size-3);
    case protocol::client_to_main::processEvent:
        return HandleClientEvent(client,row,payload,size-3);
    case protocol::client_to_main::playMora:
        return HandleMoraRequest(client,row,payload,size-3);
    case protocol::client_to_main::smallRewardBox:
        return HandleRewardBoxRequest(client,row,payload,size-3,RewardBoxKind::Small);
    case protocol::client_to_main::largeRewardBox:
        return HandleRewardBoxRequest(client,row,payload,size-3,RewardBoxKind::Large);
    case protocol::client_to_main::requestItemEnforceMix:
        return HandleItemEnforceMix(client,row,payload,size-3);
    case protocol::client_to_main::requestCooking:
        return HandleCookingRequest(client,row,payload,size-3);
    case protocol::client_to_main::cancelCooking:
        return CancelCooking(client);
    case protocol::client_to_main::requestPairedPvp: {
        std::uint32_t actorId=0;
        return !protocol::DecodePairedPvpRequest(row,payload,size-3,actorId) || HandlePairedPvpRequest(client,actorId);
    }
    case protocol::client_to_main::answerPairedPvp: {
        std::uint32_t actorId=0;std::uint8_t answer=0;
        return !protocol::DecodePairedPvpAnswer(row,payload,size-3,answer,actorId) || HandlePairedPvpAnswer(client,answer,actorId);
    }
    case protocol::client_to_main::guild:
        return HandleGuildRequest(client, row, payload, size - 3);
    case protocol::client_to_main::move:
    case protocol::client_to_main::finishMove:
        return HandleMovement(client, row, payload, size - 3, opcode == protocol::client_to_main::finishMove);
    case protocol::client_to_main::attack:
        return HandleNormalAttack(client, row, payload, size - 3);
    case protocol::client_to_main::quest:
        return HandleQuestRequest(client, row, payload, size - 3);
    case protocol::client_to_main::requestTrade:
        return HandleTradeRequest(client, row, payload, size - 3);
    case protocol::client_to_main::answerTrade:
        return HandleTradeAnswer(client, row, payload, size - 3);
    case protocol::client_to_main::stageTradeItems:
        return HandleTradeOffers(client, row, payload, size - 3);
    case protocol::client_to_main::cancelTrade:
        return CancelTrade(client, true);
    case protocol::client_to_main::confirmTrade:
        return HandleTradeConfirmation(client);
    case protocol::client_to_main::interactNpc:
    case protocol::client_to_main::npcTaxQuote:
    {
        if (client.loadedCharacter->knockedOut) {
            return true;
        }
        std::uint32_t actorId = 0;
        return !protocol::DecodeNpcActorRequest(row, payload, size - 3, actorId) ||
            HandleNpcInteraction(client, actorId, opcode == protocol::client_to_main::npcTaxQuote);
    }
    case protocol::client_to_main::requestNpcAction: {
        std::uint32_t actorId = 0;
        return !protocol::DecodeNpcActionRequest(row, payload, size - 3, actorId) || HandleNpcAction(client, actorId);
    }
    case protocol::client_to_main::buyNpcItems:
        return client.loadedCharacter->knockedOut || HandleNpcBuy(client, row, payload, size - 3);
    case protocol::client_to_main::sellNpcItems:
        return client.loadedCharacter->knockedOut || HandleNpcSale(client, row, payload, size - 3);
    case protocol::client_to_main::useSkill:
        return HandleActiveSkill(client, row, payload, size - 3);
    case protocol::client_to_main::prepareSkill:
        return HandleSkillPreparation(client, row, payload, size - 3);
    case protocol::client_to_main::chat:
        return HandleChat(client, row, payload, size - 3);
    case protocol::client_to_main::announceActorAction:
    case protocol::client_to_main::relayClaimedAction:
        return HandleActionRelay(client, opcode, row, payload, size - 3);
    case protocol::client_to_main::setResting:
        return size < 4 || SetResting(client, CClientHandshake::DecodeByte(row, payload[0]));
    case protocol::client_to_main::respondLinkedRevival:
        return HandleLinkedRevival(client,row,payload,size-3);
    case protocol::client_to_main::setPlayerStateFlag: {
        if (size < 4) return true;
        constexpr auto mask = character_state::clientStateFlag;
        const bool requested = CClientHandshake::DecodeByte(row,payload[0]) != 0;
        const bool active = (GeneralState(client) & mask) != 0;
        return requested == active || SetGeneralState(client,mask,requested);
    }
    case protocol::client_to_main::buyPaidDeathBuff:
        return HandlePaidDeathBuffPurchase(client,row,payload,size-3);
    case protocol::client_to_main::setCocoonTransformation:
        return HandleCocoonTransformation(client, row, payload, size - 3);
    case protocol::client_to_main::useCocoonSkill:
        return HandleCocoonSkill(client, row, payload, size - 3);
    case protocol::client_to_main::acknowledgeTravel:
        return HandleTravelAcknowledgment(client, row, payload, size - 3);
    case protocol::client_to_main::restartCharacter:
        return size != 4 || HandleCharacterRestart(client, row, payload[0]);
    case protocol::client_to_main::gameExit:
        return size != 3 || QueueExitPermission(client, protocol::main_to_client::exitPermission);
    case protocol::client_to_main::changeSpecialty:
        return HandleSpecialtyChange(client,row,payload,size-3);
    case protocol::client_to_main::resetSkills:
        return HandleSkillReset(client,true,row,payload,size-3);
    case protocol::client_to_main::removeSkill:
        return HandleSkillReset(client,false,row,payload,size-3);
    case protocol::client_to_main::statRespec:
        return HandleStatRespec(client);
    case protocol::client_to_main::allocatePropertyPoint:
        return size < 4 || HandlePropertyAllocation(client, CClientHandshake::DecodeByte(row, payload[0]));
    case protocol::client_to_main::useItem:
        return size < 3 + sizeof(std::uint32_t) || HandleItemUse(client, CClientHandshake::DecodeDword(row, payload));
    case protocol::client_to_main::pickupItem:
        return client.loadedCharacter->knockedOut || HandleGroundItemPickup(client, row, payload, size - 3);
    case protocol::client_to_main::destroyItem:
        return HandleItemDestruction(client, row, payload, size - 3);
    case protocol::client_to_main::equipmentOperation:
        return HandleEquipmentOperation(client, row, payload, size - 3);
    case protocol::client_to_main::applyItemToItem:
        return HandleItemTargetOperation(client, row, payload, size - 3);
    case protocol::client_to_main::dropItem:
        return client.loadedCharacter->knockedOut || HandleItemDrop(client, row, payload, size - 3);
    case protocol::client_to_main::revive:
        return HandleRevivalRequest(client);
    case protocol::client_to_main::selectRevivalPoint:
        return HandleRevivalPointSelection(client, row, payload, size - 3);
    case protocol::client_to_main::editPrivateShop:
        return HandlePrivateShopEdit(client, row, payload, size - 3);
    case protocol::client_to_main::openPrivateShop:
        return SetPrivateShopOpen(client, size > 3 ? CClientHandshake::DecodeByte(row, payload[0]) : 0);
    case protocol::client_to_main::queryPrivateShop:
        return HandlePrivateShopQuery(client, row, payload, size - 3);
    case protocol::client_to_main::buyPrivateShopItems:
        return HandlePrivateShopPurchase(client, row, payload, size - 3);
    case protocol::client_to_main::putOnItem:
    case protocol::client_to_main::putOffItem:
        return size < 3 + sizeof(std::uint32_t) || HandleEquipment(client,
            CClientHandshake::DecodeDword(row, payload), opcode == protocol::client_to_main::putOnItem);
    case protocol::client_to_main::learnSkill:
    case protocol::client_to_main::upgradeSkill:
        return size < 4 || HandleSkillProgression(client, CClientHandshake::DecodeByte(row, payload[0]),
                                                   opcode == protocol::client_to_main::upgradeSkill);
    case protocol::client_to_main::inviteParty:
        return size < 3 + sizeof(std::uint32_t) || HandlePartyInvitation(client, CClientHandshake::DecodeDword(row, payload));
    case protocol::client_to_main::answerParty:
        return HandlePartyAnswer(client, row, payload, size - 3);
    case protocol::client_to_main::leaveParty:
        return LeaveParty(client);
    case protocol::client_to_main::removePartyMember:
        return size < 3 + sizeof(std::uint32_t) ||
               HandlePartyMemberRemoval(client, CClientHandshake::DecodeDword(row, payload));
    case protocol::client_to_main::depositStorageItem:
    case protocol::client_to_main::withdrawStorageItem:
        return HandleStorageTransfer(client, row, payload, size - 3, opcode == protocol::client_to_main::withdrawStorageItem);
    case protocol::client_to_main::storageInfo:
        return QueueStorageSnapshot(client);
    case protocol::client_to_main::bulletin:
        return size != 3 || QueueBulletin(client);
    case protocol::client_to_main::shortcut:
        if (size >= 4) {
            HandleShortcutRequest(client, row, payload, size - 3);
        }
        return true;
    case protocol::client_to_main::editSavedDestination:
        return HandleSavedDestinationEdit(client, row, payload, size - 3);
    case protocol::client_to_main::friends:
        return size < 4 || HandleFriendRequest(client, row, payload, size - 3);
    case protocol::client_to_main::mentoring:
        return HandleMentoringRequest(client, row, payload, size - 3);
    case protocol::client_to_main::mailbox:
        return size < 4 || HandleMailboxRequest(client, row, payload, size - 3);
    default:
        return true;
    }
}

void CClientListener::EnableSessions()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    sessionsEnabled_ = true;
}

void CClientListener::OnAuthLogin(const AuthLoginResult& result)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto found = clients_.find(result.sessionId);
    if (found == clients_.end() || found->second->socket == INVALID_SOCKET) {
        if (result.answer == protocol::login_result::accepted && result.accountId) {
            auth_.Logout({result.sessionId, result.accountId, {}, result.authType, result.customerId, 0, 0,
                          protocol::logout_reason::loginAbandoned});
        }
        return;
    }
    const auto owner = found->second;
    auto& client = *owner;
    if (client.phase != Connection::Phase::AwaitingAuth) {
        return;
    }
    if (result.answer != protocol::login_result::accepted || !result.accountId) {
        client.phase = Connection::Phase::LoginReady;
        const auto answer = result.answer >= protocol::login_result::invalidAccount &&
            result.answer <= protocol::login_result::tryLater ? result.answer : protocol::login_result::error;
        if (!QueueLoginAnswer(client, answer)) {
            Retire(client);
        }
        return;
    }
    client.accountId = result.accountId;
    client.customerId = result.customerId;
    client.authType = result.authType;
    client.expiration = result.expiration;
    client.loginTime = static_cast<std::uint32_t>(std::time(nullptr));
    if (!RefreshCharacterRoster(client)) {
        Retire(client);
    }
}

void CClientListener::OnAuthUnavailable()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    for (auto entry = clients_.begin(); entry != clients_.end();) {
        const auto owner = (entry++)->second;
        auto& client = *owner;
        if (client.socket == INVALID_SOCKET || client.phase != Connection::Phase::AwaitingAuth) {
            continue;
        }
        client.phase = Connection::Phase::LoginReady;
        if (!QueueLoginAnswer(client, protocol::login_result::error)) {
            Retire(client);
        }
    }
}

void CClientListener::OnAuthRegistered()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (socket_ == INVALID_SOCKET) {
        return;
    }

    std::vector<const Connection*> accounts;
    try {
        for (const auto& entry : clients_) {
            const auto* client = entry.second.get();
            if (client->socket != INVALID_SOCKET && client->accountId) {
                accounts.push_back(client);
            }
        }
    } catch (const std::bad_alloc&) {
        return;
    }
    std::sort(accounts.begin(), accounts.end(), [](const Connection* left, const Connection* right) {
        return left->acceptanceOrder < right->acceptanceOrder;
    });
    for (const auto* client : accounts) {
        auth_.Relogin({client->sessionId, client->accountId, client->endpoint, client->authType, client->expiration});
    }
}

void CClientListener::OnDbCharacterRoster(const DbCharacterRoster& roster)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto found = clients_.find(roster.sessionId);
    if (found == clients_.end() || found->second->socket == INVALID_SOCKET) {
        return;
    }
    const auto owner = found->second;
    auto& client = *owner;
    const bool awaitingRoster = client.phase == Connection::Phase::AwaitingRoster;
    if (!awaitingRoster && !(roster.deleted && (client.phase == Connection::Phase::CharacterSelection ||
                                               client.phase == Connection::Phase::CharacterLoading ||
                                               client.phase == Connection::Phase::CharacterLoaded ||
                                               client.phase == Connection::Phase::WorldEntered))) {
        return;
    }
    std::array<std::uint8_t, Connection::bufferSize> packet;
    const auto size = protocol::EncodeClientRoster(roster, client.authType, client.expiration, packet.data(), packet.size());
    if (!size) {
        Retire(client);
        return;
    }
    if (roster.deleted) {
        const bool valid = protocol::DecodeDeletedCharacterIds(roster.records, roster.size, roster.count,
                                                                client.deletedCharacters);
        // The sibling sends the active roster first for each refresh. An earlier deleted roster may still be in flight.
        client.deletedRosterReady = valid && !awaitingRoster;
        if (!valid) {
            client.deletedCharacters.fill(0);
            if (client.deferredRestoreCharacterId) {
                client.deferredRestoreCharacterId = 0;
                if (!QueueRestoreResult(client, protocol::character_restore_result::notFound)) {
                    Retire(client);
                }
            }
            return;
        }
    }
    if (!roster.deleted && config_.country == 1 && (config_.systemFlags & billingSystemFlag)) {
        const auto billing = protocol::EncodeBillingInfo(client.authType, client.expiration);
        if (!QueueOutput(client, billing.data(), static_cast<DWORD>(billing.size()), true)) {
            Retire(client);
            return;
        }
    }
    if (!roster.deleted) {
        client.phase = Connection::Phase::CharacterSelection;
    }
    if (!QueueOutput(client, packet.data(), size, true)) {
        Retire(client);
        return;
    }
    if (client.phase == Connection::Phase::CharacterSelection && client.deletedRosterReady &&
        client.deferredRestoreCharacterId) {
        const auto characterId = client.deferredRestoreCharacterId;
        client.deferredRestoreCharacterId = 0;
        if (!HandleRosterMutation(client, protocol::RosterMutation::Restore, characterId)) {
            Retire(client);
        }
    }
}

bool CClientListener::HandleLogin(Connection& client, std::uint8_t row,
                                  const std::uint8_t* data, const std::uint8_t* end)
{
    const bool testServer = (config_.systemFlags & testServerSystemFlag) != 0;
    try {
        std::string account;
        std::string password;
        if (!ReadLoginField(row, data, end, 16, account) ||
            !ReadLoginField(row, data, end, testServer ? 8 : 16, password) || data != end) {
            return QueueLoginAnswer(client, protocol::login_result::error);
        }
        if (!ValidAccount(account, testServer)) {
            return QueueLoginAnswer(client, protocol::login_result::invalidAccount);
        }
        if (testServer && password.empty()) {
            return QueueLoginAnswer(client, protocol::login_result::invalidPassword);
        }
        if (!auth_.RequestLogin(client.sessionId, account, password, client.endpoint)) {
            return QueueLoginAnswer(client, protocol::login_result::error);
        }
    } catch (const std::bad_alloc&) {
        return false;
    }
    client.phase = Connection::Phase::AwaitingAuth;
    return true;
}

bool CClientListener::QueueLoginAnswer(Connection& client, std::uint8_t answer)
{
    const std::uint8_t packet[] = {4, 0, protocol::main_to_client::loginAnswer, answer};
    return QueueOutput(client, packet, sizeof packet, true);
}

bool CClientListener::ReturnToCharacterSelection(Connection& client, std::uint8_t message)
{
    const std::uint8_t packet[] = {4, 0, protocol::main_to_client::message, message};
    ReleaseCharacter(client);
    client.phase = Connection::Phase::CharacterSelection;
    return QueueOutput(client, packet, sizeof packet, true);
}

std::uint32_t CClientListener::AllocateWorldId()
{
    const auto lastActorId = serviceActors_.LastActorId();
    nextWorldId_ = (std::max)(nextWorldId_, lastActorId);
    do {
        ++nextWorldId_;
    } while (nextWorldId_ <= lastActorId || worldCharacterSessions_.count(nextWorldId_) ||
             world_.FindMonster(nextWorldId_) || world_.FindGroundItem(nextWorldId_));
    return nextWorldId_;
}

bool CClientListener::RegisterCharacterIdentity(Connection& client)
{
    const auto id = AllocateWorldId();
    try {
        worldCharacterSessions_.emplace(id, client.sessionId);
        client.worldCharacterId = id;
    } catch (const std::bad_alloc&) {
        return false;
    }
    return true;
}

std::shared_ptr<CClientListener::Connection> CClientListener::FindWorldCharacter(std::uint32_t worldId) const
{
    const auto session = worldCharacterSessions_.find(worldId);
    if (session == worldCharacterSessions_.end()) {
        return {};
    }
    const auto found = clients_.find(session->second);
    if (found == clients_.end() || found->second->phase != Connection::Phase::WorldEntered ||
        found->second->socket == INVALID_SOCKET) {
        return {};
    }
    return found->second;
}

std::shared_ptr<CClientListener::Connection> CClientListener::FindRegisteredCharacter(std::uint32_t worldId) const
{
    const auto session = worldCharacterSessions_.find(worldId);
    if (session == worldCharacterSessions_.end()) return {};
    const auto found = clients_.find(session->second);
    if (found == clients_.end() || !found->second->loadedCharacter || found->second->socket == INVALID_SOCKET)
        return {};
    return found->second;
}

bool CClientListener::HandleWorldEntry(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                       std::size_t size)
{
    protocol::WorldEntryRequest request{};
    if (!protocol::DecodeWorldEntry(row, data, size, request)) {
        return true;
    }
    if (!request.accepted) {
        const auto reply = CClientHandshake::MakeCloseReply(client.sendRow, CClientHandshake::CloseReason::WorldEntryDeclined);
        const bool queued = QueueOutput(client, reply.data(), static_cast<DWORD>(reply.size()));
        LogoutClient(client);
        client.phase = Connection::Phase::SessionClosed;
        return queued;
    }

    auto& properties = client.loadedCharacter->properties;
    if (!client.worldCharacterId) return false;
    if (!world_.Place(client.worldCharacterId, properties.map, properties.x, properties.y)) {
        return ReturnToCharacterSelection(client, protocol::client_message::characterLoadFailed);
    }
    if (!properties.z) {
        properties.z = request.z;
    }
    if (!QueueWorldScene(client)) {
        return false;
    }
    client.phase = Connection::Phase::WorldEntered;
    const std::uint8_t ack[] = {4, 0, protocol::main_to_client::worldEntered,
                               protocol::WorldEntryBillingFlag(config_.country, client.customerId)};
    if (!QueueOutput(client, ack, sizeof ack, true)) {
        return false;
    }
    if (!client.loadedCharacter->knockedOut) {
        client.entryProtected = true;
        client.nextAttackAt = tickSource_() + Connection::entryProtectionDuration;
    }
    RequestSavedDestinations(client);
    RequestFriendRoster(client);
    RequestMailboxList(client);
    return true;
}

} // namespace mainsvrt
