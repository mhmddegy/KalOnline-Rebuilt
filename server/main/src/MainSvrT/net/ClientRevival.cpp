#include "ClientConnection.h"

#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/protocol/RevivalPointPackets.h"
#include "mainsvrt/world/CharacterExperience.h"
#include "mainsvrt/world/PlayerDeath.h"
#include "mainsvrt/world/RevivalPoints.h"
#include "mainsvrt/world/WorldMaps.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <algorithm>
#include <new>

namespace mainsvrt {
namespace {

constexpr std::uint32_t revivalScatterRadius = 32;

} // namespace

bool CClientListener::HandleRevivalPointSelection(Connection& client, std::uint8_t row,
                                                   const std::uint8_t* data, std::size_t size)
{
    std::uint8_t index = 0;
    RevivalPoint point{};
    if (!protocol::DecodeRevivalPointSelection(row, data, size, index)) return true;
    if (index == 6 && client.loadedCharacter->guildId == 0 && !guildRegistry_.Contains(0)) {
        const std::uint8_t notice[] = {4, 0, protocol::main_to_client::message,
                                       protocol::main_to_client::revival_point::denied};
        return QueueOutput(client,notice,sizeof notice,true);
    }
    if (LookupRevivalPoint(index, point) != RevivalPointStatus::Unprotected) return true;

    client.loadedCharacter->revivalId = index;
    const std::uint8_t notice[] = {4, 0, protocol::main_to_client::message,
                                   protocol::main_to_client::revival_point::selected};
    const bool queued = QueueOutput(client, notice, sizeof notice, true);
    // 464B30 writes after the notice, even when the output queue refuses it.
    database_.SaveRevivalPoint(client.characterId, index);
    return queued;
}

bool CClientListener::HandleRevivalRequest(Connection& client)
{
    const bool queued = BeginRevival(client);
    client.nextAttackAt = tickSource_();
    return queued;
}

bool CClientListener::HandleLinkedRevival(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (!data || size<5) return true;
    const auto mode=CClientHandshake::DecodeByte(row,data[0]);
    const auto actor=CClientHandshake::DecodeDword(row,data+1);
    auto& profile=*client.loadedCharacter;
    if (!(profile.transientState & character_transient_state::linkedRevivalOffer)) return true;
    profile.transientState &= ~character_transient_state::linkedRevivalOffer;
    if (profile.transientState & character_transient_state::pairedPvpDefeat) {
        const bool queued=SetGeneralState(client,character_state::knockedOut,false);
        profile.transientState &= ~character_transient_state::pairedPvpDefeat;
        return queued;
    }
    if (profile.CanAttack() || (GeneralState(client) & character_state::revivalPending) || !mode) return true;
    const auto peer=actor ? FindWorldCharacter(actor) : nullptr;
    if (actor) {
        // 40B110 maintains signed X/Y >>5 at player+144/+148; 464750
        // compares those tile coordinates, not the raw pixel coordinates.
        const auto tile=[](std::uint32_t coordinate) { return static_cast<std::int32_t>(coordinate) >> 5; };
        const auto dx=peer && peer->loadedCharacter ? static_cast<std::int64_t>(tile(profile.properties.x))-tile(peer->loadedCharacter->properties.x) : 0;
        const auto dy=peer && peer->loadedCharacter ? static_cast<std::int64_t>(tile(profile.properties.y))-tile(peer->loadedCharacter->properties.y) : 0;
        if (!peer || !peer->loadedCharacter || dx>10 || dx< -10 || dy>10 || dy< -10) {
            const std::uint8_t denied[]{4,0,protocol::main_to_client::message,71};
            return QueueOutput(client,denied,sizeof denied,true);
        }
    }
    bool queued=true;
    std::uint32_t terrain=0;
    maps_.ReadTileAttributes(profile.properties.map,profile.properties.x,profile.properties.y,terrain);
    const auto penalty=PlayerRevivalPenalty(profile,terrain);
    if (penalty.notify) {
        const auto reduced=penalty.amount-penalty.amount*50/100;
        const auto loss=ConsumeExperience(profile.properties.experience,reduced);
        const auto packet=protocol::EncodeExperienceNotice(profile.properties.experience,std::uint64_t{0}-loss);
        queued=QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true) && queued;
    }
    RemoveStateMarkers(client);
    profile.properties.currentMp=0;
    profile.properties.currentHp+=profile.linkedRevivalHp;
    if (static_cast<std::int32_t>(profile.properties.currentHp)>static_cast<std::int32_t>(profile.MaximumHp()))
        profile.properties.currentHp=profile.MaximumHp();
    auto notice=protocol::EncodePropertyWord(protocol::character_property::currentHp,static_cast<std::uint16_t>(profile.properties.currentHp));
    queued=QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true) && queued;
    queued=QueuePartyMemberHealth(client,profile.MaximumHp()) && queued;
    profile.properties.currentMp=profile.linkedRevivalMp;
    if (static_cast<std::int32_t>(profile.properties.currentMp)>static_cast<std::int32_t>(profile.MaximumMp()))
        profile.properties.currentMp=profile.MaximumMp();
    notice=protocol::EncodePropertyWord(protocol::character_property::currentMp,static_cast<std::uint16_t>(profile.properties.currentMp));
    queued=QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true) && queued;
    if (!(profile.magicState & 0x80000u) && profile.EnsureModifierState()) {
        bool created=false;
        try {
            if (profile.stateMarkers.AttachOrRefreshLinkedRevivalWeakness(tickSource_()+60000u,created) && created) {
                const ItemModifier physical{ItemModifierProperty::PhysicalAttack,-50,-50,0};
                const ItemModifier magicAttack{ItemModifierProperty::MagicAttack,-50,-50,0};
                queued=ApplyItemModifier(client,profile,physical,true) && queued;
                queued=ApplyItemModifier(client,profile,magicAttack,true) && queued;
                profile.magicState |= 0x20u;
                const auto magic=protocol::EncodePlayerMagicState(client.worldCharacterId,profile.magicState);
                queued=BroadcastPlayerSightPacket(client,magic.data(),static_cast<DWORD>(magic.size()),profile.properties.x,profile.properties.y) && queued;
            }
        } catch (const std::bad_alloc&) {}
    }
    if (peer) {
        profile.revivalPending=true;
        const auto& p=peer->loadedCharacter->properties;
        const SavedDestination destination{"",p.map,p.x,p.y,p.z};
        queued=QueueTravelOffer(client,destination) && queued;
    } else queued=SetGeneralState(client,character_state::knockedOut,false) && queued;
    client.entryProtected=true;
    client.nextAttackAt=tickSource_()+10000u;
    return queued;
}

