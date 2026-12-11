#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/GroundItemPackets.h"
#include "mainsvrt/protocol/ItemDrop.h"
#include "mainsvrt/system/Log.h"

#include <cstdlib>

namespace mainsvrt {

bool CClientListener::HandleItemDrop(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (client.trade) {
        return true;
    }
    protocol::ItemDropRequest request{};
    if (!protocol::DecodeItemDrop(row, data, size, request) || request.count <= 0) {
        return true;
    }
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    const auto source = protocol::FindInventoryPosition(inventory, request.itemId);
    if (source == inventory.end() || source->id != request.itemId ||
        static_cast<std::int32_t>(source->quantity) < request.count ||
        (!(config_.systemFlags & 2u) && (source->info & protocol::item_info::stackMergeMask))) {
        return true;
    }
    const auto definition = itemDefinitions_.Find(source->index, config_.country);
    if ((definition.kind != InventoryItemKind::General && definition.kind != InventoryItemKind::Currency) || definition.pay) {
        return true;
    }
    // Paid drops require the country/version gate and split-factory semantics.

    int dx = 0;
    int dy = 0;
    do {
        dx = static_cast<int>(random_.Next() % 33u) - 16;
        dy = static_cast<int>(random_.Next() % 33u) - 16;
    } while (std::abs(dx) < 8 || std::abs(dy) < 8);
    const auto& position = profile.properties;
    const auto x = position.x + static_cast<std::uint32_t>(dx);
    const auto y = position.y + static_cast<std::uint32_t>(dy);
    const auto count = static_cast<std::uint32_t>(request.count);
    const bool whole = source->quantity == count;
    auto item = whole ? *source : protocol::InventoryItem{0, source->index, 0, 0,
        definition.stackable ? count : 1u, 0, definition.stackable, definition.kind == InventoryItemKind::Currency};
    if (!item.sceneId) {
        item.sceneId = AllocateWorldId();
    }
    const GroundItem ground{item.sceneId, position.map, x, y, 0, tickSource_() + 180000u,
        item, false, client.characterId, ++groundPlacementSequence_};
    if (!world_.PlaceGroundItem(ground)) {
        return true;
    }
    if (!ScheduleGroundItemTimer(ground.sceneId, GroundItemTimer::Expiry)) {
        world_.RemoveGroundItem(ground.sceneId);
        log_.Add(CLog::Error, "Could not schedule ground item expiry.");
        return true;
    }

    bool queued = true;
    if (whole) {
        if (item.currency) {
            RecordCurrencyChange(-request.count);
            profile.currencyItemId = 0;
        }
        const auto packet = protocol::EncodeItemDropRemoval(item.id);
        queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
        database_.TransferGroundItem(client.characterId, 0, item, protocol::main_to_db::item_drop::reason);
    }
    const auto created = protocol::EncodeGroundItemCreated(item.index, ground.sceneId, x, y, item.quantity);
    BroadcastWorldSightPacket(x, y, created.data(), static_cast<DWORD>(created.size()));
    if (whole) {
        inventory.erase(source);
    } else {
        if (item.currency) {
            RecordCurrencyChange(-request.count);
        }
        const auto previous = *source;
        source->quantity -= count;
        const auto packet = protocol::EncodeItemQuantityNotice(source->id, source->quantity,
                                                               protocol::main_to_client::item_drop::reason);
        queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && queued;
        database_.PersistItemQuantityChange(client.characterId, previous, -request.count,
                                            protocol::main_to_db::item_drop::reason);
    }
    return queued;
}

} // namespace mainsvrt
