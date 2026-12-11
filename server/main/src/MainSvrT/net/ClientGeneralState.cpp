#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/protocol/QuestInteraction.h"
#include "mainsvrt/system/Log.h"

namespace mainsvrt {
std::uint32_t CClientListener::GeneralState(const Connection& client) noexcept
{
    return client.loadedCharacter->GeneralState() | (client.entryProtected ? character_state::entryProtection : 0u);
}

bool CClientListener::SetGeneralState(Connection& client, std::uint32_t mask, bool enabled)
{
    auto& profile = *client.loadedCharacter;
    bool queued = true;
    if (enabled && mask == character_state::fishTrap) {
        profile.sharedActivityDeadline = tickSource_() + FishTrapInterval(profile.extendedMagicState);
        const std::uint8_t notice[] = {4, 0, protocol::main_to_client::message, protocol::client_message::fishTrapTimer};
        queued = QueueOutput(client, notice, sizeof notice, true);
    }
    if (mask & character_state::knockedOut) profile.knockedOut = enabled;
    if (mask & character_state::revivalPending) profile.revivalPending = enabled;
    if (mask & character_state::entryProtection) client.entryProtected = enabled;
    // Keep established state producers authoritative for their existing bit owners.
    constexpr auto owned = character_state::knockedOut | character_state::revivalPending | character_state::entryProtection;
    profile.generalState = enabled ? (profile.generalState | (mask & ~owned)) : (profile.generalState & ~mask);
    const auto notice = protocol::EncodePlayerState(client.worldCharacterId, GeneralState(client));
    return BroadcastPlayerSightPacket(client, notice.data(), static_cast<DWORD>(notice.size()),
                                       profile.properties.x, profile.properties.y) && queued;
}

bool CClientListener::RecoverGeneralState(Connection& client, std::uint32_t now)
{
    auto& profile = *client.loadedCharacter;
    if (!(profile.generalState & character_state::fishTrap) || now < profile.sharedActivityDeadline) return true;
    const auto index = FishTrapPrototype(1u + random_.Next() % 1000u);
    const auto definition = itemDefinitions_.Find(index, config_.country);
    bool queued = true;
    if (definition.kind == InventoryItemKind::General) {
        const protocol::InventoryItem reward{0, index, 0, 0, 1, 0, definition.stackable};
        InsertOwnedItem(client, reward, protocol::main_to_db::fishTrap::itemReason, queued);
    } else if (definition.kind != InventoryItemKind::Missing) {
        log_.Add(CLog::Error, "FishTrap item class is not reconstructed. (pid:%d, index:%d)",
                 static_cast<int>(client.characterId), static_cast<int>(index));
    }
    // One attempt per visit, even after an unavailable prototype/allocation failure. Unsigned original comparison.
    profile.sharedActivityDeadline = now + FishTrapInterval(profile.extendedMagicState);
    const std::uint8_t notice[] = {4, 0, protocol::main_to_client::message, protocol::client_message::fishTrapTimer};
    return QueueOutput(client, notice, sizeof notice, true) && queued;
}
} // namespace mainsvrt