bool CClientListener::BeginRevival(Connection& client)
{
    const auto character = client.loadedCharacter;
    auto& profile = *character;
    //464550 consumes this before ordinary HP/MP/EXP/travel revival.
    if (profile.transientState & character_transient_state::pairedPvpDefeat) {
        const bool queued = SetGeneralState(client,character_state::knockedOut,false);
        profile.transientState &= ~character_transient_state::pairedPvpDefeat;
        return queued;
    }
    RevivalPoint point{};
    if (profile.revivalPending ||
        LookupRevivalPoint(profile.revivalId, point) != RevivalPointStatus::Unprotected) {
        return true;
    }

    auto& properties = profile.properties;
    bool queued = true;
    const auto notify = [&](const auto& packet) {
        queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && queued;
    };
    properties.currentHp = profile.MaximumHp();
    notify(protocol::EncodePropertyWord(protocol::character_property::currentHp,
                                        static_cast<std::uint16_t>(properties.currentHp)));
    queued = QueuePartyMemberHealth(client, properties.currentHp) && queued;
    properties.currentMp = profile.MaximumMp();
    notify(protocol::EncodePropertyWord(protocol::character_property::currentMp,
                                        static_cast<std::uint16_t>(properties.currentMp)));
    profile.revivalPending = true;
    client.pendingTravel = {};

    std::uint32_t tileAttributes = 0;
    maps_.ReadTileAttributes(properties.map, properties.x, properties.y, tileAttributes);
    const auto penalty = PlayerRevivalPenalty(profile, tileAttributes);
    if (penalty.notify) {
        const auto loss = ConsumeExperience(properties.experience, penalty.amount);
        notify(protocol::EncodeExperienceNotice(properties.experience, std::uint64_t{0} - loss));
    }
    RemoveStateMarkers(client);

    constexpr auto scatterWidth = revivalScatterRadius * 2 + 1;
    const SavedDestination destination{"", static_cast<std::uint8_t>(point.map),
        point.x - revivalScatterRadius + random_.Next() % scatterWidth,
        point.y - revivalScatterRadius + random_.Next() % scatterWidth,
        point.z};
    return QueueTravelOffer(client, destination) && queued;
}

} // namespace mainsvrt
