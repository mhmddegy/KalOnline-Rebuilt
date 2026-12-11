#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/PlayerDeath.h"
#include "mainsvrt/world/CharacterExperience.h"
#include "mainsvrt/world/WorldMaps.h"

#include <algorithm>
#include <ctime>
#include <limits>
#include <new>

namespace mainsvrt {

bool CClientListener::HandleItemUse(Connection& client, std::uint32_t itemId)
{
    if (client.trade) {
        return true;
    }
    auto& profile = *client.loadedCharacter;
    auto& inventory = profile.inventory;
    const auto item = protocol::FindInventoryPosition(inventory, itemId);
    if (item == inventory.end() || item->id != itemId || !item->stackable || !item->quantity) {
        return true;
    }

    const auto definition = itemDefinitions_.Find(item->index, config_.country);
    const auto& refresh = definition.refresh;
    const bool movementBuff = definition.kind == InventoryItemKind::CarriedGeneral && definition.movementBuffMilliseconds != 0;
    const bool attackBuff = definition.kind == InventoryItemKind::CarriedGeneral && definition.attackBuff != 0;
    const bool restBuff = definition.kind == InventoryItemKind::CarriedGeneral && definition.restBuff != 0;
    const bool teleportScroll = definition.kind == InventoryItemKind::CarriedGeneral && definition.teleportScrollDestination >= 0;
    const bool paidRevival = definition.kind == InventoryItemKind::CarriedGeneral && definition.paidRevivalPercent != 0;
    const bool timedCombatBuff = definition.kind == InventoryItemKind::CarriedGeneral &&
        (definition.damageBuff51 || definition.monsterDefenseBuff52 || definition.monsterHitBuff56 || definition.healthBuff107);
    const bool paidEpochBuff = definition.kind == InventoryItemKind::CarriedGeneral && definition.paidEpochBuff != 0;
    const bool protectionCharges58 = definition.kind == InventoryItemKind::CarriedGeneral && definition.protectionCharges58 != 0;
    if (restBuff && profile.properties.level < refresh.minimumLevel) return true;
    if (!movementBuff && !attackBuff && !restBuff && !teleportScroll && !paidRevival && !timedCombatBuff && !paidEpochBuff && !protectionCharges58 && (definition.kind != InventoryItemKind::General || refresh.amount <= 0 ||
        profile.properties.level < refresh.minimumLevel)) return true;
    if (definition.refreshCooldown) {
        const auto now = tickSource_();
        if (now < client.nextItemUse) return true;
        client.nextItemUse = now + definition.refreshCooldown;
    }
    if (paidRevival) {
        if (profile.CanAttack() || (profile.transientState & character_transient_state::pairedPvpDefeat) ||
            (GeneralState(client) & character_state::revivalPending) || !client.characterId ||
            item->quantity > static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)())) return true;
        profile.transientState &= ~character_transient_state::linkedRevivalOffer;
        // 4643A0 consumes applicable one-shot penalty flags even at 100% protection.
        std::uint32_t terrain = 0;
        maps_.ReadTileAttributes(profile.properties.map, profile.properties.x, profile.properties.y, terrain);
        const auto penalty = PlayerRevivalPenalty(profile, terrain);
        bool queued = true;
        if (penalty.notify && definition.paidRevivalPercent < 100) {
            const auto reduced = penalty.amount - penalty.amount * definition.paidRevivalPercent / 100u;
            const auto loss = ConsumeExperience(profile.properties.experience, reduced);
            const auto experience = protocol::EncodeExperienceNotice(profile.properties.experience, std::uint64_t{0} - loss);
            queued = QueueOutput(client, experience.data(), static_cast<DWORD>(experience.size()), true);
        }
        queued = RemoveStateMarkers(client) && queued;
        profile.properties.currentMp = 0;
        profile.properties.currentHp += profile.MaximumHp() * 30u / 100u;
        if (static_cast<std::int32_t>(profile.properties.currentHp) > static_cast<std::int32_t>(profile.MaximumHp()))
            profile.properties.currentHp = profile.MaximumHp();
        auto notice = protocol::EncodePropertyWord(protocol::character_property::currentHp,
            static_cast<std::uint16_t>(profile.properties.currentHp));
        queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && queued;
        queued = QueuePartyMemberHealth(client, profile.MaximumHp()) && queued;
        profile.properties.currentMp = profile.MaximumMp() * 30u / 100u;
        notice = protocol::EncodePropertyWord(protocol::character_property::currentMp,
            static_cast<std::uint16_t>(profile.properties.currentMp));
        queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && queued;
        queued = SetGeneralState(client, character_state::knockedOut, false) && queued;
        client.entryProtected = true;
        client.nextAttackAt = tickSource_() + 10000u;
        auto persisted = *item; persisted.carriedOnly = false;
        database_.PersistStackConsumption(client.characterId, persisted, protocol::item_reason::usePaidItem);
        const auto remaining = --item->quantity;
        const auto quantity = protocol::EncodeItemQuantityNotice(item->id, remaining, protocol::item_reason::usePaidItem);
        if (!remaining) inventory.erase(item);
        queued = QueueOutput(client, quantity.data(), static_cast<DWORD>(quantity.size()), true) && queued;
        const auto effect = protocol::EncodeItemUseEffect(client.worldCharacterId, definition.refreshEffect);
        return BroadcastPlayerSightPacket(client, effect.data(), static_cast<DWORD>(effect.size()),
            profile.properties.x, profile.properties.y) && queued;
    }
    if (!profile.CanAttack()) return true; // Original IsNormal, after reserving the cooldown.
    if (protectionCharges58) {
        using Marker = protocol::StateMarkerType;
        if ((profile.magicState & 0x80000u) || !client.characterId ||
            item->quantity > static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)())) return true;
        auto* marker = profile.stateMarkers.Find(Marker::ProtectionCharges58);
        const bool existing = marker != nullptr;
        const auto charges = (existing ? marker->remainingSeconds : 0u) + definition.protectionCharges58;
        if (existing && charges > 10000u) return true;
        if (existing) marker->remainingSeconds = charges;
        else {
            try {
                if (!profile.stateMarkers.Attach(Marker::ProtectionCharges58, charges)) return true;
            } catch (const std::bad_alloc&) { return true; }
            profile.extendedMagicState |= protocol::protectionCharges58Mask;
        }
        const auto state = protocol::EncodeEpochStateAdd(protocol::protectionCharges58Mask, charges);
        bool queued = QueueOutput(client, state.data(), static_cast<DWORD>(state.size()), true);
        database_.SaveStateMarker(client.characterId, Marker::ProtectionCharges58, charges,
            existing ? protocol::main_to_db::StateMarkerMode::Update : protocol::main_to_db::StateMarkerMode::Insert);
        auto persisted = *item; persisted.carriedOnly = false;
        database_.PersistStackConsumption(client.characterId, persisted, protocol::item_reason::usePaidItem);
        const auto remaining = --item->quantity;
        const auto quantity = protocol::EncodeItemQuantityNotice(item->id, remaining, protocol::item_reason::usePaidItem);
        if (!remaining) inventory.erase(item);
        queued = QueueOutput(client, quantity.data(), static_cast<DWORD>(quantity.size()), true) && queued;
        const auto effect = protocol::EncodeItemUseEffect(client.worldCharacterId, definition.refreshEffect);
        return BroadcastPlayerSightPacket(client, effect.data(), static_cast<DWORD>(effect.size()),
            profile.properties.x, profile.properties.y) && queued;
    }
    if (paidEpochBuff) {
        const auto type = static_cast<protocol::StateMarkerType>(definition.paidEpochBuff);
        if (profile.stateMarkers.Find(type) || (profile.magicState & 0x80000u) || !client.characterId ||
            item->quantity > static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)())) return true;
        const auto expiry = static_cast<std::uint32_t>(_time32(nullptr)) + 86400u;
        try {
            if (!profile.stateMarkers.Attach(type, expiry)) return true;
        } catch (const std::bad_alloc&) { return true; }
        const auto mask = protocol::EpochStateMask(type);
        profile.extendedMagicState |= mask;
        const auto state = protocol::EncodeEpochStateAdd(mask, expiry - static_cast<std::uint32_t>(_time32(nullptr)));
        bool queued = QueueOutput(client, state.data(), static_cast<DWORD>(state.size()), true);
        database_.SaveStateMarker(client.characterId, type, expiry, protocol::main_to_db::StateMarkerMode::Insert);
        auto persisted = *item; persisted.carriedOnly = false;
        database_.PersistStackConsumption(client.characterId, persisted, protocol::item_reason::usePaidItem);
        const auto remaining = --item->quantity;
        const auto quantity = protocol::EncodeItemQuantityNotice(item->id, remaining, protocol::item_reason::usePaidItem);
        if (!remaining) inventory.erase(item);
        queued = QueueOutput(client, quantity.data(), static_cast<DWORD>(quantity.size()), true) && queued;
        const auto effect = protocol::EncodeItemUseEffect(client.worldCharacterId, definition.refreshEffect);
        return BroadcastPlayerSightPacket(client, effect.data(), static_cast<DWORD>(effect.size()),
            profile.properties.x, profile.properties.y) && queued;
    }
    if (timedCombatBuff) {
        const auto type = definition.damageBuff51 ? protocol::StateMarkerType::DamageBuff51 :
            (definition.monsterDefenseBuff52 ? protocol::StateMarkerType::MonsterDefenseBuff52 :
             (definition.monsterHitBuff56 ? protocol::StateMarkerType::MonsterHitBuff56 : protocol::StateMarkerType::HealthBuff107));
        const auto mask = protocol::TimedCombatBuffMask(type);
        const std::uint32_t duration = definition.healthBuff107 ? 1800u : 3600u;
        if (profile.stateMarkers.Find(type) || (profile.magicState & 0x80000u) || !client.characterId ||
            item->quantity > static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)()) ||
            (definition.healthBuff107 && !profile.EnsureModifierState())) return true;
        try {
            const bool attached = definition.healthBuff107 ? profile.stateMarkers.AttachHealthBuff107(duration, 5) :
                profile.stateMarkers.Attach(type, duration);
            if (!attached) return true;
        }
        catch (const std::bad_alloc&) { return true; }
        profile.extendedMagicState |= mask;
        const auto state = protocol::EncodeEpochStateAdd(mask, duration);
        bool queued = QueueOutput(client, state.data(), static_cast<DWORD>(state.size()), true);
        database_.SaveStateMarker(client.characterId, type, duration, protocol::main_to_db::StateMarkerMode::Insert);
        if (definition.healthBuff107) {
            const ItemModifier modifier{ItemModifierProperty::Health, 5, 0, 1};
            queued = ApplyItemModifier(client, profile, modifier, true) && queued;
        }
        auto persisted = *item; persisted.carriedOnly = false;
        database_.PersistStackConsumption(client.characterId, persisted, protocol::item_reason::useItem);
        const auto remaining = --item->quantity;
        const auto quantity = protocol::EncodeItemQuantityNotice(item->id, remaining, protocol::item_reason::useItem);
        if (!remaining) inventory.erase(item);
        queued = QueueOutput(client, quantity.data(), static_cast<DWORD>(quantity.size()), true) && queued;
        const auto effect = protocol::EncodeItemUseEffect(client.worldCharacterId, definition.refreshEffect);
        return BroadcastPlayerSightPacket(client, effect.data(), static_cast<DWORD>(effect.size()),
            profile.properties.x, profile.properties.y) && queued;
    }
    if (teleportScroll) {
        if ((GeneralState(client) & 0x100u) || !client.characterId ||
            item->quantity > static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)())) return true;
        const auto* center = item_teleport::Find(definition.teleportScrollDestination);
        if (!center) return true;
        const auto offer = [&](Connection& target) {
            const std::uint32_t x = center->x - 64u + random_.Next() % 129u;
            const std::uint32_t y = center->y - 64u + random_.Next() % 129u;
            const SavedDestination destination{"", center->map, x, y, 0};
            if (maps_.ContainsPosition(center->map, x, y)) target.loadedCharacter->magicState &= ~std::uint64_t{1};
            return QueueTravelOffer(target, destination);
        };
        bool offered = true;
        const auto party = parties_.find(client.partyId);
        if (definition.teleportScrollMode == 0 && party != parties_.end()) {
            // 41FDA0 scans every member before checking leader status.
            for (std::size_t n = 0; n < party->second.count; ++n) {
                const auto member = FindWorldCharacter(party->second.members[n]);
                if (!member || !member->loadedCharacter) return true; // Stale party ownership is unrecovered.
                if (GeneralState(*member) & 0x100u) {
                    const std::uint8_t denied[]{4,0,protocol::main_to_client::messageWithValue,
                        protocol::main_to_client::item_use::partyTeleportBlocked};
                    return QueueOutput(client, denied, sizeof denied, true);
                }
            }
        }
        if (definition.teleportScrollMode == 0 && party != parties_.end() && party->second.count && party->second.members.front() == client.worldCharacterId) {
            // 44E830 visits the append-ordered player vector; inactive members draw nothing.
            for (std::size_t n = 0; n < party->second.count; ++n) {
                const auto member = FindWorldCharacter(party->second.members[n]);
                if (member && member->loadedCharacter && member->loadedCharacter->CanAttack())
                    offered = offer(*member) && offered;
            }
        } else {
            offered = offer(client);
        }
        auto persisted = *item;
        persisted.carriedOnly = false; // This evidenced scroll action owns its own debit.
        database_.PersistStackConsumption(client.characterId, persisted, protocol::item_reason::useItem);
        const auto remaining = --item->quantity;
        const auto quantity = protocol::EncodeItemQuantityNotice(item->id, remaining, protocol::item_reason::useItem);
        if (!remaining) inventory.erase(item);
        return QueueOutput(client, quantity.data(), static_cast<DWORD>(quantity.size()), true) && offered;
    }
    if (restBuff) {
        const auto type=static_cast<protocol::StateMarkerType>(definition.restBuff);
        if ((profile.magicState & 0x80000u) || !client.characterId ||
            item->quantity > static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)())) return true;
        bool created=false;
        try {
            if (!profile.stateMarkers.AttachOrRefreshRestBuff(type,tickSource_()+30000u,definition.restBuffMagnitude,created)) return true;
        } catch (const std::bad_alloc&) { return true; }
        bool queued=true;
        if (created) {
            if (profile.magicState & 1u) {
                profile.magicState &= ~std::uint64_t{1};
                const auto magic=protocol::EncodePlayerMagicState(client.worldCharacterId,profile.magicState);
                queued=BroadcastPlayerSightPacket(client,magic.data(),static_cast<DWORD>(magic.size()),profile.properties.x,profile.properties.y);
            }
            profile.magicState |= definition.restBuff==18 ? 0x100000u : 0x200000u;
            const auto magic=protocol::EncodePlayerMagicState(client.worldCharacterId,profile.magicState);
            queued=BroadcastPlayerSightPacket(client,magic.data(),static_cast<DWORD>(magic.size()),profile.properties.x,profile.properties.y) && queued;
            queued=SetResting(client,1) && queued;
        }
        auto persisted=*item; persisted.carriedOnly=false;
        database_.PersistStackConsumption(client.characterId,persisted,protocol::item_reason::useItem);
        const auto remaining=--item->quantity;
        const auto quantity=protocol::EncodeItemQuantityNotice(item->id,remaining,protocol::item_reason::useItem);
        if (!remaining) inventory.erase(item);
        return QueueOutput(client,quantity.data(),static_cast<DWORD>(quantity.size()),true) && queued;
    }
    if (attackBuff) {
        const auto type = static_cast<protocol::StateMarkerType>(definition.attackBuff);
        if (profile.stateMarkers.Find(type) || (profile.magicState & 0x80000u) || !client.characterId ||
            item->quantity > static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)()) ||
            !profile.EnsureModifierState()) return true;
        try {
            if (!profile.stateMarkers.AttachAttackBuff(type,tickSource_()+3600000u,10)) return true;
        } catch (const std::bad_alloc&) { return true; }
        profile.magicState |= definition.attackBuff == 5 ? 0x40u : 0x80u;
        const auto magic = protocol::EncodePlayerMagicState(client.worldCharacterId, profile.magicState);
        bool queued = BroadcastPlayerSightPacket(client,magic.data(),static_cast<DWORD>(magic.size()),
            profile.properties.x,profile.properties.y);
        const ItemModifier modifier{definition.attackBuff == 5 ? ItemModifierProperty::PhysicalAttack : ItemModifierProperty::MagicAttack,10,10,0};
        queued = ApplyItemModifier(client,profile,modifier,true) && queued;
        auto persisted = *item;
        persisted.carriedOnly = false;
        database_.PersistStackConsumption(client.characterId,persisted,protocol::item_reason::useItem);
        const auto remaining = --item->quantity;
        const auto quantity = protocol::EncodeItemQuantityNotice(item->id,remaining,protocol::item_reason::useItem);
        if (!remaining) inventory.erase(item);
        return QueueOutput(client,quantity.data(),static_cast<DWORD>(quantity.size()),true) && queued;
    }
    if (movementBuff) {
        if (profile.stateMarkers.Find(protocol::StateMarkerType::MovementBuff12)) return true;
        if (!client.characterId || item->quantity > static_cast<std::uint32_t>((std::numeric_limits<std::int32_t>::max)())) return true;
        if (!profile.EnsureModifierState()) return true;
        // Current reconstructed equipment families do not produce original slot13.
        try {
            if (!profile.stateMarkers.AttachMovementBuff12(tickSource_() + definition.movementBuffMilliseconds, 45)) return true;
        } catch (const std::bad_alloc&) { return true; }
        bool queued = true;
        if (profile.magicState & 1u) {
            profile.magicState &= ~std::uint64_t{1};
            const auto oldMagic = protocol::EncodePlayerMagicState(client.worldCharacterId, profile.magicState);
            queued = BroadcastPlayerSightPacket(client, oldMagic.data(), static_cast<DWORD>(oldMagic.size()),
                profile.properties.x, profile.properties.y);
        }
        profile.magicState |= 0x2000u;
        const auto magic = protocol::EncodePlayerMagicState(client.worldCharacterId, profile.magicState);
        queued = BroadcastPlayerSightPacket(client, magic.data(), static_cast<DWORD>(magic.size()),
            profile.properties.x, profile.properties.y) && queued;
        const ItemModifier modifier{ItemModifierProperty::MovementSpeed, 45, 0, 0};
        queued = ApplyItemModifier(client, profile, modifier, true) && queued;
        auto persisted = *item;
        persisted.carriedOnly = false; // Explicitly allow only this recovered action's debit.
        database_.PersistStackConsumption(client.characterId, persisted, protocol::item_reason::useItem);
        const auto remaining = --item->quantity;
        const auto quantity = protocol::EncodeItemQuantityNotice(item->id, remaining, protocol::item_reason::useItem);
        if (!remaining) inventory.erase(item);
        return QueueOutput(client, quantity.data(), static_cast<DWORD>(quantity.size()), true) && queued;
    }
    if (!profile.properties.currentHp || (GeneralState(client) & 0x23u) ||
        (profile.magicState & 0x80000u) ||
        !database_.PersistStackConsumption(client.characterId, *item, protocol::item_reason::useItem)) return true;

    const bool refreshesHp = refresh.target == CItemDefinitions::RefreshTarget::Hp;
    const auto maximum = refreshesHp ? profile.MaximumHp() : profile.MaximumMp();
    auto& current = refreshesHp ? profile.properties.currentHp : profile.properties.currentMp;
    const auto increased = current + static_cast<std::uint32_t>(refresh.amount);
    current = (std::min)(increased, maximum);

    const auto remaining = --item->quantity;
    const auto quantity = protocol::EncodeItemQuantityNotice(item->id, remaining, protocol::item_reason::useItem);
    if (!remaining) {
        inventory.erase(item);
    }

    const auto property = refreshesHp ? protocol::character_property::currentHp : protocol::character_property::currentMp;
    const auto notice = protocol::EncodePropertyWord(property, static_cast<std::uint16_t>(current));
    if (!QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true)) {
        return false;
    }
    if (refreshesHp && !QueuePartyMemberHealth(client, maximum)) {
        return false;
    }
    if (!QueueOutput(client, quantity.data(), static_cast<DWORD>(quantity.size()), true)) return false;
    if (definition.refreshEffect) {
        const auto effect = protocol::EncodeItemUseEffect(client.worldCharacterId, definition.refreshEffect);
        return BroadcastPlayerSightPacket(client, effect.data(), static_cast<DWORD>(effect.size()),
            profile.properties.x, profile.properties.y);
    }
    return true;
}

} // namespace mainsvrt
