#include "ClientConnection.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/NpcInteraction.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/ServiceActors.h"
#include "mainsvrt/world/WorldMaps.h"

#include <algorithm>
#include <new>

namespace mainsvrt {

bool CClientListener::HandleNpcInteraction(Connection& client, std::uint32_t actorId, bool quote)
{
    const auto* actor = serviceActors_.Find(actorId);
    if (!actor) {
        return true;
    }
    if (quote) {
        auto rate = protocol::main_to_client::npc::neutralTaxRate;
        database_.TryGetCastleRate(actor->castleId, rate);
        const auto packet = protocol::EncodeNpcTaxQuote(rate);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    const auto& position = client.loadedCharacter->properties;
    if (!serviceActors_.CanReply(actorId, position.x, position.y)) {
        return true;
    }
    if (actor->kind == 3) {
        return ProceedQuest(client, actor->questKey);
    }
    if (actor->kind == service_actor_kind::siegeService) {
        const auto packet = protocol::EncodeSiegeNpcPage(protocol::main_to_client::npc::initialSiegeState,
                                                          static_cast<std::uint32_t>(actor->html));
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    if (!service_actor_kind::HasPlainPage(actor->kind)) {
        return true;
    }
    const auto packet = protocol::EncodeNpcPage(static_cast<std::uint32_t>(actor->html));
    return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::HandleNpcAction(Connection& client, std::uint32_t actorId)
{
    const auto* actor = serviceActors_.Find(actorId);
    const auto& position = client.loadedCharacter->properties;
    if (!actor || !serviceActors_.CanReply(actorId, position.x, position.y)) return true;
    if (actor->kind == service_actor_kind::sealScenario) return ActivateNpcSeal(client, *actor);
    if (actor->kind == service_actor_kind::timedScenario) return ActivateNpcScenario(client, *actor);
    if (actor->kind != service_actor_kind::randomTravel) return true;
    WorldDestination target;
    if (!ChooseNpcTravelDestination(*actor,[this] { return random_.Next(); },target)) return true;
    if (target.map == -1) {
        log_.Add(CLog::Error,"Map# Is -1. (PID:%d  UID :%d)",client.characterId,client.accountId);
        return true;
    }
    if (target.map < 0 || target.map > 255 || target.x < 0 || target.y < 0) return true;
    return QueueTravelOffer(client,{"",static_cast<std::uint8_t>(target.map),static_cast<std::uint32_t>(target.x),
        static_cast<std::uint32_t>(target.y),0});
}

bool CClientListener::ActivateNpcSeal(Connection& client, const ServiceActor& actor)
{
    using namespace protocol::main_to_client::npc;
    const auto slot = actor.scenario[0];
    if (slot < 0 || slot >= 8) return true;
    const auto bit = static_cast<std::uint8_t>(1u << static_cast<unsigned>(slot));
    if (npcSealMask_ & bit) {
        const std::uint8_t notice[] = {4, 0, protocol::main_to_client::message, sealAlreadyActive};
        return QueueOutput(client, notice, sizeof notice, true);
    }
    // The original starts a multi-stage map event when all eight are active.
    // Keep the eighth activation fenced until its special monster owner is recovered.
#ifndef MAINSVRT_SEAL_EVENT_FIXTURE
    if (static_cast<std::uint8_t>(npcSealMask_ | bit) == 0xffu) return true;
#endif
    const auto required = actor.scenario[1];
    const auto& inventory = client.loadedCharacter->inventory;
    const auto item = std::find_if(inventory.begin(), inventory.end(), [&](const protocol::InventoryItem& owned) {
        return owned.index == required && static_cast<std::int32_t>(owned.quantity) > 0;
    });
    if (item == inventory.end()) {
        const auto notice = protocol::EncodeNpcScenarioNotice(sealMissingItem, static_cast<std::uint16_t>(required));
        return QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true);
    }
    if (!item->SupportsGenericItemOperations()) return true;
    try {
        const auto inserted = npcScenarioDeadlines_.emplace(actor.id, 0);
        if (!inserted.second) return true;
        const auto queued = ChangeOwnedItem(client, item->id, -1, protocol::main_to_db::npc::scenarioItemReason);
        inserted.first->second = tickSource_() + 600000u;
        npcSealMask_ |= bit;
        sealActorStates_[actor.id] = sealActiveState;
        PublishNpcSeal(actor, true);
        if (npcSealMask_ == 0xffu && actor.map >= 0 && actor.map < 256) {
            const auto transition = sealEvents_[static_cast<std::size_t>(actor.map)].Start(tickSource_());
            DispatchSealEventTransition(transition, {
                [this](bool central, std::uint32_t bits, bool add) { PublishSealStageActors(central, bits, add); },
                [this, &actor](std::uint8_t state, std::uint8_t notice) { PublishSealMapState(actor.map, state, notice); },
                [] {}});
        }
        return queued;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void CClientListener::PublishNpcSeal(const ServiceActor& actor, bool active)
{
    using namespace protocol::main_to_client::npc;
    const auto known = sealActorStates_.find(actor.id);
    const auto actorState = known == sealActorStates_.end() ? (active ? sealActiveState : 0u) : known->second;
    const auto state = protocol::EncodePlayerState(actor.id, actorState);
    BroadcastWorldSightPacket(actor.x, actor.y, state.data(), static_cast<DWORD>(state.size()));
    const auto notice = protocol::EncodeNpcScenarioNotice(active ? sealStarted : sealEnded,
        static_cast<std::uint16_t>(actor.scenario[1]));
    for (const auto& entry : loadedCharacterSessions_) {
        const auto recipient = FindLoadedCharacter(entry.first);
        if (recipient && !recipient->finishAfterWrite && recipient->loadedCharacter->properties.map == actor.map) {
            QueueOutput(*recipient, notice.data(), static_cast<DWORD>(notice.size()), true);
        }
    }
}

bool CClientListener::ActivateNpcScenario(Connection& client, const ServiceActor& actor)
{
    if (npcScenarioDeadlines_.count(actor.id)) return true;
    const auto requiredPrototype = actor.scenario[1];
    const auto& inventory = client.loadedCharacter->inventory;
    const auto item = std::find_if(inventory.begin(), inventory.end(), [&](const protocol::InventoryItem& owned) {
        return owned.index == requiredPrototype && static_cast<std::int32_t>(owned.quantity) > 0;
    });
    if (item == inventory.end()) {
        const auto packet = protocol::EncodeNpcScenarioNotice(protocol::main_to_client::npc::scenarioMissingItem,
            static_cast<std::uint16_t>(requiredPrototype));
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    if (!item->SupportsGenericItemOperations()) return true;

    // Reserve the active slot before debiting. A DWORD deadline can wrap to zero.
    auto deadline = npcScenarioDeadlines_.end();
    try {
        deadline = npcScenarioDeadlines_.emplace(actor.id, 0).first;
    } catch (const std::bad_alloc&) {
        return false;
    }
    const auto queued = ChangeOwnedItem(client, item->id, -1, protocol::main_to_db::npc::scenarioItemReason);
    deadline->second = tickSource_() + 1000u * static_cast<std::uint32_t>(actor.scenario[0]);
    PublishNpcScenario(actor, true);
    return queued;
}

void CClientListener::PublishNpcScenario(const ServiceActor& actor, bool active)
{
    using namespace protocol::main_to_client::npc;
    const auto state = protocol::EncodePlayerState(actor.id, active ? scenarioActiveState : 0);
    BroadcastWorldSightPacket(actor.x, actor.y, state.data(), static_cast<DWORD>(state.size()));

    const auto notice = protocol::EncodeNpcScenarioNotice(active ? scenarioStarted : scenarioEnded,
        static_cast<std::uint16_t>(actor.id));
    for (const auto& entry : loadedCharacterSessions_) {
        const auto recipient = FindLoadedCharacter(entry.first);
        if (recipient && !recipient->finishAfterWrite && recipient->loadedCharacter->properties.map == actor.map) {
            QueueOutput(*recipient, notice.data(), static_cast<DWORD>(notice.size()), true);
        }
    }
}

void CClientListener::VisitNpcScenarios()
{
    const auto now = tickSource_();
    VisitSealEvents(now);
    for (auto entry = npcScenarioDeadlines_.begin(); entry != npcScenarioDeadlines_.end();) {
        if (now < entry->second) {
            ++entry;
            continue;
        }
        const auto* actor = serviceActors_.Find(entry->first);
        entry = npcScenarioDeadlines_.erase(entry);
        if (actor && actor->kind == service_actor_kind::sealScenario) {
            if (actor->scenario[0] >= 0 && actor->scenario[0] < 8)
                npcSealMask_ &= static_cast<std::uint8_t>(~(1u << static_cast<unsigned>(actor->scenario[0])));
            sealActorStates_[actor->id] &= ~std::uint32_t{1};
            PublishNpcSeal(*actor, false);
        } else if (actor) {
            PublishNpcScenario(*actor, false);
        }
    }
}

void CClientListener::PublishSealMapState(int map, std::uint8_t state, std::uint8_t notice)
{
    const std::uint8_t packet[] = {5, 0, protocol::main_to_client::mapState, state, notice};
    for (const auto& entry : loadedCharacterSessions_) {
        const auto recipient = FindLoadedCharacter(entry.first);
        if (recipient && !recipient->finishAfterWrite && recipient->loadedCharacter->properties.map == map)
            QueueOutput(*recipient, packet, sizeof packet, true);
    }
}

void CClientListener::PublishSealStageActors(bool central, std::uint32_t bits, bool add)
{
    std::array<const ServiceActor*, 9> slots{};
    for (const auto& actor : serviceActors_.Actors()) {
        if (actor.placed && actor.kind == service_actor_kind::sealScenario &&
            actor.scenario[0] >= 0 && actor.scenario[0] < 9)
            slots[static_cast<std::size_t>(actor.scenario[0])] = &actor;
    }
    const auto first = central ? 8u : 0u;
    const auto end = central ? 9u : 8u;
    for (auto i = first; i < end; ++i) {
        const auto* actor = slots[i];
        if (!actor) continue;
        auto& state = sealActorStates_[actor->id];
        state = add ? state | bits : state & ~bits;
        const auto packet = protocol::EncodePlayerState(actor->id, state);
        BroadcastWorldSightPacket(actor->x, actor->y, packet.data(), static_cast<DWORD>(packet.size()));
    }
}

void CClientListener::VisitSealEvents(std::uint32_t now)
{
    for (std::size_t map = 0; map < sealEvents_.size(); ++map) {
        DispatchSealEventTransition(sealEvents_[map].Advance(now), {
            [this](bool central, std::uint32_t bits, bool add) { PublishSealStageActors(central, bits, add); },
            [this, map](std::uint8_t state, std::uint8_t notice) { PublishSealMapState(static_cast<int>(map), state, notice); },
            [this] {
                bool placed = false;
                if (SpawnSealBoss(&placed) && placed) {
                    PublishSealStageActors(false, 3, false);
                    PublishSealStageActors(true, 12, false);
                    PublishSealMapState(3, 0, 99);
                }
            }});
    }
}

} // namespace mainsvrt
