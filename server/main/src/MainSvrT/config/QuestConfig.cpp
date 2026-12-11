#include "mainsvrt/config/ObjectConfig.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/QuestDefinitions.h"

#include <cstdlib>
#include <cstring>
#include <functional>
#include <utility>

namespace mainsvrt {
bool CObjectConfig::RegisterQuest(const std::vector<RecordToken>& record, CQuestDefinitions& definitions, CLog& log)
{
    const auto numbers = [&](std::size_t start, std::size_t end, std::initializer_list<std::int32_t*> values) {
        if (end - start != values.size()) {
            return false;
        }
        for (auto* value : values) {
            if (record[start].token != Token::Variable) {
                return false;
            }
            *value = ReadRecordInteger(record, start++, end);
        }
        return true;
    };
    const auto equal = [](const char* left, const char* right) { return _stricmp(left, right) == 0; };
    const auto readBlock = [&](std::size_t& cursor, std::size_t limit, const char*& name, std::size_t& end) {
        return cursor < limit && ReadNestedProperty(record, cursor, name, end) && end < limit;
    };
    const auto parseCondition = [&](const char* name, std::size_t start, std::size_t end, QuestCondition& condition) {
        if (equal(name, "item")) {
            condition.kind = QuestCondition::Kind::Items;
            while (start < end) {
                if (record[start++].token != Token::Open) {
                    return false;
                }
                QuestItemRequirement requirement;
                if (start + 2 >= end || !numbers(start, start + 2, {&requirement.index, &requirement.quantity}) ||
                    record[start + 2].token != Token::Close) {
                    return false;
                }
                start += 3;
                condition.items.push_back(requirement);
            }
            return true;
        }
        if (equal(name, "class")) condition.kind = QuestCondition::Kind::CharacterClass;
        else if (equal(name, "level")) condition.kind = QuestCondition::Kind::Level;
        else if (equal(name, "specialty")) condition.kind = QuestCondition::Kind::Specialty;
        else if (equal(name, "contribute")) condition.kind = QuestCondition::Kind::Contribution;
        else if (equal(name, "quest")) condition.kind = QuestCondition::Kind::Flag;
        else if (equal(name, "clear")) condition.kind = QuestCondition::Kind::Clear;
        else if (equal(name, "notclear")) condition.kind = QuestCondition::Kind::NotClear;
        else if (equal(name, "gstate")) condition.kind = QuestCondition::Kind::GeneralState;
        else if (equal(name, "party")) condition.kind = QuestCondition::Kind::Party;
        else {
            log.Add(CLog::Error, "Quest condition '%s' is not reconstructed.", name);
            return false;
        }
        if (condition.kind == QuestCondition::Kind::Flag || condition.kind == QuestCondition::Kind::Specialty ||
            condition.kind == QuestCondition::Kind::GeneralState) {
            return numbers(start, end, {&condition.first, &condition.second});
        }
        return numbers(start, end, {&condition.first});
    };
    const auto parseAction = [&](const char* name, std::size_t start, std::size_t end, QuestAction& action) {
        if (equal(name, "specialty") || equal(name, "itemrand")) {
            action.kind = equal(name, "specialty") ? QuestAction::Kind::Specialty : QuestAction::Kind::RandomItem;
            return numbers(start, end, {&action.first});
        }
        if (equal(name, "redistribute")) {
            action.kind = QuestAction::Kind::Redistribute;
            return start == end;
        }
        if (equal(name, "guide")) {
            action.kind = QuestAction::Kind::Guide;
            return numbers(start, end, {&action.first});
        }
        if (equal(name, "item")) {
            action.kind = QuestAction::Kind::Items;
            while (start < end) {
                const char* mode = nullptr;
                std::size_t rowEnd = 0;
                if (!readBlock(start, end, mode, rowEnd)) {
                    return false;
                }
                QuestItemAction item;
                if (equal(mode, "in")) {
                    if (!numbers(start, rowEnd, {&item.index, &item.prefix, &item.quantity})) return false;
                } else if (equal(mode, "out")) {
                    item.insert = false;
                    if (!numbers(start, rowEnd, {&item.index, &item.quantity})) return false;
                } else {
                    log.Add(CLog::Error, "Quest item action '%s' is not reconstructed.", mode);
                    return false;
                }
                action.items.push_back(item);
                start = rowEnd + 1;
            }
            return true;
        }
        if (equal(name, "html") || equal(name, "contribute") || equal(name, "supoint") || equal(name, "exp")) {
            action.kind = equal(name, "html") ? QuestAction::Kind::Html :
                (equal(name, "contribute") ? QuestAction::Kind::Contribution :
                 (equal(name, "supoint") ? QuestAction::Kind::SkillPoints : QuestAction::Kind::Experience));
            return numbers(start, end, {&action.first});
        }
        if (equal(name, "teleport")) {
            action.kind = QuestAction::Kind::Teleport;
            return numbers(start, end, {&action.first, &action.second, &action.third});
        }
        if (equal(name, "link")) action.kind = QuestAction::Kind::Link;
        else if (equal(name, "save")) action.kind = QuestAction::Kind::Save;
        else if (equal(name, "clear")) action.kind = QuestAction::Kind::Clear;
        else if (equal(name, "gstate")) action.kind = QuestAction::Kind::GeneralState;
        else {
            log.Add(CLog::Error, "Quest action '%s' is not reconstructed.", name);
            return false;
        }
        if (!numbers(start, end, {&action.first, &action.second})) return false;
        if (action.kind == QuestAction::Kind::Link) {
            definitions.Ensure(PackQuestKey(action.first, action.second));
        }
        return true;
    };

    QuestDefinition* quest = nullptr;
    std::size_t cursor = 0;
    while (cursor < record.size()) {
        const char* property = nullptr;
        std::size_t end = 0;
        if (!ReadNestedProperty(record, cursor, property, end)) {
            return false;
        }
        if (!quest) {
            std::int32_t questId = 0, choice = 0;
            if (!equal(property, "index") || !numbers(cursor, end, {&questId, &choice})) {
                return false;
            }
            quest = &definitions.Ensure(PackQuestKey(questId, choice));
        } else if (equal(property, "linked")) {
            if (!numbers(cursor, end, {&quest->linked})) return false;
        } else if (equal(property, "case")) {
            QuestCase branch;
            while (cursor < end) {
                const char* block = nullptr;
                std::size_t blockEnd = 0;
                if (!readBlock(cursor, end, block, blockEnd) || (!equal(block, "if") && !equal(block, "then"))) {
                    return false;
                }
                const bool conditions = equal(block, "if");
                while (cursor < blockEnd) {
                    const char* operation = nullptr;
                    std::size_t operationEnd = 0;
                    if (!readBlock(cursor, blockEnd, operation, operationEnd)) return false;
                    if (conditions) {
                        QuestCondition condition;
                        if (!parseCondition(operation, cursor, operationEnd, condition)) return false;
                        branch.conditions.push_back(std::move(condition));
                    } else {
                        QuestAction action;
                        if (!parseAction(operation, cursor, operationEnd, action)) return false;
                        branch.actions.push_back(std::move(action));
                    }
                    cursor = operationEnd + 1;
                }
                cursor = blockEnd + 1;
            }
            quest->cases.push_back(std::move(branch));
        } else {
            return false;
        }
        cursor = end + 1;
    }
    return quest != nullptr;
}
} // namespace mainsvrt
