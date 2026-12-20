#include "mainsvrt/world/PlayerRename.h"
#include <ctime>
#include "ClientConnection.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/world/PlayerDeath.h"

#include <new>

namespace mainsvrt {
bool CClientListener::ConsumeProtection58(Connection& client)
{
    auto& character = *client.loadedCharacter;
    auto* marker = character.stateMarkers.Find(protocol::StateMarkerType::ProtectionCharges58);
    if (!marker) return true;
    const auto value = --marker->remainingSeconds;
    if (!value) {
        const bool queued = RemoveExtendedStateMarker(client, character, marker->type, 0);
        character.stateMarkers.Remove(protocol::StateMarkerType::ProtectionCharges58);
        return queued;
    }
    const auto packet = protocol::EncodeEpochStateAdd(protocol::protectionCharges58Mask, value);
    const bool queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    database_.SaveStateMarker(client.characterId, marker->type, value, protocol::main_to_db::StateMarkerMode::Update);
    return queued;
}
bool CClientListener::ClearFreezeOnDamage(Connection& target)
{
    auto& victim = *target.loadedCharacter;
    if (!(victim.magicState & 0x200u)) return true;
    victim.magicState &= ~std::uint64_t{0x200};
    victim.freezeTracked = false;
    victim.freezeDeadline = victim.freezeRefreshes = 0;
    const auto state = protocol::EncodePlayerMagicState(target.worldCharacterId, victim.magicState);
    return BroadcastPlayerSightPacket(target, state.data(), static_cast<DWORD>(state.size()), victim.properties.x, victim.properties.y);
}

void CClientListener::AttachStateMarker(const Connection& client, protocol::StateMarkerType type, std::uint32_t remaining)
{
    auto& markers = client.loadedCharacter->stateMarkers;
    if (markers.Find(type)) return;
    database_.SaveStateMarker(client.characterId, type, remaining, protocol::main_to_db::StateMarkerMode::Insert);
    markers.Attach(type, remaining);
}
bool CClientListener::RemoveMovementBuff12(Connection& client, CharacterProfile& character, std::int32_t magnitude)
{
    character.magicState &= ~std::uint64_t{0x2000};
    const auto magic = protocol::EncodePlayerMagicState(client.worldCharacterId, character.magicState);
    const auto& p = character.properties;
    const bool sent = BroadcastPlayerSightPacket(client, magic.data(), static_cast<DWORD>(magic.size()), p.x, p.y);
    const ItemModifier modifier{ItemModifierProperty::MovementSpeed, magnitude, 0, 0};
    return ApplyItemModifier(client, character, modifier, false) && sent;
}
bool CClientListener::RemoveAttackBuff(Connection& client, CharacterProfile& character, protocol::StateMarkerType type, std::int32_t magnitude)
{
    const auto mask = type == protocol::StateMarkerType::PhysicalAttackBuff ? std::uint64_t{0x40} : std::uint64_t{0x80};
    if (!(character.magicState & mask)) return true;
    character.magicState &= ~mask;
    const auto magic = protocol::EncodePlayerMagicState(client.worldCharacterId,character.magicState);
    const auto& p = character.properties;
    const bool sent = BroadcastPlayerSightPacket(client,magic.data(),static_cast<DWORD>(magic.size()),p.x,p.y);
    const ItemModifier modifier{type == protocol::StateMarkerType::PhysicalAttackBuff ? ItemModifierProperty::PhysicalAttack : ItemModifierProperty::MagicAttack,magnitude,magnitude,0};
    return ApplyItemModifier(client,character,modifier,false) && sent;
}
bool CClientListener::AttachChant(Connection& client, protocol::StateMarkerType type, std::int32_t rank)
{
    using Marker = protocol::StateMarkerType;
    auto& character = *client.loadedCharacter;
    const bool defense = type == Marker::ChantProtect;
    const bool healing = type == Marker::ChantHealing;
    if (!healing && !character.EnsureModifierState()) return true;
    if (!character.stateMarkers.Attach(type, healing ? tickSource_()+3000u : 0)) return true;
    character.stateMarkers.Find(type)->magnitude = rank;
    bool queued = true;
    const auto r = static_cast<std::uint32_t>(rank);
    if (defense) {
        const ItemModifier modifier{ItemModifierProperty::Defense, static_cast<std::int32_t>(9u+7u*r),
            static_cast<std::int32_t>(9u+3u*r), 0};
        queued = ApplyItemModifier(client, character, modifier, true);
    } else if (!healing) {
        const auto property=type == Marker::ChantLightning ? ItemModifierProperty::LightningResistance :
            type == Marker::ChantIce ? ItemModifierProperty::IceResistance :
            type == Marker::ChantFire ? ItemModifierProperty::FireResistance :
            type == Marker::ChantAccuracy ? ItemModifierProperty::Hit : ItemModifierProperty::MaximumPhysicalAttack;
        const auto amount=type == Marker::ChantAccuracy ? 5u+5u*r : type == Marker::ChantBattle ? 25u+25u*r : 2u+3u*r;
        const ItemModifier modifier{property, static_cast<std::int32_t>(amount), 0, 1};
        queued = ApplyItemModifier(client, character, modifier, true);
        const auto mask=type == Marker::ChantLightning ? 0x40u : type == Marker::ChantIce ? 0x80u :
            type == Marker::ChantFire ? 0x100u : type == Marker::ChantAccuracy ? 0x200u : 0x400u;
        character.extendedMagicState |= mask;
        const auto state=protocol::EncodeExtendedState(static_cast<std::uint32_t>(character.extendedMagicState));
        return QueueOutput(client,state.data(),static_cast<DWORD>(state.size()),true) && queued;
    }
    character.magicState |= defense ? std::uint64_t{0x40000000} : std::uint64_t{0x400000000};
    const auto state = protocol::EncodePlayerMagicState(client.worldCharacterId, character.magicState);
    return BroadcastPlayerSightPacket(client, state.data(), static_cast<DWORD>(state.size()),
        character.properties.x, character.properties.y) && queued;
}

bool CClientListener::RemoveChant(Connection& client, protocol::StateMarkerType type)
{
    using Marker = protocol::StateMarkerType;
    auto& character = *client.loadedCharacter;
    const auto* marker = character.stateMarkers.Find(type);
    if (!marker) return true;
    const bool defense = type == Marker::ChantProtect;
    const bool healing = type == Marker::ChantHealing;
    const auto r = static_cast<std::uint32_t>(marker->magnitude);
    character.stateMarkers.Remove(type);
    bool queued = true;
    if (defense) {
        const ItemModifier modifier{ItemModifierProperty::Defense, static_cast<std::int32_t>(9u+7u*r),
            static_cast<std::int32_t>(9u+3u*r), 0};
        queued = ApplyItemModifier(client, character, modifier, false);
    } else if (!healing) {
        const auto property=type == Marker::ChantLightning ? ItemModifierProperty::LightningResistance :
            type == Marker::ChantIce ? ItemModifierProperty::IceResistance :
            type == Marker::ChantFire ? ItemModifierProperty::FireResistance :
            type == Marker::ChantAccuracy ? ItemModifierProperty::Hit : ItemModifierProperty::MaximumPhysicalAttack;
        const auto amount=type == Marker::ChantAccuracy ? 5u+5u*r : type == Marker::ChantBattle ? 25u+25u*r : 2u+3u*r;
        const ItemModifier modifier{property, static_cast<std::int32_t>(amount), 0, 1};
        queued = ApplyItemModifier(client, character, modifier, false);
        const auto mask=type == Marker::ChantLightning ? 0x40u : type == Marker::ChantIce ? 0x80u :
            type == Marker::ChantFire ? 0x100u : type == Marker::ChantAccuracy ? 0x200u : 0x400u;
        character.extendedMagicState &= ~static_cast<std::uint64_t>(mask);
        const auto state=protocol::EncodeExtendedState(static_cast<std::uint32_t>(character.extendedMagicState));
        return QueueOutput(client,state.data(),static_cast<DWORD>(state.size()),true) && queued;
    }
    character.magicState &= ~(defense ? std::uint64_t{0x40000000} : std::uint64_t{0x400000000});
    const auto state = protocol::EncodePlayerMagicState(client.worldCharacterId, character.magicState);
    return BroadcastPlayerSightPacket(client, state.data(), static_cast<DWORD>(state.size()),
        character.properties.x, character.properties.y) && queued;
}

bool CClientListener::AttachGroupTwoBuff(Connection& client, protocol::StateMarkerType type,
                                        std::uint32_t durationMs, std::int32_t magnitude)
{
    auto& character = *client.loadedCharacter;
    try {
        if ((!protocol::IsCocoonSelfBuff(type) && !character.EnsureModifierState()) ||
            !character.stateMarkers.AttachGroupTwoBuff(type, tickSource_() + durationMs, magnitude)) return true;
    } catch (const std::bad_alloc&) {
        // The original still pays and announces a valid cast when attachment fails.
        return true;
    }
    return ApplyGroupTwoBuff(client, type, magnitude, true);
}

bool CClientListener::ApplyGroupTwoBuff(Connection& client, protocol::StateMarkerType type, std::int32_t magnitude, bool apply, std::int32_t secondaryMagnitude)
{
    using Marker = protocol::StateMarkerType;
    if (type == Marker::StrengthenStrength || type == Marker::StrengthenHealth ||
        type == Marker::StrengthenDexterity || type == Marker::StrengthenIntelligence || type == Marker::StrengthenFatal) {
        auto& character = *client.loadedCharacter;
        const auto property = type == Marker::StrengthenStrength ? ItemModifierProperty::Strength :
            type == Marker::StrengthenHealth ? ItemModifierProperty::Health :
            type == Marker::StrengthenDexterity ? ItemModifierProperty::Dexterity :
            type == Marker::StrengthenIntelligence ? ItemModifierProperty::Intelligence : ItemModifierProperty::Internal31;
        const auto mask = type == Marker::StrengthenStrength ? 1u : type == Marker::StrengthenHealth ? 2u :
            type == Marker::StrengthenDexterity ? 4u : type == Marker::StrengthenIntelligence ? 8u : 16u;
        if (apply) character.extendedMagicState |= mask;
        else character.extendedMagicState &= ~static_cast<std::uint64_t>(mask);
        const auto state = protocol::EncodeExtendedState(static_cast<std::uint32_t>(character.extendedMagicState));
        const bool queued = QueueOutput(client, state.data(), static_cast<DWORD>(state.size()), true);
        return ApplyItemModifier(client, character, ItemModifier{property, magnitude, 0, type == Marker::StrengthenFatal ? 0 : 1}, apply) && queued;
    }
    if (type == Marker::AuraDefense) {
        auto& character=*client.loadedCharacter;
        if (apply) character.magicState |= std::uint64_t{0x200000000};
        else character.magicState &= ~std::uint64_t{0x200000000};
        const auto state=protocol::EncodePlayerMagicState(client.worldCharacterId,character.magicState);
        const auto& p=character.properties;
        const bool queued=BroadcastPlayerSightPacket(client,state.data(),static_cast<DWORD>(state.size()),p.x,p.y);
        const auto rank=static_cast<std::uint32_t>(magnitude);
        const ItemModifier defense{ItemModifierProperty::Defense,static_cast<std::int32_t>(5u+30u*rank),
            static_cast<std::int32_t>(5u+20u*rank),1};
        return ApplyItemModifier(client,character,defense,apply) && queued;
    }
    if (type == Marker::ShieldResilience) {
        auto& character=*client.loadedCharacter;
        if (apply) character.extendedMagicState |= 0x800u;
        else character.extendedMagicState &= ~std::uint64_t{0x800};
        const auto state=protocol::EncodeExtendedState(static_cast<std::uint32_t>(character.extendedMagicState));
        const bool queued=QueueOutput(client,state.data(),static_cast<DWORD>(state.size()),true);
        return ApplyItemModifier(client,character,ItemModifier{ItemModifierProperty::Defense,350,300,1},apply) && queued;
    }
    if (type == Marker::Berserk) {
        auto& character = *client.loadedCharacter;
        const auto rank=static_cast<std::uint32_t>(magnitude);
        const auto attack=static_cast<std::int32_t>(5u+6u*rank);
        const auto defense=static_cast<std::int32_t>(0u-(3u+2u*rank));
        bool queued=ApplyItemModifier(client,character,ItemModifier{ItemModifierProperty::PhysicalAttack,attack,attack,0},apply);
        queued=ApplyItemModifier(client,character,ItemModifier{ItemModifierProperty::Defense,defense,defense,0},apply) && queued;
        if (apply) character.extendedMagicState |= 0x20u;
        else character.extendedMagicState &= ~std::uint64_t{0x20};
        const auto state=protocol::EncodeExtendedState(static_cast<std::uint32_t>(character.extendedMagicState));
        return QueueOutput(client,state.data(),static_cast<DWORD>(state.size()),true) && queued;
    }
    if (type == Marker::ReinforceDefense) {
        auto& character = *client.loadedCharacter;
        if (apply) character.magicState |= std::uint64_t{0x20000000};
        else character.magicState &= ~std::uint64_t{0x20000000};
        const auto state = protocol::EncodePlayerMagicState(client.worldCharacterId, character.magicState);
        const auto& p = character.properties;
        const bool queued = BroadcastPlayerSightPacket(client, state.data(), static_cast<DWORD>(state.size()), p.x, p.y);
        const auto rank = static_cast<std::uint32_t>(magnitude);
        const ItemModifier defense{ItemModifierProperty::Defense, static_cast<std::int32_t>(14u+7u*rank),
            static_cast<std::int32_t>(14u+3u*rank), 0};
        return ApplyItemModifier(client, character, defense, apply) && queued;
    }
    if (type == Marker::StoneShield) {
        auto& character = *client.loadedCharacter;
        const ItemModifier absorption{ItemModifierProperty::Absorption, magnitude, 0, 1};
        const ItemModifier defense{ItemModifierProperty::Defense, secondaryMagnitude, secondaryMagnitude, 1};
        bool queued = ApplyItemModifier(client, character, absorption, apply);
        queued = ApplyItemModifier(client, character, defense, apply) && queued;
        if (apply) character.magicState |= std::uint64_t{4};
        else character.magicState &= ~std::uint64_t{4};
        const auto packet = protocol::EncodePlayerMagicState(client.worldCharacterId, character.magicState);
        const auto& p = character.properties;
        return BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), p.x, p.y) && queued;
    }
    if (type == Marker::EnchantWeapon) {
        auto& character = *client.loadedCharacter;
        const ItemModifier physical{ItemModifierProperty::PhysicalAttack, magnitude, magnitude, 1};
        const ItemModifier magicAttack{ItemModifierProperty::MagicAttack, magnitude, magnitude, 1};
        bool queued = ApplyItemModifier(client, character, physical, apply);
        queued = ApplyItemModifier(client, character, magicAttack, apply) && queued;
        if (apply) character.magicState |= std::uint64_t{1} << 32;
        else character.magicState &= ~(std::uint64_t{1} << 32);
        const auto packet = protocol::EncodePlayerMagicState(client.worldCharacterId, character.magicState);
        const auto& p = character.properties;
        return BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), p.x, p.y) && queued;
    }
    if (type == Marker::ArcherFatalChance) {
        auto& character = *client.loadedCharacter;
        const ItemModifier fatal{ItemModifierProperty::Internal31, 2 * magnitude + 3, 0, 0};
        const ItemModifier hit{ItemModifierProperty::Hit, magnitude, 0, 1};
        bool queued = ApplyItemModifier(client, character, fatal, apply);
        queued = ApplyItemModifier(client, character, hit, apply) && queued;
        if (apply) character.magicState |= std::uint64_t{0x10};
        else character.magicState &= ~std::uint64_t{0x10};
        const auto packet = protocol::EncodePlayerMagicState(client.worldCharacterId, character.magicState);
        const auto& p = character.properties;
        return BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), p.x, p.y) && queued;
    }
    std::uint64_t mask;
    ItemModifier modifier;
    switch (type) {
    case Marker::WildAccuracy:
        mask = 0x400;
        modifier = {ItemModifierProperty::Hit, magnitude, 0, 1};
        break;
    case Marker::WildStrength:
        mask = 0x800;
        modifier = {ItemModifierProperty::MinimumPhysicalAttack, magnitude, 0, 1};
        break;
    case Marker::KnightProtect:
        mask = protocol::knightProtectMagicMask;
        modifier = {ItemModifierProperty::Internal37, magnitude, 0, 0};
        break;
    case Marker::ProtectRange:
        mask = protocol::protectRangeMagicMask;
        break;
    case Marker::CocoonSureCritical:
        mask = protocol::cocoonSureCriticalMagicMask;
        break;
    case Marker::CocoonFury:
        mask = protocol::cocoonFuryMagicMask;
        break;
    default:
        return true;
    }
    auto& character = *client.loadedCharacter;
    if (apply) {
        character.magicState |= mask;
    } else {
        if (!(character.magicState & mask)) return true;
        character.magicState &= ~mask;
    }
    const auto magic = protocol::EncodePlayerMagicState(client.worldCharacterId, character.magicState);
    const auto& p = character.properties;
    const bool sent = BroadcastPlayerSightPacket(client, magic.data(), static_cast<DWORD>(magic.size()), p.x, p.y);
    return (type == Marker::ProtectRange || protocol::IsCocoonSelfBuff(type) ||
        ApplyItemModifier(client, character, modifier, apply)) && sent;
}

