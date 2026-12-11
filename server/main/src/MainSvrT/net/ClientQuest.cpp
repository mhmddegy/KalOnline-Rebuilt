#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/NpcInteraction.h"
#include "mainsvrt/protocol/QuestInteraction.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/QuestDefinitions.h"
#include "mainsvrt/world/CharacterPoints.h"
#include "mainsvrt/world/GeneratedItems.h"
#include "mainsvrt/world/ItemGroups.h"
#include "mainsvrt/world/SkillReset.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/protocol/SpecialtyChange.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"

#include <algorithm>
#include <limits>
#include <new>

namespace mainsvrt {
namespace {
std::int32_t QuestId(std::uint32_t key) noexcept
{
    return static_cast<std::int16_t>(key >> 16);
}
}

bool CClientListener::HandleQuestRequest(Connection& client, std::uint8_t row,
                                          const std::uint8_t* data, std::size_t size)
{
    std::uint32_t key = 0;
    if (!protocol::DecodeQuestRequest(row, data, size, key)) return true;
    if (key == protocol::client_to_main::quest_state::controlKey && (GeneralState(client) & character_state::questControl)) {
        const auto packet = protocol::EncodeQuestStateControl();
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    return ProceedQuest(client, key);
}

bool CClientListener::MeetsQuestCondition(const Connection& client, const QuestCondition& condition) const
{
    const auto& profile = *client.loadedCharacter;
    const auto& properties = profile.properties;
    const auto find = [&](std::int32_t id) {
        const auto found = profile.questProgress.find(id);
        return found == profile.questProgress.end() ? QuestProgress{} : found->second;
    };
    switch (condition.kind) {
    case QuestCondition::Kind::GeneralState:
    {
        const auto packed = PackQuestGeneralState(condition.first, condition.second);
        return ((GeneralState(client) & QuestGeneralStateMask(packed)) != 0) == QuestGeneralStateEnabled(packed);
    }
    case QuestCondition::Kind::CharacterClass:
        return profile.characterClass == condition.first;
    case QuestCondition::Kind::Level:
        return properties.level >= condition.first;
    case QuestCondition::Kind::Specialty:
    {
        const auto packed = PackQuestKey(condition.first, static_cast<std::int32_t>(1u << (condition.second & 31)));
        return profile.characterClass == QuestId(packed) && (properties.specialty & (packed & 0xffffu)) != 0;
    }
    case QuestCondition::Kind::Contribution:
        return properties.contribution >= condition.first;
    case QuestCondition::Kind::Items:
        return std::all_of(condition.items.begin(), condition.items.end(), [&](const QuestItemRequirement& required) {
            return std::any_of(profile.inventory.begin(), profile.inventory.end(), [&](const protocol::InventoryItem& owned) {
                return owned.SupportsGenericItemOperations() && owned.index == required.index &&
                    static_cast<std::int32_t>(owned.quantity) >= required.quantity;
            });
        });
    case QuestCondition::Kind::Flag:
    {
        const auto packed = PackQuestKey(condition.first, condition.second);
        return find(QuestId(packed)).flag == static_cast<std::uint16_t>(packed);
    }
    case QuestCondition::Kind::Clear:
        return find(condition.first).cleared != 0;
    case QuestCondition::Kind::NotClear:
        return find(condition.first).cleared == 0;
    case QuestCondition::Kind::Party:
    {
        const auto party = parties_.find(client.partyId);
        const auto count = party == parties_.end() ? 0 : static_cast<std::int32_t>(party->second.count);
        return count >= condition.first;
    }
    }
    return false;
}

bool CClientListener::SaveQuestFlag(Connection& client, std::uint32_t key, bool cleared)
{
    auto& progress = client.loadedCharacter->questProgress;
    const auto quest = QuestId(key);
    const auto flag = static_cast<std::uint16_t>(key);
    auto found = progress.find(quest);
    const bool insert = found == progress.end();
    if (!insert && flag <= found->second.flag) {
        log_.Add(CLog::Error, "CPlayer::SaveQuestFlag() Already saved quest flag. (pid:%d, quest:%d, flag:%d)",
                 static_cast<int>(client.characterId), quest, static_cast<int>(flag));
        return true;
    }
    const QuestProgress value{flag, cleared ? 1 : 0};
    try {
        if (insert) {
            progress.emplace(quest, value);
        } else {
            found->second = value;
        }
    } catch (const std::bad_alloc&) {
        log_.Add(CLog::Error, "CPlayer::SaveQuestFlag() Failed to save quest flag. (pid:%d, quest:%d, flag:%d)",
                 static_cast<int>(client.characterId), quest, static_cast<int>(flag));
    }
    // The original sends both messages even if insertion failed; no Data response settles this mutation.
    const auto packet = protocol::EncodeQuestFlagNotice(static_cast<std::uint16_t>(quest),
                                                         static_cast<std::uint8_t>(flag), cleared ? 1 : 0);
    const bool queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    database_.PersistQuestFlag(client.characterId, static_cast<std::uint16_t>(quest),
                              static_cast<std::uint8_t>(flag), cleared ? 1 : 0, insert);
    return queued;
}

bool CClientListener::ExecuteQuestAction(Connection& client, const QuestAction& action)
{
    switch (action.kind) {
    case QuestAction::Kind::Specialty:
    {
        // 47ADA0: OR the authored bit, send the live value, persist the bit,
        // then invoke occupation automatic learning without a skill reset.
        auto& profile=*client.loadedCharacter;
        const auto mask=std::uint32_t{1} << (static_cast<std::uint32_t>(action.first)&31u);
        profile.properties.specialty=static_cast<std::uint8_t>(profile.properties.specialty|mask);
        const auto packet=protocol::EncodeSpecialtyChanged(profile.properties.specialty);
        bool queued=QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true);
        queued=database_.ChangeSpecialty(client.characterId,static_cast<std::uint8_t>(mask))&&queued;
        const auto plan=PlanQuestOccupation(CaptureSkillResetState(profile,skillDefinitions_));
        if(plan.status!=SkillResetStatus::Ready) {
            log_.Add(CLog::Error,"Quest occupation skill plan is not reconstructed. (pid:%d)",static_cast<int>(client.characterId));
            return queued;
        }
        return ApplySkillResetPlan(client,plan)&&queued;
    }
    case QuestAction::Kind::Redistribute:
    {
        // 4802D0 walks redistributable registered slots only; no bulk-reset
        // postpass or occupation autolearn occurs for this quest action.
        const auto plan=PlanQuestRedistribution(CaptureSkillResetState(*client.loadedCharacter,skillDefinitions_));
        if(plan.status!=SkillResetStatus::Ready) {
            log_.Add(CLog::Error,"Quest skill redistribution is not reconstructed. (pid:%d)",static_cast<int>(client.characterId));
            return true;
        }
        return ApplySkillResetPlan(client,plan);
    }
    case QuestAction::Kind::RandomItem:
    {
        // 426390/430630 select the first group without drawing. 430200 then
        // performs one shared 1..1000 draw on the group's ordered thresholds.
        const auto* selected=itemGroups_.SelectFirstChild(action.first,[this]{return random_.Next();});
        if(!selected || selected->count<=0)return true;
        protocol::InventoryItem reward;
        const auto status=CreateGeneratedItem(itemDefinitions_,config_.country,config_.itemVersion,
            GeneratedItemRequest{selected->itemIndex,selected->prefix,selected->count,0},reward);
        if(status==GeneratedItemStatus::MissingDefinition || status==GeneratedItemStatus::InvalidParameters)return true;
        if(status!=GeneratedItemStatus::Created) {
            log_.Add(CLog::Error,"Quest random item creation is not reconstructed. (pid:%d, index:%d)",
                static_cast<int>(client.characterId),selected->itemIndex);
            return true;
        }
        bool queued=true;
        if (InsertOwnedItem(client,reward,protocol::main_to_db::quest::itemReason,queued,false) == 1 && reward.questCommon)
            ++client.loadedCharacter->questItemCount;
        return queued;
    }
    case QuestAction::Kind::Guide:
    {
        // 460210: the authored argument is unused; table order is significant.
        struct GuideRow { int quest; int level; std::uint32_t page; };
        static const GuideRow rows[] = {
            {1, 1, 200001},
            {2, 1, 200002},
            {3, 1, 200003},
            {4, 6, 200004},
            {5, 8, 200005},
            {6, 10, 200006},
            {7, 11, 200007},
            {8, 12, 200008},
            {9, 13, 200009},
            {10, 14, 200010},
            {11, 15, 200011},
            {37, 15, 200066},
            {12, 16, 200012},
            {13, 17, 200013},
            {14, 18, 200014},
            {15, 19, 200015},
            {16, 20, 200016},
            {17, 21, 200017},
            {18, 23, 200018},
            {19, 25, 200019},
            {20, 26, 200020},
            {21, 27, 200021},
            {22, 28, 200022},
            {23, 29, 200023},
            {27, 30, 200026},
            {28, 31, 200027},
            {29, 32, 200028},
            {24, 33, 200024},
            {30, 34, 200029},
            {31, 35, 200030},
            {25, 36, 200025},
            {32, 37, 200031},
            {33, 38, 200032},
            {34, 39, 200033},
            {35, 40, 200034},
            {36, 41, 200047},
            {39, 41, 200048},
            {38, 42, 200049},
            {40, 42, 200050},
            {45, 43, 200051},
            {41, 43, 200052},
            {46, 44, 200053},
            {42, 44, 200054},
            {44, 45, 200055},
            {43, 45, 200056},
            {47, 46, 200057},
            {48, 47, 200058},
            {49, 48, 200059},
            {50, 49, 200060},
            {51, 50, 200061},
            {52, 51, 200062},
            {53, 52, 200063},
            {58, 53, 200064},
            {59, 54, 200065},
            {60, 55, 200065},
            {61, 56, 200065},
            {62, 57, 200065},
            {63, 58, 200065},
            {64, 59, 200065},
            {65, 60, 200065},
        };
        const auto& character = *client.loadedCharacter;
        std::uint32_t page = 200046;
        for (const auto& row : rows) {
            if (character.properties.level < row.level) { page = 200035; break; }
            if (character.questProgress.find(row.quest) == character.questProgress.end()) {
                page = row.page; break;
            }
        }
        const auto packet = protocol::EncodeNpcPage(page);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    case QuestAction::Kind::GeneralState:
    {
        const auto packed = PackQuestGeneralState(action.first, action.second);
        return SetGeneralState(client, QuestGeneralStateMask(packed), QuestGeneralStateEnabled(packed));
    }
    case QuestAction::Kind::Teleport:
    {
        // Keep the authored signed map until validation; coordinates use original DWORD ADD wrapping.
        if (action.first == -1) {
            log_.Add(CLog::Error, "Map# Is -1. (PID:%d  UID :%d)",
                     static_cast<int>(client.characterId), static_cast<int>(client.accountId));
            return true;
        }
        if (action.first < 0 || action.first >= 32) return true;
        const SavedDestination target{"", static_cast<std::uint8_t>(action.first),
            static_cast<std::uint32_t>(action.second) + 32u,
            static_cast<std::uint32_t>(action.third) + 32u, 0};
        return QueueTravelOffer(client, target);
    }
    case QuestAction::Kind::Experience:
        return GrantExperience(client, static_cast<std::uint64_t>(static_cast<std::int64_t>(action.first)));
    case QuestAction::Kind::Contribution:
    case QuestAction::Kind::SkillPoints:
    {
        auto& properties = client.loadedCharacter->properties;
        const bool contribution = action.kind == QuestAction::Kind::Contribution;
        auto& points = contribution ? properties.contribution : properties.skillPoints;
        points = AddCharacterPoints(points, action.first);
        const auto property = contribution ? protocol::character_property::contribution :
            protocol::character_property::unspentSkillPoints;
        const auto wireValue = static_cast<std::uint16_t>(points);
        const auto packet = protocol::EncodePropertyWord(property, wireValue);
        const bool queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
        database_.PersistQuestPoint(client.characterId, property, wireValue);
        return queued;
    }
    case QuestAction::Kind::Html:
    {
        const auto packet = protocol::EncodeNpcPage(static_cast<std::uint32_t>(action.first));
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    case QuestAction::Kind::Link:
        return ProceedQuest(client, PackQuestKey(action.first, action.second), true);
    case QuestAction::Kind::Save:
    case QuestAction::Kind::Clear:
        return SaveQuestFlag(client, PackQuestKey(action.first, action.second), action.kind == QuestAction::Kind::Clear);
    case QuestAction::Kind::Items:
    {
        bool queued = true;
        for (const auto& requested : action.items) {
            if (requested.insert) {
                if (requested.index < 0 || requested.index > 0xffff || requested.quantity <= 0) {
                    log_.Add(CLog::Error, "Quest item creation parameters are not reconstructed. (pid:%d, index:%d)",
                             static_cast<int>(client.characterId), requested.index);
                    continue;
                }
                protocol::InventoryItem reward{};
                const GeneratedItemRequest request{requested.index, requested.prefix, requested.quantity, -1};
                const auto created = CreateGeneratedItem(itemDefinitions_, config_.country, config_.itemVersion, request, reward);
                if (created == GeneratedItemStatus::MissingDefinition) {
                    continue;
                }
                if (created != GeneratedItemStatus::Created) {
                    log_.Add(CLog::Error, "Quest item creation is not reconstructed. (pid:%d, index:%d, result:%d)",
                             static_cast<int>(client.characterId), requested.index, static_cast<int>(created));
                    continue;
                }
                if (InsertOwnedItem(client, reward, protocol::main_to_db::quest::itemReason, queued) == 1 && reward.questCommon)
                    ++client.loadedCharacter->questItemCount;
            } else {
                auto& inventory = client.loadedCharacter->inventory;
                const auto item = std::find_if(inventory.begin(), inventory.end(), [&](const protocol::InventoryItem& owned) {
                    return owned.SupportsGenericItemOperations() && owned.index == requested.index &&
                        static_cast<std::int32_t>(owned.quantity) >= requested.quantity;
                });
                if (item == inventory.end()) {
                    log_.Add(CLog::Error, "CActionItem::Action() Can't remove Quest Item. (pid:%d, index:%d, num:%d)",
                             static_cast<int>(client.characterId), requested.index, requested.quantity);
                    continue;
                }
                const bool ordinarySingle = !item->stackable && item->quantity == 1 && requested.quantity == 1 &&
                    !item->weapon.present && !item->armor.present && !item->ornament && !item->currency;
                if ((!item->stackable && !ordinarySingle) || item->currency || requested.quantity <= 0) {
                    log_.Add(CLog::Error, "Quest item removal class or quantity is not reconstructed. (pid:%d, index:%d)",
                             static_cast<int>(client.characterId), requested.index);
                    continue;
                }
                if (item->questCommon && item->quantity == static_cast<std::uint32_t>(requested.quantity))
                    --client.loadedCharacter->questItemCount;
                queued = ChangeOwnedItem(client, item->id, -requested.quantity, protocol::main_to_db::quest::itemReason) && queued;
            }
        }
        return queued;
    }
    }
    return true;
}

bool CClientListener::ProceedQuest(Connection& client, std::uint32_t key, bool linked)
{
    const auto* quest = quests_ ? quests_->Find(key) : nullptr;
    if (!quest || (!linked && quest->linked)) {
        return true;
    }
    for (const auto& branch : quest->cases) {
        if (!std::all_of(branch.conditions.begin(), branch.conditions.end(), [&](const QuestCondition& condition) {
            return MeetsQuestCondition(client, condition);
        })) {
            continue;
        }
        bool queued = true;
        // Every action runs, including after an equal flag, unavailable reward, or failed item debit.
        for (const auto& action : branch.actions) {
            queued = ExecuteQuestAction(client, action) && queued;
        }
        return queued;
    }
    log_.Add(CLog::Error, "CQuest::Proceed() No Meet Condition. (Quest:%x, PID:%d)",
             key, static_cast<int>(client.characterId));
    return true;
}
} // namespace mainsvrt
