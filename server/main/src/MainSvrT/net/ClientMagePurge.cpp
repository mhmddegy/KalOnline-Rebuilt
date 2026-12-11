#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/ItemModifiers.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>

namespace mainsvrt {

bool CClientListener::HandleMagePurge(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& caster = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(caster.skills, request.index);
    const auto* skill = skillDefinitions_.Find(caster.characterClass, request.index);
    if (slot == caster.skills.size() || !skill) return true;
    const auto target = request.targetKind == protocol::client_to_main::AttackTargetKind::Player ?
        FindRegisteredCharacter(request.targetId) : nullptr;
    auto& position = caster.properties;
    if (!target || !target->loadedCharacter || !target->loadedCharacter->CanAttack() ||
        target->loadedCharacter->properties.map != position.map || !caster.CanAttack() ||
        (caster.GeneralState() & character_state::skillBlocked) || !caster.weapon.itemId ||
        static_cast<std::int32_t>(position.currentMp) < skill->mpCost) {
        const auto abort = protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), position.x, position.y);
    }

    auto& recipient = *target->loadedCharacter;
    using Effect = CharacterProfile::PurgeEffect;
    constexpr std::size_t count = static_cast<std::size_t>(Effect::Count);
    bool queued = true;
    for (;;) {
        const bool tracked[count] = {recipient.iceSlowTracked, recipient.stunTracked, recipient.freezeTracked, recipient.poisonTracked};
        auto selected = count;
        std::uint64_t newest = 0;
        for (std::size_t i = 0; i < count; ++i) {
            if (tracked[i] && (selected == count || recipient.purgeOrder[i] > newest)) {
                selected = i;
                newest = recipient.purgeOrder[i];
            }
        }
        if (selected == count) break;
        std::uint64_t mask = 0;
        switch (static_cast<Effect>(selected)) {
        case Effect::Slow: {
            const ItemModifier movement{ItemModifierProperty::MovementSpeed, recipient.iceSlowMagnitude, 0, 0};
            queued = ApplyItemModifier(*target, recipient, movement, false) && queued;
            recipient.iceSlowTracked = recipient.iceSlowActive = false;
            recipient.iceSlowMagnitude = 0;
            recipient.iceSlowRefreshes = 0;
            mask = 2;
            break;
        }
        case Effect::Stun:
            recipient.stunTracked = false; recipient.stunRefreshes = 0; mask = 0x100; break;
        case Effect::Freeze:
            recipient.freezeTracked = false; recipient.freezeRefreshes = 0; mask = 0x200; break;
        case Effect::Poison:
            recipient.poisonTracked = false; recipient.poisonRefreshes = 0; mask = 0x1000; break;
        default: return false;
        }
        recipient.magicState &= ~mask;
        const auto state = protocol::EncodePlayerMagicState(target->worldCharacterId, recipient.magicState);
        queued = BroadcastPlayerSightPacket(*target, state.data(), static_cast<DWORD>(state.size()),
            recipient.properties.x, recipient.properties.y) && queued;
    }
    position.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(position.currentMp - static_cast<std::uint32_t>(skill->mpCost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp, static_cast<std::uint16_t>(position.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(request.index, client.worldCharacterId,
        target->worldCharacterId, static_cast<std::uint8_t>(caster.skills[slot].level));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), position.x, position.y) && queued;
}

} // namespace mainsvrt
