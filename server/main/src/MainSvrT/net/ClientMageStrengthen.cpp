#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/world/MageFire.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>

namespace mainsvrt {

bool CClientListener::HandleMageStrengthen(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& caster = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(caster.skills, request.index);
    const auto* skill = skillDefinitions_.Find(caster.characterClass, request.index);
    if (slot == caster.skills.size() || !skill) return true;
    const auto rank = static_cast<std::uint32_t>(caster.skills[slot].level);
    const auto offset = request.index - mage_skill::strengthenStrength;
    constexpr std::uint32_t costPerRank[] = {32, 27, 26, 36, 38};
    const auto cost = static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost) + costPerRank[offset] * rank);
    const auto target = request.targetKind == protocol::client_to_main::AttackTargetKind::Player ?
        FindRegisteredCharacter(request.targetId) : nullptr;
    auto& position = caster.properties;
    if (!target || !target->loadedCharacter || !target->loadedCharacter->CanAttack() ||
        target->loadedCharacter->properties.map != position.map || !caster.CanAttack() ||
        (caster.GeneralState() & character_state::skillBlocked) || !caster.weapon.itemId ||
        static_cast<std::int32_t>(position.currentMp) < cost) {
        const auto abort = protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), position.x, position.y);
    }
    using Marker = protocol::StateMarkerType;
    constexpr Marker types[] = {Marker::StrengthenStrength, Marker::StrengthenHealth,
        Marker::StrengthenDexterity, Marker::StrengthenIntelligence, Marker::StrengthenFatal};
    const auto magnitude = static_cast<std::int32_t>(offset == 4 ? 3u * rank + 2u :
        offset == 1 || offset == 2 ? 8u * rank + 3u : 6u * rank + 2u);
    bool queued = AttachGroupTwoBuff(*target, types[offset], offset == 4 ? 900000u : 1200000u, magnitude);
    position.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(position.currentMp - static_cast<std::uint32_t>(cost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp, static_cast<std::uint16_t>(position.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(request.index, client.worldCharacterId,
        target->worldCharacterId, static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), position.x, position.y) && queued;
}

} // namespace mainsvrt