bool CClientListener::RemoveGroupTwoBuff(Connection& client, protocol::StateMarkerType type)
{
    auto& markers = client.loadedCharacter->stateMarkers;
    const auto* marker = markers.Find(type);
    if (!marker) return true;
    const auto magnitude = marker->magnitude;
    const auto secondaryMagnitude = marker->secondaryMagnitude;
    markers.Remove(type);
    return ApplyGroupTwoBuff(client, type, magnitude, false, secondaryMagnitude);
}

bool CClientListener::RemoveGroupTwoBuffs(Connection& client)
{
    auto& markers = client.loadedCharacter->stateMarkers;
    bool queued = true;
    for (std::size_t index = 0; index < markers.Size();) {
        const auto type = markers.At(index).type;
        if (protocol::IsGroupTwoBuff(type)) {
            queued = RemoveGroupTwoBuff(client, type) && queued;
        } else ++index;
    }
    return queued;
}
bool CClientListener::RemoveLinkedRevivalWeakness(Connection& client, CharacterProfile& character)
{
    const ItemModifier physical{ItemModifierProperty::PhysicalAttack,-50,-50,0};
    const ItemModifier magicAttack{ItemModifierProperty::MagicAttack,-50,-50,0};
    bool queued=ApplyItemModifier(client,character,physical,false);
    queued=ApplyItemModifier(client,character,magicAttack,false) && queued;
    character.magicState &= ~std::uint64_t{0x20};
    const auto magic=protocol::EncodePlayerMagicState(client.worldCharacterId,character.magicState);
    return BroadcastPlayerSightPacket(client,magic.data(),static_cast<DWORD>(magic.size()),character.properties.x,character.properties.y) && queued;
}
bool CClientListener::RemoveRestBuff(Connection& client, CharacterProfile& character, protocol::StateMarkerType type)
{
    character.magicState &= ~(type==protocol::StateMarkerType::RestHpBuff ? std::uint64_t{0x100000} : std::uint64_t{0x200000});
    const auto magic=protocol::EncodePlayerMagicState(client.worldCharacterId,character.magicState);
    return BroadcastPlayerSightPacket(client,magic.data(),static_cast<DWORD>(magic.size()),character.properties.x,character.properties.y);
}
bool CClientListener::RemoveRestBuffs(Connection& client)
{
    auto& character=*client.loadedCharacter;
    bool queued=true;
    for (const auto type : {protocol::StateMarkerType::RestHpBuff,protocol::StateMarkerType::RestMpBuff}) {
        const auto mask=type==protocol::StateMarkerType::RestHpBuff ? std::uint64_t{0x100000} : std::uint64_t{0x200000};
        if ((character.magicState & mask) && character.stateMarkers.Find(type)) {
            queued=RemoveRestBuff(client,character,type) && queued;
            character.stateMarkers.Remove(type);
        }
    }
    return queued;
}
bool CClientListener::HandlePaidDeathBuffPurchase(Connection& client, std::uint8_t row,
    const std::uint8_t* data, std::size_t size)
{
    protocol::PaidDeathBuffRequest request;
    if (!protocol::DecodePaidDeathBuffRequest(row,data,size,request)) return true;
    auto& character = *client.loadedCharacter;
    const auto plan = PlanPaidDeathBuffPurchase(character.properties.level,request.selection,request.hours);
    if (!plan.fee) return true;
    using Marker = protocol::StateMarkerType;
    const auto type = request.selection ? Marker::DeathCountProtection : Marker::DeathExperienceProtection;
    const auto mask = protocol::PaidDeathBuffMask(type);
    if (character.extendedMagicState & mask) return true;
    const auto walletId = character.currencyItemId;
    const auto wallet = protocol::FindInventoryPosition(character.inventory,walletId);
    if (!walletId || wallet == character.inventory.end() || wallet->id != walletId || !wallet->currency ||
        !wallet->SupportsGenericItemOperations() || wallet->quantity < plan.fee || (wallet->quantity & 0x80000000u)) return true;

    const bool debited = ConsumeOwnedItem(client,walletId,plan.fee,protocol::item_reason::buyPaidDeathBuff);
    // 46BF02 debits first. The group-64 effect admission can still reject the clone.
    return AttachPaidDeathBuff(client,type,plan.remainingSeconds) && debited;
}

