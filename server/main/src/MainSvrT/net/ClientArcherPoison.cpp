#include "ClientConnection.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/MagePlayerCombat.h"
#include "mainsvrt/world/PhysicalSkill.h"
#include "mainsvrt/world/SkillDefinitions.h"

namespace mainsvrt {

bool CClientListener::HandleArcherPoison(Connection& client, const protocol::ActiveSkillRequest& request,
    std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    auto& source = *client.loadedCharacter;
    const auto slot = protocol::FindPersistedSkillSlot(source.skills, request.index);
    const auto* skill = skillDefinitions_.Find(source.characterClass, request.index);
    if (slot == source.skills.size() || !skill || size < 10) return true;
    if (request.targetKind == protocol::client_to_main::AttackTargetKind::Player) {
        const auto candidate = FindRegisteredCharacter(request.targetId);
        if (candidate && candidate->loadedCharacter && candidate->loadedCharacter->characterClass > 2) return true;
    }
    const auto reagentId = CClientHandshake::DecodeDword(row, data + 6);
    const auto reagent = protocol::FindInventoryPosition(source.inventory, reagentId);
    const auto abort = [&] {
        const auto frame = protocol::EncodeActorAction(client.worldCharacterId, protocol::main_to_client::ActorAction::SkillAborted);
        return BroadcastPlayerSightPacket(client, frame.data(), static_cast<DWORD>(frame.size()), source.properties.x, source.properties.y);
    };
    if (reagent == source.inventory.end() || reagent->id != reagentId || reagent->index != 360) return abort();
    bool queued = ConsumeOwnedItem(client, reagentId, 1, 9);
    using protocol::client_to_main::AttackTargetKind;
    auto* monster = request.targetKind == AttackTargetKind::Monster ? world_.FindMonster(request.targetId) : nullptr;
    const auto player = request.targetKind == AttackTargetKind::Player ? FindRegisteredCharacter(request.targetId) : nullptr;
    if ((!monster && (!player || !player->loadedCharacter)) || !source.CanAttack() ||
        (source.GeneralState() & character_state::skillBlocked) || !source.weapon.itemId ||
        static_cast<std::int32_t>(source.properties.currentMp) < skill->mpCost) return abort() && queued;

    const auto rank = source.skills[slot].level;
    const auto level = monster ? monster->level : player->loadedCharacter->properties.level;
    const auto accepted = RollSkillControlEffect(source.properties.level, level, [this] { return random_.Next(); });
    if (accepted) {
        const auto* definition = monster ? monsterDefinitions_.Find(monster->definitionIndex) : nullptr;
        const auto resistance = monster ? (definition ? (definition->resistance[4] + definition->intelligence / 9) / 10 : 0) :
            PlayerElementalResistance(*player->loadedCharacter, 4);
        const auto amount = source.properties.level + 10 * rank;
        const auto damage = amount - resistance * amount / 100;
        const auto duration = 1000u * (10u * rank + 10u);
        if (monster) {
            const auto change = monster->AttachPoison(tickSource_(), duration, damage);
            if (change == MonsterEffectChange::Added || change == MonsterEffectChange::Reactivated) {
                const auto state = protocol::EncodeMonsterMagicState(monster->id, monster->MagicState());
                BroadcastWorldSightPacket(monster->x, monster->y, state.data(), static_cast<DWORD>(state.size()));
            }
        } else {
            auto& victim = *player->loadedCharacter;
            if (victim.AttachPoison(tickSource_(), duration, damage)) {
                const auto state = protocol::EncodePlayerMagicState(player->worldCharacterId, victim.magicState);
                queued = BroadcastPlayerSightPacket(*player, state.data(), static_cast<DWORD>(state.size()), victim.properties.x, victim.properties.y) && queued;
            }
        }
    }
    source.properties.currentMp -= static_cast<std::uint32_t>(skill->mpCost);
    const auto mana = protocol::EncodePropertyWord(protocol::character_property::currentMp, static_cast<std::uint16_t>(source.properties.currentMp));
    queued = QueueOutput(client, mana.data(), static_cast<DWORD>(mana.size()), true) && queued;
    const auto result = protocol::EncodeSkillAttackResult(request.index, client.worldCharacterId, request.targetId, rank, 0, 0,
        accepted ? protocol::main_to_client::AttackResultFlag::Damage : protocol::main_to_client::AttackResultFlag::None);
    return BroadcastPlayerSightPacket(client, result.data(), static_cast<DWORD>(result.size()), source.properties.x, source.properties.y) && queued;
}

} // namespace mainsvrt
