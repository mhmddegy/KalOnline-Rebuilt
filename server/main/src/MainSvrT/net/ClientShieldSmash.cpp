#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/world/PlayerCombat.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>

namespace mainsvrt {

bool CClientListener::HandleKnightShieldSmash(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& source = *client.loadedCharacter;
    auto& properties = source.properties;
    const auto slot = protocol::FindPersistedSkillSlot(source.skills, request.index);
    const auto* skill = skillDefinitions_.Find(source.characterClass, request.index);
    if (slot == source.skills.size() || !skill) return true;

    // Original487BF0 reads but does not inspect target kind before player lookup.
    const auto target = FindRegisteredCharacter(request.targetId);
    if (!target || !target->loadedCharacter) return true;
    auto& victim = *target->loadedCharacter;
    if (!source.CanAttack() || !victim.CanAttack() || properties.map != victim.properties.map ||
        (source.GeneralState() & character_state::skillBlocked) ||
        !source.armor.itemIds[ArmorSlotIndex(ArmorSlot::Shield)] ||
        static_cast<std::int32_t>(properties.currentMp) < skill->mpCost) return true;

    std::uint32_t sourceTerrain = 0, targetTerrain = 0;
    if (!maps_.ReadTileAttributes(properties.map, properties.x, properties.y, sourceTerrain) ||
        !maps_.ReadTileAttributes(victim.properties.map, victim.properties.x, victim.properties.y, targetTerrain) ||
        !PermitsPlayerCombat(source, victim, sourceTerrain, targetTerrain)) return true;

    bool queued = true;
    const auto draw = [this] { return random_.Next(); };
    if (RollSkillControlEffect(properties.level, victim.properties.level, draw)) {
        if (victim.AttachStun(tickSource_(), 3000)) {
            const auto state = protocol::EncodePlayerMagicState(target->worldCharacterId, victim.magicState);
            queued = BroadcastPlayerSightPacket(*target, state.data(), static_cast<DWORD>(state.size()),
                victim.properties.x, victim.properties.y) && queued;
        }
    }
    properties.currentMp = static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(properties.currentMp - static_cast<std::uint32_t>(skill->mpCost)), 0));
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp,
        static_cast<std::uint16_t>(properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto frame = protocol::EncodeSupportSkillResult(request.index, client.worldCharacterId,
        target->worldCharacterId, static_cast<std::uint8_t>(source.skills[slot].level));
    return BroadcastPlayerSightPacket(client, frame.data(), static_cast<DWORD>(frame.size()),
        properties.x, properties.y) && queued;
}

} // namespace mainsvrt
