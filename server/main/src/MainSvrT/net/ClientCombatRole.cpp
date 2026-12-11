#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/world/PlayerCombat.h"

namespace mainsvrt {
void CClientListener::DecayCombatRoles()
{
    if (!(config_.systemFlags & 1)) return;
    const auto packet = protocol::EncodeCombatRoleDecay();
    playerRegistry_.VisitMutable([&](CharacterProfile& profile) {
        if (!(profile.GeneralState() & character_state::playerKilling)) return;
        const auto& p = profile.properties;
        std::uint32_t terrain = 0;
        maps_.ReadTileAttributes(p.map, p.x, p.y, terrain);
        DecayPlayerCombatRole(profile, terrain);
        world_.VisitPlayersInTileSquare(p.x, p.y, combatRoleNoticeTileRadius, [&](std::uint32_t id) {
            const auto recipient = FindWorldCharacter(id);
            if (recipient && recipient->loadedCharacter.get() != &profile && !(GeneralState(*recipient) & 0x30u))
                QueueOutput(*recipient, packet.data(), static_cast<DWORD>(packet.size()), true);
        });
    });
}
} // namespace mainsvrt
