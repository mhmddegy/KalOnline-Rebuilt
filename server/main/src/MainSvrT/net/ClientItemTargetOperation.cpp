#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/ItemTargetOperation.h"
#include "mainsvrt/world/ItemTargetOperation.h"
#include "mainsvrt/world/ItemProtection.h"
#include "mainsvrt/protocol/ItemProtection.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/world/ItemCharming.h"
#include "mainsvrt/world/ItemPrefixChange.h"
#include "mainsvrt/protocol/ItemPrefixChange.h"

namespace mainsvrt {
bool CClientListener::HandleItemTargetOperation(Connection& client, std::uint8_t row,
                                                const std::uint8_t* data, std::size_t size)
{
    protocol::ItemTargetRequest request{};
    if (!protocol::DecodeItemTargetRequest(row, data, size, request) || request.source == request.target) return true;
    auto& inventory = client.loadedCharacter->inventory;
    auto source = protocol::FindInventoryPosition(inventory, request.source);
    auto target = protocol::FindInventoryPosition(inventory, request.target);
    if (source == inventory.end() || source->id != request.source ||
        target == inventory.end() || target->id != request.target || !target->SupportsGenericItemOperations()) return true;

    bool queued = true;
    bool applied = false;
    const auto definition = itemDefinitions_.Find(source->index, config_.country);
    if (definition.kind == InventoryItemKind::General && definition.targetOperation == ItemTargetOperation::Repair &&
        RepairItemEndurance(*target)) {
        const auto endurance = target->weapon.present ? target->weapon.currentEndurance : target->armor.currentEndurance;
        const auto notice = protocol::EncodeItemEnduranceNotice(target->id, endurance);
        queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true);
        database_.PersistItemEndurance(target->id, client.characterId, endurance);
        applied = true;
    } else if (definition.kind == InventoryItemKind::General && definition.targetOperation == ItemTargetOperation::Protect) {
        const auto targetDefinition = itemDefinitions_.Find(target->index, config_.country);
        const auto* prefix = itemDefinitions_.FindPrefix(*target);
        if (BeginItemProtection(*target, targetDefinition.protection, prefix ? prefix->level : 0, config_.country)) {
            database_.PersistItemProtection(*target, client.characterId);
            target->info |= protocol::main_to_client::itemProtection::infoFlag;
            const auto notice = protocol::EncodeItemProtectionNotice(*target);
            queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true);
            applied = true;
        }
    }
    if (definition.kind == InventoryItemKind::General && definition.targetOperation == ItemTargetOperation::Charm) {
        const auto targetDefinition = itemDefinitions_.Find(target->index,config_.country);
        const auto* prefix = itemDefinitions_.FindPrefix(*target);
        const auto result = BeginItemCharming(*target,targetDefinition,prefix ? prefix->level : 0,
            definition.charmProperty,[this] { return random_.Next(); });
        applied = result.outcome != ItemCharmingOutcome::Refused;
        if (result.outcome == ItemCharmingOutcome::Success || result.outcome == ItemCharmingOutcome::ProtectedFailure) {
            if (result.outcome == ItemCharmingOutcome::Success) {
                database_.PersistItemCharm(target->id,client.characterId,definition.charmProperty,
                    result.newValue,result.priorProtectionMask);
            } else database_.ClearItemCharmProtection(target->id,client.characterId,definition.charmProperty);
            target->info &= ~protocol::main_to_db::itemCharming::protectionFlag;
            const auto notice = protocol::EncodeItemProtectionNotice(*target);
            queued = QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true) && queued;
        } else if (applied) {
            const auto endurance = static_cast<std::uint8_t>(result.endurance > 0 ? result.endurance : 0);
            const auto notice = protocol::EncodeItemEnduranceNotice(target->id,endurance);
            queued = QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true) && queued;
            if (result.outcome == ItemCharmingOutcome::EnduranceLoss) {
                database_.PersistItemEndurance(target->id,client.characterId,endurance);
            } else {
                database_.PersistItemDeletion(client.characterId,*target,
                    protocol::main_to_db::itemTargetOperation::sourceReason,protocol::MakeItemDestructionMetadata(*target));
                if (result.compensationQuantity > 0) {
                    protocol::InventoryItem reward{};
                    if (protocol::MakeGeneratedGeneralStack(517,static_cast<std::uint32_t>(result.compensationQuantity),
                        itemDefinitions_,config_.country,reward)) {
                        InsertOwnedItem(client,reward,protocol::main_to_db::itemTargetOperation::sourceReason,queued);
                    }
                }
            }
        }
    }
    if (definition.kind == InventoryItemKind::General && definition.targetOperation == ItemTargetOperation::ChangePrefix) {
        const auto targetDefinition=itemDefinitions_.Find(target->index,config_.country);
        const auto* oldPrefix=itemDefinitions_.FindPrefix(*target);
        const auto result=BeginItemPrefixChange(*target,targetDefinition,oldPrefix?oldPrefix->level:0,
            target->prefix,definition.prefixChange,
            [this](std::int32_t id){return itemDefinitions_.FindPrefix(id)!=nullptr;},
            [this]{return random_.Next();},ItemCharmingCompensation);
        applied=result.outcome!=ItemPrefixChangeOutcome::Refused;
        if(result.outcome==ItemPrefixChangeOutcome::Changed || result.outcome==ItemPrefixChangeOutcome::ProtectedFailure) {
            if(result.outcome==ItemPrefixChangeOutcome::Changed) {
                target->prefixResolved = true;
                database_.PersistItemPrefix(target->id,client.characterId,target->prefix,result.priorProtectionMask);
            } else database_.ClearItemPrefixProtection(target->id,client.characterId);
            if (!target->ornament) target->info &= ~protocol::main_to_client::itemProtection::infoFlag;
            const auto notice=protocol::EncodeItemPrefixNotice(*target);
            queued=QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true)&&queued;
        } else if(result.outcome==ItemPrefixChangeOutcome::SameOrnamentPrefix) {
            const std::uint8_t notice[]{4,0,protocol::main_to_client::message,
                protocol::main_to_client::itemPrefixChange::sameOrnamentPrefix};
            queued=QueueOutput(client,notice,sizeof notice,true)&&queued;
        } else if(applied) {
            const auto endurance=static_cast<std::uint8_t>(result.endurance>0?result.endurance:0);
            const auto notice=protocol::EncodeItemEnduranceNotice(target->id,endurance);
            queued=QueueOutput(client,notice.data(),static_cast<DWORD>(notice.size()),true)&&queued;
            if(result.outcome==ItemPrefixChangeOutcome::EnduranceLoss)
                database_.PersistItemEndurance(target->id,client.characterId,endurance);
            else {
                database_.PersistItemDeletion(client.characterId,*target,
                    protocol::main_to_db::itemPrefixChange::targetDestructionReason,protocol::MakeItemDestructionMetadata(*target));
                if(result.compensationQuantity>0) {
                    protocol::InventoryItem reward{};
                    if(protocol::MakeGeneratedGeneralStack(517,static_cast<std::uint32_t>(result.compensationQuantity),itemDefinitions_,config_.country,reward)) {
                        const auto reason=result.rewardFamily==ItemPrefixChangeRewardFamily::Weapon?
                            protocol::main_to_db::itemPrefixChange::weaponRewardReason:protocol::main_to_db::itemPrefixChange::armorRewardReason;
                        InsertOwnedItem(client,reward,reason,queued);
                    }
                }
            }
        }
    }
    if (applied) {
        queued = ChangeOwnedItem(client, request.source, -1, protocol::main_to_db::itemTargetOperation::sourceReason) && queued;
    } else if (!source->quantity) {
        inventory.erase(source);
    }
    // Source consumption can invalidate vector iterators; the target's+A8 test is last.
    target = protocol::FindInventoryPosition(inventory, request.target);
    if (target != inventory.end() && target->id == request.target && IsSpentEquipment(*target)) {
        inventory.erase(target); // Original45D140 emits no additional packet or persistence write.
    }
    return queued;
}
} // namespace mainsvrt
