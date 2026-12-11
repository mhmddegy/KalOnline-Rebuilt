#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/protocol/PlayerModifierPackets.h"
#include "mainsvrt/world/EnforcedWeaponOptions.h"

namespace mainsvrt {

bool CClientListener::ApplyItemModifier(Connection& client, CharacterProfile& profile,
    const ItemModifier& modifier, bool apply, bool loading)
{
    if (!profile.EnsureModifierState()) return false;
    profile.RefreshModifierSources();
    profile.modifiers.SetCurrentVitals(static_cast<std::int32_t>(profile.properties.currentHp),
        static_cast<std::int32_t>(profile.properties.currentMp));
    const auto result = profile.modifiers.Modify(modifier, apply);
    profile.properties.currentHp = static_cast<std::uint32_t>(profile.modifiers.CurrentHp());
    profile.properties.currentMp = static_cast<std::uint32_t>(profile.modifiers.CurrentMp());
    bool queued = true;
    if (result.hasNotice) {
        const auto packet = protocol::EncodePlayerModifierNotice(result.notice, client.worldCharacterId);
        const auto& position = profile.properties;
        queued = result.notice.audience == PlayerModifierAudience::Sight
            ? BroadcastPlayerSightPacket(client, packet.data(), static_cast<DWORD>(packet.size()), position.x, position.y)
            : QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    if (result.partyHpChanged && !loading) {
        if (client.loadedCharacter.get() != &profile) return false;
        queued = QueuePartyMemberHealth(client, profile.MaximumHp()) && queued;
    }
    // Percent-MP's party lookup dispatch has no packet action.
    return queued;
}

bool CClientListener::ApplyLoadedEnforcedOptions(Connection& client, CharacterProfile& profile)
{
    bool queued = true;
    for (const auto info : profile.loadedEnforcedOptionInfos) {
        const auto plan = PlanEnforcedWeaponOptions(info, profile.GeneralState(),
            EnforcedWeaponOptionOperation::LoadedPrepass);
        for (std::size_t i = 0; i < plan.count; ++i) {
            const auto& command = plan.commands[i];
            if (command.action == EnforcedWeaponOptionAction::GeneralState) {
                //The not-yet-registered player has no party or sight identity.
                //456C40 calls409910 directly: no46 and no ordinary activation.
                profile.generalState |= command.generalMask;
            } else {
                queued = ApplyItemModifier(client, profile, command.modifier, command.enabled, true) && queued;
            }
        }
    }
    profile.loadedEnforcedOptionInfos.clear();
    return queued;
}

bool CClientListener::ApplyItemModifierMap(Connection& client, const ItemModifierMap& modifiers, bool apply)
{
    if (modifiers.empty()) return true;
    const auto character = client.loadedCharacter;
    if (!character) return false;
    bool queued = true;
    for (const auto& entry : modifiers) {
        if (client.loadedCharacter != character) return false;
        queued = ApplyItemModifier(client, *character, entry.second, apply) && queued;
    }
    return queued;
}

bool CClientListener::ApplyEnforcedWeaponOptions(Connection& client, std::uint32_t itemInfo, bool putOn)
{
    const auto character = client.loadedCharacter;
    if (!character) return false;
    const auto plan = PlanEnforcedWeaponOptions(itemInfo, character->GeneralState(),
        putOn ? EnforcedWeaponOptionOperation::ManualWear : EnforcedWeaponOptionOperation::Remove);
    bool queued = true;
    for (std::size_t i = 0; i < plan.count; ++i) {
        if (client.loadedCharacter != character) return false;
        const auto& command = plan.commands[i];
        const bool sent = command.action == EnforcedWeaponOptionAction::GeneralState
            ? SetGeneralState(client, command.generalMask, command.enabled)
            : ApplyItemModifier(client, *character, command.modifier, command.enabled);
        queued = sent && queued;
    }
    return queued;
}

bool CClientListener::ApplyPrefixModifiers(Connection& client, const protocol::InventoryItem& item, bool apply)
{
    const auto* prefix = itemDefinitions_.FindPrefix(item);
    return !prefix || ApplyItemModifierMap(client, prefix->modifiers, apply);
}

bool CClientListener::ApplyOrnamentModifiers(Connection& client, const protocol::InventoryItem& item, bool apply)
{
    const auto definition = itemDefinitions_.Find(item.index, config_.country);
    const bool definitionQueued = ApplyItemModifierMap(client, definition.modifiers, apply);
    const bool prefixQueued = ApplyPrefixModifiers(client, item, apply);
    return definitionQueued && prefixQueued;
}

} // namespace mainsvrt
