#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/world/PlayerDeath.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/GroundItemPackets.h"
#include "mainsvrt/protocol/ItemDrop.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include <cstdlib>

namespace mainsvrt {
bool CClientListener::CanHandlePlayerKillerDeath(const Connection& victim) const
{
    if (!(config_.systemFlags & 1u) ||
        (victim.loadedCharacter->transientState & character_transient_state::pairedPvpDefeat)) return true;
    if (config_.country != 1 && config_.country != 2) return false;
    for (const auto& item : victim.loadedCharacter->inventory) {
        const auto definition = itemDefinitions_.Find(item.index, config_.country);
        const auto kind = definition.kind;
        // 427210 applies the country-two level/version rule only to paid items
        // when System bit 1 is clear. Quest Common always rejects transfer.
        if (config_.country == 2 && !(config_.systemFlags & 2u) &&
            kind != InventoryItemKind::QuestCommon && definition.pay != 0) return false;
        if (kind != InventoryItemKind::General && kind != InventoryItemKind::Currency &&
            kind != InventoryItemKind::Weapon && kind != InventoryItemKind::Armor &&
            kind != InventoryItemKind::Ornament && kind != InventoryItemKind::Cocoon &&
            kind != InventoryItemKind::QuestCommon) return false;
    }
    return true;
}

bool CClientListener::DropPlayerKillerItem(Connection& victim)
{
    // 46B890 always makes the probability draw, even for an empty map.
    if (random_.Next() % 100u + 1u > 10u) return true;
    auto& profile = *victim.loadedCharacter;
    auto& items = profile.inventory;
    if (items.empty()) return true;
    const auto selected = items.size() == 1 ? std::size_t{0} : random_.Next() % items.size();
    auto& item = items[selected];
    const auto definition = itemDefinitions_.Find(item.index, config_.country);
    // Quest item vtable +90 is 41EB10, which always rejects ground transfer.
    if (definition.kind == InventoryItemKind::QuestCommon) return true;
    if (item.info & protocol::item_info::equipped) {
        if (!HandleEquipment(victim, item.id, false)) return false;
    }
    const bool rejectsWorn = definition.kind != InventoryItemKind::General && definition.kind != InventoryItemKind::Currency;
    if ((rejectsWorn && (item.info & protocol::item_info::equipped)) ||
        (!(config_.systemFlags & 2u) && (item.info & 0x88u)) ||
        static_cast<std::int32_t>(item.quantity) <= 0) return true;
    int dx, dy;
    do {
        dx = static_cast<int>(random_.Next() % 33u) - 16;
        dy = static_cast<int>(random_.Next() % 33u) - 16;
    } while (std::abs(dx) < 8 || std::abs(dy) < 8);
    auto dropped = item;
    if (!dropped.sceneId) dropped.sceneId = AllocateWorldId();
    const auto& pos = profile.properties;
    const GroundItem ground{dropped.sceneId, pos.map, pos.x + static_cast<std::uint32_t>(dx),
        pos.y + static_cast<std::uint32_t>(dy), 0, tickSource_() + 180000u,
        dropped, false, victim.characterId, ++groundPlacementSequence_};
    if (!world_.PlaceGroundItem(ground)) return true;
    if (!ScheduleGroundItemTimer(ground.sceneId, GroundItemTimer::Expiry)) {
        world_.RemoveGroundItem(ground.sceneId);
        return true;
    }
    if (dropped.currency) {
        RecordCurrencyChange(-static_cast<std::int32_t>(dropped.quantity));
        profile.currencyItemId = 0;
    }
    auto removed = protocol::EncodeItemDropRemoval(dropped.id);
    const bool queued = QueueOutput(victim, removed.data(), static_cast<DWORD>(removed.size()), true);
    database_.TransferGroundItem(victim.characterId, 0, dropped, protocol::main_to_db::item_drop::reason);
    const auto created = protocol::EncodeGroundItemCreated(dropped.index, ground.sceneId, ground.x, ground.y, dropped.quantity);
    BroadcastWorldSightPacket(ground.x, ground.y, created.data(), static_cast<DWORD>(created.size()));
    items.erase(items.begin() + selected);
    return queued;
}

bool CClientListener::ApplyNeutralPlayerDeath(Connection& attacker, Connection& victim, std::uint32_t now)
{
    const auto victimOwner = victim.loadedCharacter;
    const auto attackerOwner = attacker.loadedCharacter;
    auto& profile = *victimOwner;
    profile.generalState &= ~std::uint32_t{0x8004};
    profile.magicState &= ~std::uint64_t{1};
    profile.knockedOut = true;
    // Player attacker virtual+40 returns false: do not increment Killed.
    bool queued = CancelTrade(victim, false);
    if (MarkPairedPvpDefeat(profile,*attackerOwner))
        queued = FinishPairedPvp(victim) && queued;
    if (!(profile.transientState & character_transient_state::pairedPvpDefeat) &&
        (config_.systemFlags & 1) && (profile.GeneralState() & character_state::playerKilling)) {
        profile.transientState |= character_transient_state::killedPlayerKiller;
        queued = DropPlayerKillerItem(victim) && queued;
        const auto notice = protocol::EncodeDefeatedPlayerKiller();
        queued = QueueOutput(victim, notice.data(), static_cast<DWORD>(notice.size()), true) && queued;
        if (!(attackerOwner->GeneralState() & character_state::playerKilling)) {
            const auto result = protocol::EncodePlayerKillerDefeated(victim.worldCharacterId);
            queued = QueueOutput(attacker, result.data(), static_cast<DWORD>(result.size()), true) && queued;
            database_.RecordPlayerKiller(attackerOwner->guild.guildName, attackerOwner->name, profile.name);
        }
    } else if (!(profile.transientState & character_transient_state::pairedPvpDefeat) &&
        (config_.systemFlags & 1) &&
        (attackerOwner->GeneralState() & character_state::playerKilling)) {
        profile.transientState |= character_transient_state::killedByPlayerKiller;
        const auto penalty = protocol::EncodeKilledByPlayerKiller(attacker.worldCharacterId);
        queued = QueueOutput(victim, penalty.data(), static_cast<DWORD>(penalty.size()), true) && queued;
    }
    ApplyPaidDeathBuffs(profile,false);
    // Original40B870(~0xA0) removes groups64 and256. Detach does not clear TFlag64.
    queued = RemoveStateMarkers(victim,true,true) && queued;
    if (profile.GeneralState() & character_state::privateShop)
        queued = SetPrivateShopOpen(victim, 0) && queued;
    if (!(profile.transientState & character_transient_state::pairedPvpDefeat))
        queued = EndCocoonTransformation(victim) && queued;
    const auto death = protocol::EncodeActorAction(victim.worldCharacterId, protocol::main_to_client::ActorAction::Death);
    queued = BroadcastPlayerSightPacket(victim, death.data(), static_cast<DWORD>(death.size()),
        profile.properties.x, profile.properties.y) && queued;
    victim.revivalDeadline = victim.nextAttackAt = now + protocol::knockoutMarkerInitialSeconds * 1000u;
    return queued;
}
} // namespace mainsvrt
