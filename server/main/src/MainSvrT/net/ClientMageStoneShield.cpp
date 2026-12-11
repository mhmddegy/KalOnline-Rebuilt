#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <new>

namespace mainsvrt {

bool CClientListener::HandleMageStoneShield(Connection& client, std::uint8_t index)
{
    auto& character = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(character.skills, index);
    const auto* skill = skillDefinitions_.Find(character.characterClass, index);
    if (slot == character.skills.size() || !skill) return true;
    auto& properties = character.properties;
    if (!character.CanAttack() || (character.GeneralState() & character_state::skillBlocked) ||
        !character.weapon.itemId || static_cast<std::int32_t>(properties.currentMp) < skill->mpCost) {
        const auto abort = protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, abort.data(), static_cast<DWORD>(abort.size()), properties.x, properties.y);
    }
    bool queued = true;
    try {
        const auto absorption = skill->transformationSpecies;
        const auto defense = static_cast<std::int32_t>(skill->packedValue2);
        if (character.EnsureModifierState() && character.stateMarkers.AttachStoneShield(tickSource_() + 900000u, absorption, defense))
            queued = ApplyGroupTwoBuff(client, protocol::StateMarkerType::StoneShield, absorption, true, defense);
    } catch (const std::bad_alloc&) {
        // The original cast still pays and reports success when effect allocation fails.
    }
    properties.currentMp -= static_cast<std::uint32_t>(skill->mpCost);
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp, static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSupportSkillResult(index, client.worldCharacterId, client.worldCharacterId,
        static_cast<std::uint8_t>(character.skills[slot].level));
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), properties.x, properties.y) && queued;
}

} // namespace mainsvrt