bool CClientListener::AttachPaidDeathBuff(Connection& client, protocol::StateMarkerType type, std::uint32_t remaining)
{
    auto& character = *client.loadedCharacter;
    if (character.magicState & 0x80000u) return true;
    try {
        if (!character.stateMarkers.Attach(type,remaining)) return true;
    } catch (const std::bad_alloc&) {
        return true;
    }
    const auto mask = protocol::PaidDeathBuffMask(type);
    character.extendedMagicState |= mask;
    const auto packet = protocol::EncodeEpochStateAdd(mask,remaining);
    const bool queued = QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
    database_.SaveStateMarker(client.characterId,type,remaining,protocol::main_to_db::StateMarkerMode::Insert);
    return queued;
}

bool CClientListener::RemoveStateMarkers(Connection& client, bool removeMovementBuff, bool removePaidBuffs)
{
    auto& character = *client.loadedCharacter;
    auto& markers = character.stateMarkers;
    const auto snapshot = markers;
    bool queued = true;
    for (const auto& marker : snapshot) {
        if (marker.type==protocol::StateMarkerType::LinkedRevivalWeakness) {
            if (removeMovementBuff) {
                queued=RemoveLinkedRevivalWeakness(client,character) && queued;
                markers.Remove(marker.type);
            }
            continue;
        }
        if (marker.type == protocol::StateMarkerType::RestHpBuff || marker.type == protocol::StateMarkerType::RestMpBuff) {
            if (removeMovementBuff) {
                queued=RemoveRestBuff(client,character,marker.type) && queued;
                markers.Remove(marker.type);
            }
            continue;
        }
        if (marker.type == protocol::StateMarkerType::PhysicalAttackBuff || marker.type == protocol::StateMarkerType::MagicAttackBuff) {
            if (removeMovementBuff) {
                queued = RemoveAttackBuff(client,character,marker.type,marker.magnitude) && queued;
                markers.Remove(marker.type);
            }
            continue;
        }
        if (marker.type == protocol::StateMarkerType::MovementBuff12) {
            if (removeMovementBuff) {
                RemoveMovementBuff12(client, character, marker.magnitude);
                markers.Remove(marker.type);
            }
            continue;
        }
        if (protocol::IsGroupTwoBuff(marker.type)) {
            if (removeMovementBuff && removePaidBuffs) queued = RemoveGroupTwoBuff(client, marker.type) && queued;
            continue;
        }
        if (protocol::PaidDeathBuffMask(marker.type)) {
            if (removePaidBuffs) {
                queued = RemoveExtendedStateMarker(client,character,marker.type,marker.remainingSeconds) && queued;
                markers.Remove(marker.type);
            }
            continue;
        }
        if (protocol::IsEpochStateMarker(marker.type) || protocol::TimedCombatBuffMask(marker.type) ||
            marker.type == protocol::StateMarkerType::ProtectionCharges58) continue; // Group 32 survives revival256.
        database_.SaveStateMarker(client.characterId, marker.type, marker.remainingSeconds,
            protocol::main_to_db::StateMarkerMode::Delete);
        markers.Remove(marker.type);
    }
    return queued;
}

