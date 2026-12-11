#include "mainsvrt/config/ObjectConfig.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/ItemGroups.h"

#include <cstring>
#include <utility>
#include <vector>

namespace mainsvrt {
namespace {

constexpr int defaultMoneyIndex = 31;

} // namespace

bool CObjectConfig::RegisterItemGroup(const std::vector<RecordToken>& record, bool outer, CItemGroups& itemGroups,
                                     std::uint32_t systemFlags, CLog& log)
{
    std::vector<CItemGroups::Child> children;
    std::vector<CItemGroups::Entry> entries;
    int index = 0;
    std::size_t cursor = 0;
    while (cursor < record.size()) {
        const char* property = nullptr;
        std::size_t end = 0;
        if (!ReadNestedProperty(record, cursor, property, end)) {
            return false;
        }
        if (_stricmp(property, "index") == 0) {
            index = ReadRecordInteger(record, cursor, end);
            cursor = end + 1;
            continue;
        }
        const bool money = _stricmp(property, "money") == 0;
        if (outer ? _stricmp(property, "group") != 0 : !money && _stricmp(property, "item") != 0) {
            return false;
        }
        while (cursor < end) {
            if (record[cursor++].token != Token::Open) {
                return false;
            }
            const auto first = cursor;
            while (cursor < end && record[cursor].token == Token::Variable) {
                ++cursor;
            }
            if (cursor == end || record[cursor].token != Token::Close) {
                return false;
            }
            const auto threshold = ReadRecordInteger(record, first, cursor);
            const auto value = ReadRecordInteger(record, first + 1, cursor);
            if (outer) {
                children.push_back({threshold, value});
            } else if (money) {
                const auto amount = (systemFlags & protocol::system_flag::doubleExperience)
                    ? static_cast<std::int32_t>(static_cast<std::uint32_t>(value) * 5u) : value;
                entries.push_back({threshold, defaultMoneyIndex, 0, amount});
            } else {
                const auto prefix = ReadRecordInteger(record, first + 2, cursor);
                const auto count = first + 3 < cursor ? ReadRecordInteger(record, first + 3, cursor) : 1;
                entries.push_back({threshold, value, prefix, count});
            }
            ++cursor;
        }
        cursor = end + 1;
    }

    if (outer) {
        if (itemGroups.RegisterItemGroup(index, std::move(children))) {
            return true;
        }
        log.Add(CLog::Error, "CItem::InsertItemGroup() Duplicate ItemGroup. (Index:%d)", index);
    } else {
        if (itemGroups.RegisterGroup(index, std::move(entries))) {
            return true;
        }
        log.Add(CLog::Error, "CItemGroup::InsertGroup() Duplicate Group. (GroupID:%d)", index);
    }
    return false;
}

} // namespace mainsvrt
