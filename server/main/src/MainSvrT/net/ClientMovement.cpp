#include "ClientConnection.h"

#include "mainsvrt/protocol/MovementPackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/WorldMaps.h"

#include <cstdlib>

namespace mainsvrt {

bool CClientListener::HandleMovement(Connection& client, std::uint8_t row, const std::uint8_t* data,
                                     std::size_t size, bool endpoint)
{
    protocol::MovementDelta delta{};
    if (!protocol::DecodeMovementDelta(row, data, size, delta)) {
        return true;
    }
    return ApplyMovement(client, delta, endpoint, nullptr);
}

bool CClientListener::ApplyMovement(Connection& client, const protocol::MovementDelta& delta, bool endpoint,
                                    bool* skillRelocated)
{
    if (skillRelocated) *skillRelocated = false;
    auto& profile = *client.loadedCharacter;
    auto& position = profile.properties;
    if (GeneralState(client) & character_state::movementCorrection) {
        const auto packet = protocol::EncodePositionCorrection(client.worldCharacterId, position);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    if (GeneralState(client) & character_state::portal) return true;
    if (client.entryProtected) {
        ClearEntryProtection(client, tickSource_());
    }
    const auto oldX = position.x;
    const auto oldY = position.y;
    const auto x = oldX + static_cast<std::uint32_t>(delta.x);
    const auto y = oldY + static_cast<std::uint32_t>(delta.y);
    if (!maps_.ContainsPosition(position.map, oldX, oldY) || !maps_.ContainsPosition(position.map, x, y)) {
        return true;
    }

    const int maxHorizontalDelta = skillRelocated ? 100 : 64;
    if (std::abs(delta.x) > maxHorizontalDelta || std::abs(delta.y) > maxHorizontalDelta) {
        log_.Add(CLog::Normal, "move hack PID(%d) Delta(%d,%d)", static_cast<int>(client.characterId), delta.x, delta.y);
        const auto packet = protocol::EncodePositionCorrection(client.worldCharacterId, position);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }

    if (!world_.Move(client.worldCharacterId, position.map, x, y)) {
        return true;
    }
    position.x = x;
    position.y = y;
    position.z += static_cast<std::uint32_t>(delta.z);
    if (delta.x || delta.y) {
        position.direction = PackDirectionBytes(delta.x, delta.y);
    }
    if (skillRelocated) *skillRelocated = true;
    const bool queued = QueueMovementScene(client, oldX, oldY, delta, endpoint, skillRelocated != nullptr);
    const auto* portal = maps_.FindPortal(position.map, position.x, position.y);
    if (!portal) return queued;
    // 40EC70 sets General 0x1000 directly, before attempting the offer.
    profile.generalState |= character_state::portal;
    const auto& target = portal->destination;
    if (target.map < 0 || target.map >= 32) return queued;
    const SavedDestination destination{"", static_cast<std::uint8_t>(target.map),
        static_cast<std::uint32_t>(target.x), static_cast<std::uint32_t>(target.y),
        static_cast<std::uint32_t>(target.z)};
    return QueueTravelOffer(client, destination) && queued;
}

} // namespace mainsvrt
