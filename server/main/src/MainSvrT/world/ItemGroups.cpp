#include "mainsvrt/world/ItemGroups.h"

#include <algorithm>
#include <utility>

namespace mainsvrt {
namespace {

template<class Entry>
auto FindThreshold(const std::vector<Entry>& entries, std::uint32_t random)
{
    const auto roll = 1 + static_cast<int>(random % 1000u);
    return std::find_if(entries.begin(), entries.end(), [roll](const Entry& entry) {
        return roll <= entry.threshold;
    });
}

} // namespace

bool CItemGroups::RegisterGroup(int index, std::vector<Entry> entries)
{
    return groups_.emplace(index, std::move(entries)).second;
}

bool CItemGroups::RegisterItemGroup(int index, std::vector<Child> children)
{
    for (auto& child : children) {
        child.resolved = groups_.count(child.groupIndex) != 0;
    }
    return itemGroups_.emplace(index, std::move(children)).second;
}

const CItemGroups::Entry* CItemGroups::Select(int index, const std::function<std::uint32_t()>& draw) const
{
    const auto outer = itemGroups_.find(index);
    if (outer == itemGroups_.end()) {
        return nullptr;
    }
    const auto child = FindThreshold(outer->second, draw());
    if (child == outer->second.end() || !child->resolved) {
        return nullptr;
    }
    const auto& group = groups_.find(child->groupIndex)->second;
    const auto entry = FindThreshold(group, draw());
    return entry == group.end() ? nullptr : &*entry;
}

const CItemGroups::Entry* CItemGroups::SelectFirstChild(int index, const std::function<std::uint32_t()>& draw) const
{
    const auto outer=itemGroups_.find(index);
    if(outer==itemGroups_.end() || outer->second.empty() || !outer->second.front().resolved) return nullptr;
    const auto& entries=groups_.find(outer->second.front().groupIndex)->second;
    const auto selected=FindThreshold(entries,draw());
    return selected==entries.end()?nullptr:&*selected;
}

} // namespace mainsvrt
