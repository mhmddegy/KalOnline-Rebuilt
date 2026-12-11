#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"

#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/protocol/ItemEnforceMix.h"
#include "mainsvrt/protocol/ItemProtection.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/GeneratedItems.h"
#include "mainsvrt/world/ItemDestruction.h"

#include <algorithm>

namespace mainsvrt {
bool CClientListener::HandleItemDestruction(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    std::uint32_t itemId = 0;
    if (!protocol::DecodeItemDestruction(row, data, size, itemId) || client.trade) return true;
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    const auto item = protocol::FindInventoryPosition(inventory, itemId);
    if (item == inventory.end() || item->id != itemId) return true;
    const auto decision = EvaluateItemDestruction(*item, itemDefinitions_.Find(item->index, config_.country));
    if (decision == ItemDestructionDecision::Equipped) {
        const std::uint8_t frame[] = {4, 0, protocol::main_to_client::message, protocol::main_to_client::item_destruction::equipped};
        return QueueOutput(client, frame, sizeof frame, true);
    }
    if (decision != ItemDestructionDecision::Allowed) return true;
    if (item->currency) {
        RecordCurrencyChange(static_cast<std::int32_t>(std::uint32_t{0} - item->quantity));
        // Main42D920 clears this reference even when another carried wallet owns it.
        profile.currencyItemId = 0;
    }
    const auto frame = protocol::EncodeItemDestructionRemoval(itemId);
    const bool queued = QueueOutput(client, frame.data(), static_cast<DWORD>(frame.size()), true);
    database_.PersistItemDeletion(client.characterId, *item, protocol::main_to_db::item_destruction::reason,
                                  protocol::MakeItemDestructionMetadata(*item));
    // The original class publishes before unlinking, with no queue-failure rollback.
    // Shop listings intentionally remain cached until the buyer's stale-owned-item check.
    inventory.erase(item);
    return queued;
}

bool CClientListener::HandleEquipmentOperation(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                               std::size_t size)
{
    using protocol::main_to_db::equipment_salvage::destructionReason;
    protocol::EquipmentOperation operation{};
    if (!protocol::DecodeEquipmentOperation(row, data, size, operation)) return true;
    const auto itemId = operation.itemId;
    auto& inventory = client.loadedCharacter->inventory;
    const auto item = protocol::FindInventoryPosition(inventory, itemId);
    if (item == inventory.end() || item->id != itemId) return true;
    const auto* prefix = itemDefinitions_.FindPrefix(*item);
    const auto definition = itemDefinitions_.Find(item->index, config_.country);
    const auto prefixLevel = prefix ? prefix->level : 0;
    if (operation.mode != protocol::EquipmentOperationMode::Salvage) {
        return HandleWeaponEnhancement(client, operation, PlanWeaponEnhancement(*item, definition, prefixLevel, operation.mode));
    }
    const auto plan = PlanEquipmentSalvage(*item, definition, prefixLevel);
    if (!plan.destroy) return true;

    const auto frame = protocol::EncodeItemDestructionRemoval(itemId, destructionReason);
    bool queued = QueueOutput(client, frame.data(), static_cast<DWORD>(frame.size()), true);
    database_.PersistItemDeletion(client.characterId, *item, destructionReason, protocol::MakeItemDestructionMetadata(*item));

    // The class invalidates the source before trying the reward, then the wrapper unlinks it.
    item->invalidated = true;
    protocol::InventoryItem reward{};
    const GeneratedItemRequest request{equipmentSalvageMaterial, 0, plan.rewardCount, -1};
    if (plan.rewardCount > 0 &&
        CreateGeneratedItem(itemDefinitions_, config_.country, config_.itemVersion, request, reward) == GeneratedItemStatus::Created &&
        InsertOwnedItem(client, reward, plan.rewardReason, queued) != 1) {
        log_.Add(CLog::Error, "CItem::InsertItem() (PID:%d, LogType:%d, Index:%d)",
            static_cast<int>(client.characterId), static_cast<int>(plan.rewardReason), static_cast<int>(equipmentSalvageMaterial));
    }
    const auto destroyed = protocol::FindInventoryPosition(inventory, itemId);
    if (destroyed != inventory.end() && destroyed->id == itemId) inventory.erase(destroyed);
    return queued;
}

bool CClientListener::HandleWeaponEnhancement(Connection& client, const protocol::EquipmentOperation& request,
                                             const WeaponEnhancementPlan& plan)
{
    using Outcome = WeaponEnhancementOutcome;
    using Field = protocol::MixMetadataField;
    using namespace protocol::main_to_db::weapon_enhancement;
    if (!plan.fundingAmount) return true;
    auto& inventory = client.loadedCharacter->inventory;
    const auto funding = std::find_if(inventory.begin(), inventory.end(), [&](const protocol::InventoryItem& item) {
        return item.index == plan.fundingIndex && static_cast<std::int32_t>(item.quantity) >= static_cast<std::int32_t>(plan.fundingAmount);
    });
    if (funding == inventory.end() || funding->id == request.itemId || !funding->SupportsGenericItemOperations() ||
        funding->invalidated || funding->awaitingClaimReadback || funding->questCommon) return true;

    const bool addingMaterial = request.mode == protocol::EquipmentOperationMode::AddMaterial;
    const auto outcome = addingMaterial ? Outcome::Success : RollWeaponEnhancement(plan.chance, [this] { return random_.Next(); });
    bool queued = true;
    if (outcome == Outcome::Success || outcome == Outcome::PaidFailure) {
        queued = ConsumeOwnedItem(client, funding->id, plan.fundingAmount, addingMaterial ? materialReason : attemptReason);
    }
    if (outcome == Outcome::PaidFailure) {
        const std::uint8_t failure[] = {4, 0, protocol::main_to_client::message, protocol::main_to_client::weapon_enhancement::paidFailure};
        return QueueOutput(client, failure, sizeof failure, true) && queued;
    }

    // A full material or Money debit can erase its inventory row. Reacquire the weapon by IID.
    const auto item = protocol::FindInventoryPosition(inventory, request.itemId);
    if (item == inventory.end() || item->id != request.itemId) return false;
    if (outcome == Outcome::Destroy) {
        const auto packet = protocol::EncodeWeaponEnhancementDestroyed(item->id);
        const bool published = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
        database_.PersistItemDeletion(client.characterId, *item, attemptReason, protocol::MakeItemDestructionMetadata(*item));
        inventory.erase(item);
        return published;
    }

    auto& weapon = item->weapon;
    if (addingMaterial) {
        // Data28 field 1 updates UpgrRate, shared with the already recovered mix writer.
        database_.WriteMixItemMetadata({Field::Scale, item->id, ++weapon.upgradeRate}, client.characterId);
    } else {
        weapon.upgradeRate = 0;
        if (outcome == Outcome::Success) ++weapon.upgradeLevel;
        else if (weapon.upgradeLevel) --weapon.upgradeLevel;
        database_.WriteMixItemMetadata({Field::Special, item->id, weapon.upgradeLevel}, client.characterId);
    }
    const auto packet = protocol::EncodeItemProtectionNotice(*item);
    return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && queued;
}
} // namespace mainsvrt
