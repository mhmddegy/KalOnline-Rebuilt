#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/protocol/SavedDestinations.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/WorldMaps.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <new>
#include <utility>

namespace mainsvrt {
namespace {

constexpr std::uint32_t savedDestinationBlockedAttributes = 0x00120000;
constexpr std::uint16_t primaryDestinationItem = 509;
constexpr std::uint16_t fallbackDestinationItem = 510;
constexpr std::uint16_t primaryTravelItem = 511;
constexpr std::uint16_t fallbackTravelItem = 512;

bool InRestrictedDestinationArea(const CharacterProperties& position)
{
    const auto x = static_cast<std::int32_t>(position.x);
    const auto y = static_cast<std::int32_t>(position.y);
    return x > 17000 && x < 23000 && y > 64000 && y < 70000;
}

auto FindDestination(std::vector<SavedDestination>& destinations, const std::string& name)
{
    return std::find_if(destinations.begin(), destinations.end(),
                        [&](const SavedDestination& destination) { return destination.name == name; });
}

auto FindDestinationItem(std::vector<protocol::InventoryItem>& inventory, std::uint16_t primary, std::uint16_t fallback)
{
    const auto findItem = [&](std::uint16_t index) {
        return std::find_if(inventory.begin(), inventory.end(), [&](const protocol::InventoryItem& candidate) {
            return candidate.SupportsGenericItemOperations() && candidate.index == index && !candidate.currency && candidate.stackable &&
                static_cast<std::int32_t>(candidate.quantity) > 0;
        });
    };
    const auto item = findItem(primary);
    return item != inventory.end() ? item : findItem(fallback);
}

auto ApplyDestinationItemDebit(std::vector<protocol::InventoryItem>& inventory,
                               std::vector<protocol::InventoryItem>::iterator item)
{
    const auto quantity = --item->quantity;
    const auto notice = protocol::EncodeItemQuantityNotice(item->id, quantity, protocol::item_reason::saveDestination);
    if (!quantity) {
        inventory.erase(item);
    }
    return notice;
}

} // namespace

void CClientListener::RequestSavedDestinations(Connection& client)
{
    client.savedDestinationPending = client.worldCharacterId &&
        database_.RequestSavedDestinations(client.worldCharacterId, client.characterId);
}

bool CClientListener::HandleSavedDestinationEdit(Connection& client, std::uint8_t row,
                                                 const std::uint8_t* data, std::size_t size)
{
    const auto queueResult = [&](std::uint8_t result) {
        const std::uint8_t packet[] = {5, 0, protocol::main_to_client::messageWithValue,
                                      protocol::client_message::savedDestination, result};
        return QueueOutput(client, packet, sizeof packet, true);
    };
    protocol::SavedDestinationEdit edit{};
    const auto status = protocol::DecodeSavedDestinationEdit(row, data, size, config_.country, edit);
    if (status == protocol::SavedDestinationEditRead::Ignored) {
        return true;
    }
    if (status == protocol::SavedDestinationEditRead::InvalidName) {
        return queueResult(protocol::saved_destination_result::invalidName);
    }
    auto& destinations = client.savedDestinations;
    if (edit.mode == protocol::SavedDestinationEditMode::Create) {
        const auto& position = client.loadedCharacter->properties;
        if (!maps_.IsTileAvailable(position.map, position.x, position.y, savedDestinationBlockedAttributes) ||
            InRestrictedDestinationArea(position)) {
            return queueResult(protocol::saved_destination_result::invalidLocation);
        }
        if (FindDestination(destinations, edit.currentName) != destinations.end()) {
            return queueResult(protocol::saved_destination_result::duplicateName);
        }
        return CreateSavedDestination(client, std::move(edit.currentName));
    }

    const bool rename = edit.mode == protocol::SavedDestinationEditMode::Rename;
    if (rename && FindDestination(destinations, edit.newName) != destinations.end()) {
        return queueResult(protocol::saved_destination_result::duplicateName);
    }
    const auto current = FindDestination(destinations, edit.currentName);
    if (edit.mode == protocol::SavedDestinationEditMode::Travel) {
        return current == destinations.end() || InRestrictedDestinationArea(client.loadedCharacter->properties) ||
            OfferSavedDestinationTravel(client, *current);
    }
    if (current == destinations.end() || !database_.EditSavedDestination(client.characterId, edit)) {
        return true;
    }
    if (rename) {
        current->name = std::move(edit.newName);
    } else {
        destinations.erase(current);
    }
    return true;
}

bool CClientListener::CreateSavedDestination(Connection& client, std::string name)
{
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    const auto item = FindDestinationItem(inventory, primaryDestinationItem, fallbackDestinationItem);
    if (item == inventory.end()) {
        return true;
    }

    auto& destinations = client.savedDestinations;
    const auto& position = profile.properties;
    try {
        destinations.push_back({std::move(name), position.map, position.x, position.y, position.z});
    } catch (const std::bad_alloc&) {
        return false;
    }
    if (!database_.CreateSavedDestination(client.characterId, destinations.back(), &*item)) {
        destinations.pop_back();
        return true;
    }
    const auto notice = ApplyDestinationItemDebit(inventory, item);
    return QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true);
}

