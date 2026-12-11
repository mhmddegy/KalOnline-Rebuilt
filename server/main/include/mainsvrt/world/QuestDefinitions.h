#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

namespace mainsvrt {

inline std::uint32_t PackQuestKey(std::int32_t quest, std::int32_t choice) noexcept
{
    return (static_cast<std::uint32_t>(quest) << 16) | static_cast<std::uint32_t>(choice);
}

struct QuestItemRequirement {
    std::int32_t index = 0;
    std::int32_t quantity = 0;
};

struct QuestCondition {
    enum class Kind { CharacterClass, Level, Specialty, Contribution, Items, Flag, Clear, NotClear, GeneralState, Party };
    Kind kind = Kind::Level;
    std::int32_t first = 0;
    std::int32_t second = 0;
    std::vector<QuestItemRequirement> items;
};

struct QuestItemAction {
    std::int32_t index = 0;
    std::int32_t prefix = 0;
    std::int32_t quantity = 0;
    bool insert = true;
};

struct QuestAction {
    enum class Kind { Html, Link, Items, Save, Clear, Contribution, SkillPoints, Experience, Teleport, GeneralState, Guide, Specialty, RandomItem, Redistribute };
    Kind kind = Kind::Html;
    std::int32_t first = 0;
    std::int32_t second = 0;
    std::int32_t third = 0;
    std::vector<QuestItemAction> items;
};

struct QuestCase {
    std::vector<QuestCondition> conditions;
    std::vector<QuestAction> actions;
};

struct QuestDefinition {
    std::int32_t linked = 0;
    std::vector<QuestCase> cases;
};

// Nodes are stable across forward references and repeated authored definitions.
class CQuestDefinitions {
public:
    QuestDefinition& Ensure(std::uint32_t key) { return quests_[key]; }
    const QuestDefinition* Find(std::uint32_t key) const noexcept
    {
        const auto found = quests_.find(key);
        return found == quests_.end() ? nullptr : &found->second;
    }
    std::size_t Size() const noexcept { return quests_.size(); }

private:
    std::map<std::uint32_t, QuestDefinition> quests_;
};

struct QuestProgress {
    std::int32_t flag = 0;
    std::int32_t cleared = 0;
};

} // namespace mainsvrt
