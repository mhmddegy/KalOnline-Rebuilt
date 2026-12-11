#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/GroundItemPackets.h"
#include "mainsvrt/protocol/ItemDrop.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/GeneratedItems.h"
#include "mainsvrt/world/ItemGroups.h"
#include "mainsvrt/world/PartyExperience.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <new>

namespace mainsvrt {
namespace {

constexpr DWORD groundVisitInterval = 60000;
constexpr DWORD groundOwnershipDuration = 120000;
constexpr DWORD groundLifetime = 180000;
constexpr int maximumPickupDistance = 64;

} // namespace

void CClientListener::DropMonsterItems(const Monster& monster, const CMonsterDefinitions::Definition& definition,
                                      const MonsterExperienceOwner& owner)
{
    std::shared_ptr<Connection> modifierOwner;
    GroundItemOwner groundOwner;
    if (owner.kind == MonsterExperienceOwner::Kind::Party) {
        const auto found = parties_.find(owner.id);
        if (found != parties_.end() && found->second.count) {
            const auto& party = found->second;
            modifierOwner = FindWorldCharacter(party.members[random_.Next() % party.count]);
            groundOwner = {GroundItemOwner::Kind::Party, owner.id};
        }
    } else if (owner.kind == MonsterExperienceOwner::Kind::Player) {
        modifierOwner = FindWorldCharacter(static_cast<std::uint32_t>(owner.id));
        groundOwner = {GroundItemOwner::Kind::Player, owner.id};
    }
    if (!modifierOwner) return;
    const bool doubleAttempts = (config_.eventFlags & protocol::event_flag::doubleExperience) ||
        (config_.systemFlags & protocol::system_flag::doubleExperience);
    for (std::size_t i = 0; i < definition.dropGroupCount; ++i) {
        const auto& group = definition.dropGroups[i];
        const auto attempts = static_cast<std::int32_t>(static_cast<std::uint32_t>(group.attempts) *
                                                       (doubleAttempts ? 2u : 1u));
        for (int attempt = 0; attempt < attempts; ++attempt) {
            const auto* entry = itemGroups_.Select(group.index, [this] { return random_.Next(); });
            if (!entry || entry->count <= 0 ||
                entry->itemIndex < 0 || entry->itemIndex > (std::numeric_limits<std::uint16_t>::max)()) {
                continue;
            }
            const auto index = static_cast<std::uint16_t>(entry->itemIndex);
            const auto item = itemDefinitions_.Find(index, config_.country);
            const bool currency = item.kind == InventoryItemKind::Currency;
            if (currency) {
                auto count = item.stackable ? static_cast<std::uint32_t>(entry->count) : 1u;
                if (groundOwner.kind == GroundItemOwner::Kind::Player && modifierOwner->loadedCharacter)
                    count = ApplySoloMoneyDropBonus(count, modifierOwner->loadedCharacter->extendedMagicState);
                PlaceMonsterDrop(monster, {0, index, 0, 0, count, 0, item.stackable, currency}, groundOwner);
            } else {
                // 426290 passes the selected full prefix/count and literal
                // version0 to the family initializer, before scatter draws.
                protocol::InventoryItem generated{};
                const GeneratedItemRequest request{entry->itemIndex, entry->prefix, entry->count, 0};
                if (CreateGeneratedItem(itemDefinitions_, config_.country, config_.itemVersion, request, generated) !=
                    GeneratedItemStatus::Created) {
                    // Special factory families, unrecovered effects and wide
                    // endurance remain explicit factory refusals, not neutral gear.
                    continue;
                }
                PlaceMonsterDrop(monster, generated, groundOwner);
            }
        }
    }
}

void CClientListener::PlaceMonsterDrop(const Monster& monster, protocol::InventoryItem item, GroundItemOwner owner)
{
    const auto sceneId = AllocateWorldId();
    item.sceneId = sceneId;
    int dx = 0;
    int dy = 0;
    do {
        dx = static_cast<int>(random_.Next() % 33u) - 16;
        dy = static_cast<int>(random_.Next() % 33u) - 16;
    } while (std::abs(dx) < 8 || std::abs(dy) < 8);
    const auto x = monster.x + static_cast<std::uint32_t>(dx);
    const auto y = monster.y + static_cast<std::uint32_t>(dy);
    const GroundItem ground{sceneId, monster.map, x, y, owner, tickSource_() + groundLifetime, item, true,
        0, ++groundPlacementSequence_};
    if (!world_.PlaceGroundItem(ground)) {
        return;
    }

    if (!ScheduleGroundItemTimer(sceneId, GroundItemTimer::Expiry) ||
        !ScheduleGroundItemTimer(sceneId, GroundItemTimer::ReleaseOwnership)) {
        world_.RemoveGroundItem(sceneId);
        log_.Add(CLog::Error, "Could not schedule ground item timers.");
        return;
    }
    const auto packet = protocol::EncodeGroundItemCreated(item.index, sceneId, x, y, item.quantity);
    BroadcastWorldSightPacket(x, y, packet.data(), static_cast<DWORD>(packet.size()));
}

bool CClientListener::ScheduleGroundItemTimer(std::uint32_t sceneId, GroundItemTimer timer)
{
    const auto generation = groundGeneration_;
    const auto* ground = world_.FindGroundItem(sceneId);
    if (!ground) {
        return false;
    }
    const auto placementSequence = ground->placementSequence;
    const DWORD delay = timer == GroundItemTimer::Expiry ? groundVisitInterval : groundOwnershipDuration;
    try {
        return waitLoop_->Schedule(delay, [this, sceneId, generation, timer, placementSequence] {
            OnGroundItemTimer(sceneId, generation, timer, placementSequence);
        });
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void CClientListener::OnGroundItemTimer(std::uint32_t sceneId, std::uint64_t generation, GroundItemTimer timer,
                                       std::uint64_t placementSequence)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!waitLoop_ || generation != groundGeneration_) {
        return;
    }
    auto* ground = world_.FindGroundItem(sceneId);
    if (!ground || ground->placementSequence != placementSequence) {
        return;
    }
    if (timer == GroundItemTimer::ReleaseOwnership) {
        ground->owner = {};
        ground->generatedMonsterDrop = false;
    } else if (ground->expiresAt && !ground->item.invalidated) {
        if (tickSource_() >= ground->expiresAt) {
            RetireGroundItem(*ground, true);
        } else if (!ScheduleGroundItemTimer(sceneId, timer)) {
            log_.Add(CLog::Error, "Could not schedule ground item expiry.");
        }
    }
}

bool CClientListener::QueueVisibleGroundItem(Connection& recipient, std::uint32_t sceneId)
{
    const auto* ground = world_.FindGroundItem(sceneId);
    if (!ground) {
        return true;
    }
    const auto packet = protocol::EncodeGroundItemCreated(ground->item.index, sceneId, ground->x, ground->y,
                                                        ground->item.quantity);
    return QueueOutput(recipient, packet.data(), static_cast<DWORD>(packet.size()), true);
}

void CClientListener::RetireGroundItem(const GroundItem& ground, bool expired)
{
    const auto sceneId = ground.sceneId;
    const auto x = ground.x;
    const auto y = ground.y;
    const auto item = ground.item;
    const auto sourcePlayerId = ground.sourcePlayerId;
    if (world_.RemoveGroundItem(sceneId)) {
        const auto packet = protocol::EncodeGroundItemRemoved(sceneId);
        BroadcastWorldSightPacket(x, y, packet.data(), static_cast<DWORD>(packet.size()));
        if (expired && item.id) {
            database_.DeleteGroundItem(sourcePlayerId, item, protocol::main_to_db::item_drop::reason);
        }
    }
}

bool CClientListener::HandleGroundItemPickup(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                            std::size_t size)
{
    protocol::GroundItemPickupRequest request{};
    if (!protocol::DecodeGroundItemPickup(row, data, size, request)) {
        return true;
    }
    const auto* ground = world_.FindGroundItem(request.sceneId);
    auto& profile = *client.loadedCharacter;
    const auto& position = profile.properties;
    if (!ground || ground->item.invalidated || ground->map != position.map || ground->x / surface_grid::pixelsPerTile != request.tileX ||
        ground->y / surface_grid::pixelsPerTile != request.tileY ||
        std::abs(std::int64_t{ground->x} - position.x) > maximumPickupDistance ||
        std::abs(std::int64_t{ground->y} - position.y) > maximumPickupDistance) {
        return true;
    }

    const auto notice = [&](std::uint8_t message) {
        const std::uint8_t packet[] = {4, 0, protocol::main_to_client::message, message};
        return QueueOutput(client, packet, sizeof packet, true);
    };
    if (ground->owner.id) {
        if (ground->owner.kind == GroundItemOwner::Kind::Party) {
            if (ground->owner.id != client.partyId) {
                return notice(protocol::main_to_client::ground_item::notOwner);
            }
            const auto party = parties_.find(client.partyId);
            return party == parties_.end() || DistributePartyGroundItem(client, party->second, *ground);
        }
        if (ground->owner.id != client.worldCharacterId) {
            return notice(protocol::main_to_client::ground_item::notOwner);
        }
    }

    auto& inventory = profile.inventory;
    auto item = ground->item;
    item.sceneId = ground->sceneId;
    const auto accountMoneyPickup = [&] {
        if (item.currency) {
            RecordCurrencyChange(static_cast<std::int32_t>(item.quantity));
            if (ground->generatedMonsterDrop) {
                profile.pendingMentorMoney += item.quantity;
            }
        }
    };
    const auto merge = std::find_if(inventory.begin(), inventory.end(), [&](const auto& owned) {
        return item.currency ? protocol::CanMergeCurrencyStacks(owned, item) :
            protocol::CanMergeGeneralStacks(owned, item, config_.country);
    });
    bool queued = true;
    if (merge != inventory.end()) {
        accountMoneyPickup();
        constexpr auto maxCount = static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)());
        const auto total = merge->quantity + item.quantity;
        if (total > maxCount) {
            log_.Add(CLog::Error, "Excess of Item Num : PID(%d), Index(%d), IID(%d), Num(%d), AddNum(%d)",
                     static_cast<int>(client.characterId), static_cast<int>(merge->index), static_cast<int>(merge->id),
                     static_cast<int>(merge->quantity), static_cast<int>(item.quantity));
        }
        merge->quantity = (std::min)(total, maxCount);
        const auto packet = protocol::EncodeItemQuantityNotice(merge->id, merge->quantity, protocol::item_reason::pickUpGroundItem);
        queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
        database_.MergeGroundPickup(client.characterId, *merge, static_cast<std::int32_t>(item.quantity));
        if (item.id) {
            database_.DeleteGroundItem(client.characterId, item, protocol::item_reason::pickUpGroundItem);
        }
    } else {
        if (profile.InventorySlotsUsed() >= static_cast<std::int64_t>(protocol::maxCharacterInventoryItems)) {
            return notice(protocol::client_message::inventoryCapacity);
        }
        try {
            inventory.reserve(inventory.size() + 1);
        } catch (const std::bad_alloc&) {
            return false;
        }
        const bool persisted = item.id != 0;
        if (!persisted) {
            item.id = database_.AllocateItemId();
        }
        const auto insertion = protocol::FindInventoryPosition(inventory, item.id);
        if (insertion != inventory.end() && insertion->id == item.id) {
            return true;
        }
        inventory.insert(insertion, item);
        if (item.currency) {
            profile.currencyItemId = item.id;
        }
        accountMoneyPickup();
        const auto packet = protocol::EncodeClientItemInsertion(item);
        queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
        if (persisted) {
            database_.TransferGroundItem(ground->sourcePlayerId, client.characterId, item,
                                         protocol::item_reason::pickUpGroundItem);
        } else {
            database_.InsertGroundPickup(client.characterId, item);
        }
    }
    RetireGroundItem(*ground);
    return queued;
}

} // namespace mainsvrt
