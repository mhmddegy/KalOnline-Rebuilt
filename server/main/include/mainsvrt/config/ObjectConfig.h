#pragma once

#include "mainsvrt/config/Config.h"

#include <cstddef>
#include <cstdint>
#include <map>
#include <array>

namespace mainsvrt {

class CItemDefinitions;
class CItemGroups;
struct CMainConfig;
class CMonsterDefinitions;
class CQuestDefinitions;
class CServiceActors;
class CSkillDefinitions;
class CWorldMaps;

class CObjectConfig : private CConfig {
public:
    struct GoodsItem { int index; int prefix; int quantity; };
    const std::map<int, std::vector<GoodsItem>>& Goods() const noexcept { return goods_; }
    bool OpenStartupFiles(CLog& log, const std::string& mapDirectory, CWorldMaps& maps,
                          CItemDefinitions& itemDefinitions, CServiceActors& serviceActors,
                          CSkillDefinitions& skillDefinitions, CMonsterDefinitions& monsterDefinitions,
                          CItemGroups& itemGroups, const CMainConfig& config, CQuestDefinitions* quests = nullptr);

private:
    std::map<int, std::vector<GoodsItem>> goods_;
    struct RecordToken {
        Token token;
        std::string text;
    };

    struct ServicePlacement {
        int kind = 0;
        int map = -1;
        int x = 0;
        int y = 0;
        int z = 0;
        int shape = 0;
        int html = 0;
        int castleId = 0;
        int warRelation = 0;
        std::array<int, 2> scenario{};
        std::array<int, 2> siegePosition{};
        std::array<int, 2> siegeDirection{};
        std::vector<std::array<int, 3>> teleports;
        std::uint32_t questKey = 0;
        std::int64_t directionX = -1;
        std::int64_t directionY = -1;
        std::uint32_t countries = 0;
    };

    struct ServiceRecords {
        std::map<int, int> definitions;
        std::map<int, ServicePlacement> placements;
    };

    bool OpenFile(const char* path, CLog& log, const std::string& mapDirectory, CWorldMaps& maps,
                  CItemDefinitions& itemDefinitions, ServiceRecords& serviceRecords, CSkillDefinitions& skillDefinitions,
                  CMonsterDefinitions& monsterDefinitions, CItemGroups& itemGroups, CQuestDefinitions& quests, const CMainConfig& config);
    bool ReadRecord(std::FILE* file, const char* path, CLog& log, std::vector<RecordToken>* record);
    static bool RegisterQuest(const std::vector<RecordToken>& record, CQuestDefinitions& definitions, CLog& log);
    static bool RegisterMap(const std::vector<RecordToken>& record, const std::string& directory, CWorldMaps& maps);
    static bool RegisterGoto(const std::vector<RecordToken>& record, CWorldMaps& maps, const CMainConfig& config, CLog& log);
    static bool RegisterPortal(const std::vector<RecordToken>& record, CWorldMaps& maps, int country);
    bool RegisterGoods(const std::vector<RecordToken>& record, CLog& log);
    static bool RegisterItem(const std::vector<RecordToken>& record, CItemDefinitions& itemDefinitions, CLog& log,
                             const CMainConfig& config, bool& propertyFailed);
    static bool RegisterPrefix(const std::vector<RecordToken>& record, CItemDefinitions& itemDefinitions, CLog& log, bool& propertyFailed);
    static bool RegisterSkill(const std::vector<RecordToken>& record, CSkillDefinitions& skillDefinitions, CLog& log);
    static bool ReadNestedProperty(const std::vector<RecordToken>& record, std::size_t& cursor,
                                   const char*& property, std::size_t& end);
    static int ReadRecordInteger(const std::vector<RecordToken>& record, std::size_t position, std::size_t end);
    static bool RegisterItemGroup(const std::vector<RecordToken>& record, bool outer, CItemGroups& itemGroups,
                                  std::uint32_t systemFlags, CLog& log);
    static bool RegisterMonster(const std::vector<RecordToken>& record, CMonsterDefinitions& monsters,
                                const CMainConfig& config, CLog& log);
    static bool RegisterMonsterArea(const std::vector<RecordToken>& record, CMonsterDefinitions& monsters,
                                    const CWorldMaps& maps, CLog& log);
    static bool RegisterServiceRecord(const std::vector<RecordToken>& record, bool placement, const CWorldMaps& maps,
                                      ServiceRecords& serviceRecords, CLog& log);
    static bool BuildServiceActors(const ServiceRecords& records, const CWorldMaps& maps, CServiceActors& actors,
                                   CLog& log, int country);
};

} // namespace mainsvrt
