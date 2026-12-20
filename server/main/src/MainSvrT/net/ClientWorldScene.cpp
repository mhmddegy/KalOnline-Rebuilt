#include "ClientConnection.h"
#include "mainsvrt/protocol/GroundItemPackets.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/protocol/MovementPackets.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/NpcInteraction.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/protocol/ServiceActorPackets.h"
#include "mainsvrt/world/ServiceActors.h"

namespace mainsvrt {
bool CClientListener::QueueVisibleServiceActor(Connection& recipient, std::uint32_t actorId)
{
    const auto* actor = serviceActors_.Find(actorId);
    if (!actor) {
        return true;
    }
    auto state = npcScenarioDeadlines_.count(actorId)
        ? (actor->kind == service_actor_kind::sealScenario ? protocol::main_to_client::npc::sealActiveState
                                                          : protocol::main_to_client::npc::scenarioActiveState)
        : 0;
    const auto sealState = sealActorStates_.find(actorId);
    if (actor->kind == service_actor_kind::sealScenario && sealState != sealActorStates_.end())
        state = sealState->second;
    const auto packet = protocol::MakeServiceActorCreated(*actor, state);
    return QueueOutput(recipient, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::QueueVisibleSceneObject(Connection& recipient, SceneResident resident)
{
    switch (resident.kind) {
    case SceneResidentKind::Monster:
        return QueueVisibleMonster(recipient, resident.id);
    case SceneResidentKind::GroundItem:
        return QueueVisibleGroundItem(recipient, resident.id);
    default:
        return QueueVisibleServiceActor(recipient, resident.id);
    }
}

bool CClientListener::QueueSceneObjectRemoved(Connection& recipient, SceneResident resident)
{
    if (resident.kind == SceneResidentKind::GroundItem) {
        const auto packet = protocol::EncodeGroundItemRemoved(resident.id);
        return QueueOutput(recipient, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    const auto packet = resident.kind == SceneResidentKind::Monster ? protocol::EncodeMonsterRemoved(resident.id)
                                                                    : protocol::EncodeServiceActorRemoved(resident.id);
    return QueueOutput(recipient, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::QueueNearbyPlayer(Connection& recipient, const Connection& subject)
{
    const auto state = subject.entryProtected ? protocol::main_to_client::player_state::entryProtection : 0;
    const auto packet = protocol::EncodePlayerCreate(subject.worldCharacterId, *subject.loadedCharacter,
                                                    protocol::PlayerCreateAudience::Nearby, state);
    return packet.size && QueueOutput(recipient, packet.bytes.data(), packet.size, true);
}

bool CClientListener::QueueWorldScene(Connection& client)
{
    using protocol::PlayerCreateAudience;
    const auto id = client.worldCharacterId;
    const auto& profile = *client.loadedCharacter;
    const auto self = protocol::EncodePlayerCreate(id, profile, PlayerCreateAudience::Self, 0);
    if (!self.size || !QueueOutput(client, self.bytes.data(), self.size, true)) {
        return false;
    }
    return QueueVisibleScene(client);
}

bool CClientListener::QueueVisibleScene(Connection& client)
{
    const auto id = client.worldCharacterId;
    const auto& profile = *client.loadedCharacter;
    const auto state = client.entryProtected ? protocol::main_to_client::player_state::entryProtection : 0;
    const auto entrant = protocol::EncodePlayerCreate(id, profile, protocol::PlayerCreateAudience::Nearby, state);
    if (!entrant.size) {
        return false;
    }
    bool queued = true;
    client.sceneAnnounced = true;
    world_.VisitVisible(profile.properties.x, profile.properties.y, [&](SceneResident resident) {
        if (resident.kind != SceneResidentKind::Player) {
            if (queued) {
                queued = QueueVisibleSceneObject(client, resident);
            }
            return;
        }
        if (resident.id == id) {
            return;
        }
        const auto peer = FindWorldCharacter(resident.id);
        if (!peer || peer->finishAfterWrite) {
            return;
        }

        QueueOutput(*peer, entrant.bytes.data(), entrant.size, true);
        if (queued) {
            queued = QueueNearbyPlayer(client, *peer);
        }
    });
    return queued;
}

bool CClientListener::QueueMapState(Connection& client)
{
    const auto map = client.loadedCharacter->properties.map;
    const std::uint8_t packet[] = {5, 0, protocol::main_to_client::mapState, sealEvents_[map].State(), 0};
    return QueueOutput(client, packet, sizeof packet, true);
}

bool CClientListener::BroadcastPlayerSightPacket(Connection& owner, const std::uint8_t* packet, DWORD size,
                                                  std::uint32_t x, std::uint32_t y)
{
    bool ownerQueued = true;
    world_.VisitVisible(x, y, [&](SceneResident resident) {
        if (resident.kind != SceneResidentKind::Player) {
            return;
        }
        const auto recipient = FindWorldCharacter(resident.id);
        if (recipient && !recipient->finishAfterWrite) {
            const bool queued = QueueOutput(*recipient, packet, size, true);
            if (recipient.get() == &owner) {
                ownerQueued = queued;
            }
        }
    });
    return ownerQueued;
}

void CClientListener::BroadcastWorldSightPacket(std::uint32_t x, std::uint32_t y, const std::uint8_t* packet, DWORD size)
{
    world_.VisitVisible(x, y, [&](SceneResident resident) {
        if (resident.kind == SceneResidentKind::Player) {
            const auto recipient = FindWorldCharacter(resident.id);
            if (recipient && !recipient->finishAfterWrite) {
                QueueOutput(*recipient, packet, size, true);
            }
        }
    });
}

bool CClientListener::QueueMovementScene(Connection& client, std::uint32_t oldX, std::uint32_t oldY,
                                         const protocol::MovementDelta& delta, bool endpoint, bool skillRelocation)
{
    const auto id = client.worldCharacterId;
    const auto& profile = *client.loadedCharacter;
    auto movement = protocol::EncodePlayerMovement(id, delta, endpoint);
    if (skillRelocation) movement[2] = protocol::main_to_client::skillRelocationFinished;
    protocol::PlayerCreateFrame entered{};
    const auto left = protocol::EncodePlayerRemoved(id);
    bool queued = !skillRelocation ||
        QueueOutput(client, movement.data(), static_cast<DWORD>(movement.size()), true);
    world_.VisitMovement(oldX, oldY, profile.properties.x, profile.properties.y,
        [&](SceneResident resident, SceneChange change) {
            if (resident.kind != SceneResidentKind::Player) {
                if (queued && change == SceneChange::Entered) {
                    queued = QueueVisibleSceneObject(client, resident);
                } else if (queued && change == SceneChange::Left) {
                    queued = QueueSceneObjectRemoved(client, resident);
                }
                return;
            }
            if (resident.id == id) {
                return;
            }

            const auto peer = FindWorldCharacter(resident.id);
            if (!peer || peer->finishAfterWrite) {
                return;
            }
            switch (change) {
            case SceneChange::Common:
                QueueOutput(*peer, movement.data(), static_cast<DWORD>(movement.size()), true);
                break;
            case SceneChange::Entered:
                if (!entered.size) {
                    entered = protocol::EncodePlayerCreate(id, profile, protocol::PlayerCreateAudience::Nearby, 0);
                }
                QueueOutput(*peer, entered.bytes.data(), entered.size, true);
                if (queued) {
                    queued = QueueNearbyPlayer(client, *peer);
                }
                break;
            case SceneChange::Left:
                QueueOutput(*peer, left.data(), static_cast<DWORD>(left.size()), true);
                if (queued) {
                    const auto packet = protocol::EncodePlayerRemoved(resident.id);
                    queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
                }
                break;
            }
        });
    return queued;
}

void CClientListener::RemoveFromWorld(Connection& client)
{
    const auto id = client.worldCharacterId;
    if (!id) {
        return;
    }

    const auto removed = world_.Remove(id);
    worldCharacterSessions_.erase(id);
    client.worldCharacterId = 0;
    client.entryProtected = false;
    if (!removed || !client.sceneAnnounced) {
        return;
    }

    client.sceneAnnounced = false;
    const auto& position = client.loadedCharacter->properties;
    BroadcastPlayerRemoval(id, position.x, position.y);
}

void CClientListener::BroadcastPlayerRemoval(std::uint32_t id, std::uint32_t x, std::uint32_t y)
{
    const auto packet = protocol::EncodePlayerRemoved(id);
    world_.VisitVisible(x, y, [&](SceneResident resident) {
        if (resident.kind == SceneResidentKind::Player && resident.id != id) {
            const auto peer = FindWorldCharacter(resident.id);
            if (peer && !peer->finishAfterWrite) {
                QueueOutput(*peer, packet.data(), static_cast<DWORD>(packet.size()), true);
            }
        }
    });
}

} // namespace mainsvrt
