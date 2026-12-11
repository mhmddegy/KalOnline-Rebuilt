#include "ClientConnection.h"

#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>

namespace mainsvrt {

bool CClientListener::HandleMageAuraDefense(Connection& client, const protocol::ActiveSkillRequest& request)
{
    auto& caster=*client.loadedCharacter;
    auto& position=caster.properties;
    const auto slot=protocol::FindPersistedSkillSlot(caster.skills,request.index);
    const auto* skill=skillDefinitions_.Find(caster.characterClass,request.index);
    if (slot==caster.skills.size() || !skill) return true;
    const auto rank=static_cast<std::uint32_t>(caster.skills[slot].level);
    const auto cost=static_cast<std::int32_t>(static_cast<std::uint32_t>(skill->mpCost)+31u*rank);
    // Original resolves the DWORD as a player ID without inspecting target kind.
    const auto target=FindRegisteredCharacter(request.targetId);
    if (!target || !target->loadedCharacter || !target->loadedCharacter->CanAttack() ||
        target->loadedCharacter->properties.map!=position.map || !caster.CanAttack() || !caster.weapon.itemId ||
        (caster.GeneralState() & character_state::skillBlocked) || static_cast<std::int32_t>(position.currentMp)<cost) {
        const auto abort=protocol::EncodeActorAction(client.worldCharacterId,protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client,abort.data(),static_cast<DWORD>(abort.size()),position.x,position.y);
    }
    bool queued=AttachGroupTwoBuff(*target,protocol::StateMarkerType::AuraDefense,600000u,static_cast<std::int32_t>(rank));
    position.currentMp=static_cast<std::uint32_t>((std::max)(
        static_cast<std::int32_t>(position.currentMp-static_cast<std::uint32_t>(cost)),0));
    const auto mana=protocol::EncodePropertyWord(protocol::character_property::currentMp,static_cast<std::uint16_t>(position.currentMp));
    queued=QueueOutput(client,mana.data(),static_cast<DWORD>(mana.size()),true) && queued;
    const auto result=protocol::EncodeSupportSkillResult(request.index,client.worldCharacterId,target->worldCharacterId,static_cast<std::uint8_t>(rank));
    return BroadcastPlayerSightPacket(client,result.data(),static_cast<DWORD>(result.size()),position.x,position.y) && queued;
}

} // namespace mainsvrt