bool CClientListener::RemovePaidDeathBuffs(Connection& client)
{
    auto& character = *client.loadedCharacter;
    auto& markers = character.stateMarkers;
    bool queued = true;
    for (std::size_t index = 0; index < markers.Size();) {
        const auto marker = markers.At(index);
        if (protocol::PaidDeathBuffMask(marker.type)) {
            queued = RemoveExtendedStateMarker(client,character,marker.type,marker.remainingSeconds) && queued;
            markers.RemoveAt(index);
        } else ++index;
    }
    return queued;
}
bool CClientListener::VisitStateMarkers(Connection& client)
{
    const auto character = client.loadedCharacter;
    auto& markers = character->stateMarkers;
    bool queued = true;
    const auto poisonNow = tickSource_();
    if (character->poisonTracked && (character->magicState & 0x1000u)) {
        if (static_cast<std::int32_t>(poisonNow - character->poisonNextTick) >= 0) {
            auto& hp = character->properties.currentHp;
            if (hp > 1u) {
                const auto damage = (std::min)(hp - 1u,
                    static_cast<std::uint32_t>((std::max)(character->poisonDamage, 0)));
                hp -= damage;
                const auto notice = protocol::EncodePropertyWord(protocol::character_property::currentHp, static_cast<std::uint16_t>(hp));
                queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && queued;
                const auto effect = protocol::EncodeAreaSkillDamage(13, client.worldCharacterId, client.worldCharacterId,
                    static_cast<std::uint16_t>(damage), 0, protocol::main_to_client::skill_effect::Form::PoisonDamage);
                queued = QueueOutput(client, effect.data(), static_cast<DWORD>(effect.size()), true) && queued;
            }
            character->poisonNextTick = poisonNow + 2000u;
        }
        if (static_cast<std::int32_t>(poisonNow - character->poisonDeadline) >= 0) {
            character->magicState &= ~std::uint64_t{0x1000};
            const auto state = protocol::EncodePlayerMagicState(client.worldCharacterId, character->magicState);
            const auto& p = character->properties;
            queued = BroadcastPlayerSightPacket(client, state.data(), static_cast<DWORD>(state.size()), p.x, p.y) && queued;
        }
    }
    if (character->IceSlowExpired(tickSource_())) {
        const ItemModifier movement{ItemModifierProperty::MovementSpeed, character->iceSlowMagnitude, 0, 0};
        queued = ApplyItemModifier(client, *character, movement, false) && queued;
        character->iceSlowMagnitude = 0;
        character->iceSlowActive = false;
        character->magicState &= ~std::uint64_t{2};
        const auto magic = protocol::EncodePlayerMagicState(client.worldCharacterId, character->magicState);
        const auto& p = character->properties;
        queued = BroadcastPlayerSightPacket(client, magic.data(), static_cast<DWORD>(magic.size()), p.x, p.y) && queued;
    }
    if (character->ExpireFreeze(tickSource_())) {
        const auto magic = protocol::EncodePlayerMagicState(client.worldCharacterId, character->magicState);
        const auto& p = character->properties;
        queued = BroadcastPlayerSightPacket(client, magic.data(), static_cast<DWORD>(magic.size()), p.x, p.y) && queued;
    }
    if (character->ExpireStun(tickSource_())) {
        const auto magic = protocol::EncodePlayerMagicState(client.worldCharacterId, character->magicState);
        const auto& p = character->properties;
        queued = BroadcastPlayerSightPacket(client, magic.data(), static_cast<DWORD>(magic.size()), p.x, p.y) && queued;
    }
    for (std::size_t i = 0; i < markers.Size();) {
        auto& marker = markers.At(i);
        if (marker.type==protocol::StateMarkerType::LinkedRevivalWeakness) {
            const auto delta=marker.remainingSeconds-tickSource_();
            if (delta==0 || (delta & 0x80000000u)) {
                queued=RemoveLinkedRevivalWeakness(client,*character) && queued;
                markers.RemoveAt(i);
            } else ++i;
        } else if (marker.type == protocol::StateMarkerType::RestHpBuff || marker.type == protocol::StateMarkerType::RestMpBuff) {
            const bool hp=marker.type==protocol::StateMarkerType::RestHpBuff;
            auto& current=hp ? character->properties.currentHp : character->properties.currentMp;
            const auto maximum=hp ? character->MaximumHp() : character->MaximumMp();
            current+=static_cast<std::uint32_t>(marker.magnitude);
            if (static_cast<std::int32_t>(current)>static_cast<std::int32_t>(maximum)) current=maximum;
            const auto notice=protocol::EncodePropertyWord(hp ? protocol::character_property::currentHp : protocol::character_property::currentMp,static_cast<std::uint16_t>(current));
            queued=QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true) && queued;
            if (hp) queued=QueuePartyMemberHealth(client,maximum) && queued;
            const auto delta=marker.remainingSeconds-tickSource_();
            if (delta==0 || (delta & 0x80000000u)) {
                queued=RemoveRestBuff(client,*character,marker.type) && queued;
                markers.RemoveAt(i);
            } else ++i;
        } else if (marker.type == protocol::StateMarkerType::PhysicalAttackBuff || marker.type == protocol::StateMarkerType::MagicAttackBuff) {
            const auto delta = marker.remainingSeconds - tickSource_();
            if (delta == 0 || (delta & 0x80000000u)) {
                queued = RemoveAttackBuff(client,*character,marker.type,marker.magnitude) && queued;
                markers.RemoveAt(i);
            } else ++i;
        } else if (protocol::IsGroupTwoBuff(marker.type)) {
            if (static_cast<std::int32_t>(marker.remainingSeconds - tickSource_()) <= 0) {
                queued = RemoveGroupTwoBuff(client, marker.type) && queued;
            } else ++i;
        } else if (marker.type == protocol::StateMarkerType::MovementBuff12) {
            const auto delta = marker.remainingSeconds - tickSource_();
            if (delta == 0 || (delta & 0x80000000u)) {
                queued = RemoveMovementBuff12(client, *character, marker.magnitude) && queued;
                markers.RemoveAt(i);
            } else ++i;
        } else if (marker.type == protocol::StateMarkerType::ChantHealing) {
            const auto now = tickSource_();
            if (now >= marker.remainingSeconds) {
                auto& hp = character->properties.currentHp;
                const auto maximum = character->MaximumHp();
                if (character->CanAttack() && hp < maximum) {
                    const auto amount = 4u + 8u*static_cast<std::uint32_t>(marker.magnitude) + random_.Next()%7u;
                    hp = (std::min)(maximum, hp + amount);
                    const auto notice = protocol::EncodePropertyWord(protocol::character_property::currentHp, static_cast<std::uint16_t>(hp));
                    queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && queued;
                    queued = QueuePartyMemberHealth(client, maximum) && queued;
                }
                marker.remainingSeconds = now + 3000u;
            }
            ++i;
        } else if (protocol::IsChant(marker.type)) {
            ++i; // Group16 chant persists until explicit ownership cleanup.
        } else if (marker.type == protocol::StateMarkerType::ProtectionCharges58) {
            ++i; // Original group32 effect stores charges, not elapsed seconds.
        } else if (protocol::IsEpochStateMarker(marker.type)) {
            if (PlayerRenameEffectExpired(marker.EpochExpiry(), static_cast<std::uint32_t>(_time32(nullptr)))) {
                queued = RemoveExtendedStateMarker(client, *character, marker.type, marker.EpochExpiry()) && queued;
                markers.RemoveAt(i);
            } else ++i;
        } else {
            --marker.remainingSeconds; //Original DWORD zero wraps before the check.
            if (!marker.remainingSeconds) {
                if (protocol::PaidDeathBuffMask(marker.type) || protocol::TimedCombatBuffMask(marker.type)) {
                    queued = RemoveExtendedStateMarker(client,*character,marker.type,0) && queued;
                    if (marker.type == protocol::StateMarkerType::HealthBuff107) {
                        const ItemModifier modifier{ItemModifierProperty::Health, marker.magnitude, 0, 1};
                        queued = ApplyItemModifier(client,*character,modifier,false) && queued;
                    }
                } else database_.SaveStateMarker(client.characterId, marker.type, 0, protocol::main_to_db::StateMarkerMode::Delete);
                markers.RemoveAt(i);
            } else {
                if (marker.remainingSeconds % 60 == 0)
                    database_.SaveStateMarker(client.characterId, marker.type, marker.remainingSeconds,
                        protocol::main_to_db::StateMarkerMode::Update);
                ++i;
            }
        }
    }
    return queued;
}
void CClientListener::SaveStateMarkers(const Connection& client)
{
    for (const auto& marker : client.loadedCharacter->stateMarkers) {
        if (protocol::IsChant(marker.type) || protocol::IsEpochStateMarker(marker.type) || marker.type == protocol::StateMarkerType::MovementBuff12 ||
            marker.type == protocol::StateMarkerType::LinkedRevivalWeakness || protocol::IsGroupTwoBuff(marker.type) ||
            marker.type == protocol::StateMarkerType::PhysicalAttackBuff || marker.type == protocol::StateMarkerType::MagicAttackBuff ||
            marker.type == protocol::StateMarkerType::RestHpBuff || marker.type == protocol::StateMarkerType::RestMpBuff) continue;
        database_.SaveStateMarker(client.characterId, marker.type, marker.remainingSeconds,
            protocol::main_to_db::StateMarkerMode::Update);
    }
}
} // namespace mainsvrt