bool CClientListener::OfferSavedDestinationTravel(Connection& client, const SavedDestination& destination)
{
    auto& inventory = client.loadedCharacter->inventory;
    const auto item = FindDestinationItem(inventory, primaryTravelItem, fallbackTravelItem);
    if (item == inventory.end() ||
        !database_.PersistStackConsumption(client.characterId, *item, protocol::item_reason::saveDestination)) {
        return true;
    }
    const auto notice = ApplyDestinationItemDebit(inventory, item);
    if (!QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true)) {
        return false;
    }

    return QueueTravelOffer(client, destination);
}

bool CClientListener::QueueTravelOffer(Connection& client, const SavedDestination& destination)
{
    if (!maps_.ContainsPosition(destination.map, destination.x, destination.y)) {
        return true;
    }
    client.pendingTravel = {destination.x, destination.y, destination.map, true};
    const auto offer = protocol::EncodeTravelOffer(destination);
    return QueueOutput(client, offer.data(), static_cast<DWORD>(offer.size()), true) && QueueMapState(client);
}

bool CClientListener::HandleTravelAcknowledgment(Connection& client, std::uint8_t row,
                                                 const std::uint8_t* data, std::size_t size)
{
    const auto target = client.pendingTravel;
    protocol::TravelAcknowledgment acknowledgment{};
    if (!target.offered || !protocol::DecodeTravelAcknowledgment(row, data, size, acknowledgment) ||
        !acknowledgment.accepted || !world_.Move(client.worldCharacterId, target.map, target.x, target.y)) {
        return true;
    }

    auto& profile = *client.loadedCharacter;
    auto& position = profile.properties;
    BroadcastPlayerRemoval(client.worldCharacterId, position.x, position.y);
    bool stateQueued = true;
    if (profile.revivalPending) {
        profile.knockedOut = false;
        profile.revivalPending = false;
        const auto generalState = GeneralState(client);
        const auto state = protocol::EncodePlayerState(client.worldCharacterId, generalState);
        stateQueued = QueueOutput(client, state.data(), static_cast<DWORD>(state.size()), true);
    }
    profile.generalState &= ~character_state::portal;
    position.map = target.map;
    position.x = target.x;
    position.y = target.y;
    position.z = acknowledgment.z;
    // 45CE50 retains its valid target: a later positive ACK relocates again and applies its Z.
    return QueueVisibleScene(client) && stateQueued;
}

void CClientListener::OnDbSavedDestinations(DbSavedDestinations result)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindWorldCharacter(result.requestId);
    if (!owner || !owner->savedDestinationPending) {
        return;
    }
    auto& client = *owner;
    client.savedDestinationPending = false;
    if (result.entries.empty() || result.entries.size() > (std::numeric_limits<std::uint8_t>::max)()) {
        return;
    }

    std::array<std::uint8_t, Connection::bufferSize> packet;
    DWORD size = 4;
    for (const auto& destination : result.entries) {
        const auto bytes = destination.name.size() + 1;
        if (bytes > packet.size() - size) {
            return;
        }
        std::memcpy(packet.data() + size, destination.name.c_str(), bytes);
        size += static_cast<DWORD>(bytes);
    }
    protocol::WriteU16(packet.data(), static_cast<std::uint16_t>(size));
    packet[2] = protocol::main_to_client::savedDestinations;
    packet[3] = static_cast<std::uint8_t>(result.entries.size());
    auto& destinations = client.savedDestinations;
    try {
        destinations.reserve(destinations.size() + result.entries.size());
    } catch (const std::bad_alloc&) {
        Retire(client);
        return;
    }
    for (auto& entry : result.entries) {
        if (FindDestination(destinations, entry.name) == destinations.end()) {
            destinations.push_back(std::move(entry));
        }
    }
    if (!QueueOutput(client, packet.data(), size, true)) {
        Retire(client);
    }
}

void CClientListener::OnDbSavedDestinationCreateResult(const DbSavedDestinationCreateResult& result)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindLoadedCharacter(result.characterId);
    if (!owner) {
        return;
    }

    protocol::SavedDestinationCreateNotice frame;
    const auto size = protocol::EncodeSavedDestinationCreateNotice(result, frame);
    const bool queued = QueueOutput(*owner, frame.data(), size, true);
    if (!result.saved) {
        log_.Add(CLog::Error, "CPlayer::OnSetMyTelPt() save myteleport point error.(PID:%d, Lod:%s)",
                 static_cast<int>(result.characterId), result.name);
    }
    if (!queued) {
        Retire(*owner);
    }
}

} // namespace mainsvrt
