#include "mainsvrt/config/ObjectConfig.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/CocoonForm.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/ItemGroups.h"
#include "mainsvrt/world/MonsterDefinitions.h"
#include "mainsvrt/world/QuestDefinitions.h"
#include "mainsvrt/world/ServiceActors.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/world/WorldMaps.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <limits>
#include <memory>
#include <utility>

namespace mainsvrt {
namespace {

//41D640 and matching initializer4AC1F0: one shared symbol map supplies
// class, subtype, wearer and specialty-property aliases.
std::int32_t LookupItemSymbol(const std::string& name)
{
    struct Entry { const char* name; std::int32_t value; };
    static constexpr Entry entries[]{
        {"weapon",0},
        {"defense",1},
        {"ornament",2},
        {"general",3},
        {"quest",4},
        {"money",5},
        {"sword",0},
        {"wand",1},
        {"bow",2},
        {"shield",3},
        {"helmet",4},
        {"upperarmor",5},
        {"lowerarmor",6},
        {"gauntlet",7},
        {"boots",8},
        {"ring",9},
        {"necklace",10},
        {"trinket",11},
        {"refresh",12},
        {"charm",13},
        {"gem",14},
        {"etc",15},
        {"coin",16},
        {"common",17},
        {"repair",18},
        {"knight",0},
        {"mage",1},
        {"archer",2},
        {"warrior",3},
        {"assassin",4},
        {"talisman",5},
        {"spiritknight",6},
        {"monk",7},
        {"hp",7},
        {"mp",8},
        {"xattack",27},
        {"xmagic",28},
        {"xhit",9},
        {"xdefense",15},
        {"xdodge",10},
        {"all",-1},
        {"transform",6},
        {"cocoon",19},
        {"mask",20},
        {"sword2h",21},
        {"standard",22}
    };
    for(const auto& entry:entries) if(_stricmp(name.c_str(),entry.name)==0)return entry.value;
    return -1;
}

struct FlatModifierConstructor {
    const char* name;
    ItemModifierSymbol symbol;
    ItemModifierProperty property;
    unsigned operands;
    bool duplicateFirst;
};

//41DD00/41F220 share constructors, but only the item factory reads a mode.
const FlatModifierConstructor* FindFlatModifier(const char* name, bool prefix)
{
    using Symbol = ItemModifierSymbol;
    using Property = ItemModifierProperty;
    static constexpr FlatModifierConstructor constructors[]{
        {"str",Symbol::Strength,Property::Strength,1,false},
        {"hth",Symbol::Health,Property::Health,1,false},
        {"int",Symbol::Intelligence,Property::Intelligence,1,false},
        {"wis",Symbol::Wisdom,Property::Wisdom,1,false},
        {"dex",Symbol::Dexterity,Property::Dexterity,1,false},
        {"hp",Symbol::MaximumHp,Property::MaximumHp,1,false},
        {"mp",Symbol::MaximumMp,Property::MaximumMp,1,false},
        {"hit",Symbol::Hit,Property::Hit,1,false},
        {"dodge",Symbol::Dodge,Property::Dodge,1,false},
        {"attack",Symbol::PhysicalAttack,Property::PhysicalAttack,2,false},
        {"magic",Symbol::MagicAttack,Property::MagicAttack,2,false},
        {"defense",Symbol::Defense,Property::Defense,1,true},
        {"absorb",Symbol::Absorption,Property::Absorption,1,false},
        {"aspeed",Symbol::AttackSpeed,Property::AttackSpeed,1,false},
        {"mspeed",Symbol::MovementSpeed,Property::MovementSpeed,1,false},
        {"resistfire",Symbol::FireResistance,Property::FireResistance,1,false},
        {"resistice",Symbol::IceResistance,Property::IceResistance,1,false},
        {"resistlitning",Symbol::LightningResistance,Property::LightningResistance,1,false},
        {"resistcurse",Symbol::CurseResistance,Property::CurseResistance,1,false},
        {"resistpalsy",Symbol::PalsyResistance,Property::PalsyResistance,1,false}
    };
    for (const auto& entry : constructors) {
        if (_stricmp(name,entry.name) == 0) {
            return prefix && (entry.symbol == Symbol::AttackSpeed || entry.symbol == Symbol::MovementSpeed)
                ? nullptr : &entry;
        }
    }
    return nullptr;
}

ItemModifier MakeFlatModifier(const FlatModifierConstructor& constructor, int first, int second)
{
    return {constructor.property,first,constructor.duplicateFirst ? first : second,1};
}

struct ObjectFile {
    const char* label;
    const char* path;
};

constexpr ObjectFile startupFiles[] = {
    {"Map", "Config\\InitMap.txt"},
    {"InitMonster", "Config\\InitMonster.txt"},
    {"GenMonster", "Config\\GenMonster.txt"},
    {"InitItem", "Config\\InitItem.txt"},
    {"Prefix", "Config\\Prefix.txt"},
    {"ItemGroup", "Config\\ItemGroup.txt"},
    {"Goods", "Config\\Goods.txt"},
    {"InitNPC", "Config\\InitNPC.txt"},
    {"InitSkill", "Config\\InitSkill.txt"},
    {"Quest", "Config\\Quest.txt"},
    {"Etc", "Config\\Etc.txt"}
};

constexpr const char* objectClasses[] = {
    "initmap", "monster", "genmonster", "item", "prefix", "group", "itemgroup",
    "npc", "gennpc", "skill", "quest", "goto", "portal", "goods"
};

constexpr const char* additionalMonsterProperties[] = {
    "int", "wis", "mp", "magic", "resist", "skill", "skillinfo", "quest", "citem"
};

constexpr const char* weaponWearerClassKeys[] = {
    "knight", "mage", "archer", "warrior", "assassin", "talisman", "spiritknight"
};

constexpr const char* weaponMetadataProperties[] = {
    "image", "action", "code", "level", "wear", "buy", "sell", "endurance", "maxprotect", "desc"
};

bool IsKnownClass(const char* name)
{
    return std::any_of(std::begin(objectClasses), std::end(objectClasses),
                       [name](const char* entry) { return _stricmp(name, entry) == 0; });
}

bool ReadInteger(const std::string& text, int& value)
{
    char* end = nullptr;
    errno = 0;
    const long parsed = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str() || *end || errno == ERANGE ||
        parsed < (std::numeric_limits<int>::min)() || parsed > (std::numeric_limits<int>::max)()) {
        return false;
    }
    value = static_cast<int>(parsed);
    return true;
}

int MonsterPixelCoordinate(int tile)
{
    const auto pixels = static_cast<std::uint32_t>(tile) * surface_grid::pixelsPerTile;
    if (pixels & 0x80000000u) {
        return static_cast<int>(std::int64_t{pixels} - (std::int64_t{1} << 32));
    }
    return static_cast<int>(pixels);
}

} // namespace

bool CObjectConfig::OpenStartupFiles(CLog& log, const std::string& mapDirectory, CWorldMaps& maps,
                                     CItemDefinitions& itemDefinitions, CServiceActors& serviceActors,
                                     CSkillDefinitions& skillDefinitions, CMonsterDefinitions& monsterDefinitions,
                                     CItemGroups& itemGroups, const CMainConfig& config, CQuestDefinitions* quests)
{
    goods_.clear();
    CWorldMaps pendingMaps;
    CItemDefinitions pendingItems;
    CServiceActors pendingActors;
    CSkillDefinitions pendingSkills;
    CMonsterDefinitions pendingMonsters;
    CItemGroups pendingItemGroups;
    ServiceRecords serviceRecords;
    CQuestDefinitions pendingQuests;
    for (const auto& file : startupFiles) {
        log.Add(CLog::Info, "Reading [%s] . . .", file.label);
        if (!OpenFile(file.path, log, mapDirectory, pendingMaps, pendingItems, serviceRecords, pendingSkills,
                      pendingMonsters, pendingItemGroups, pendingQuests, config)) {
            return false;
        }
    }
    if (!BuildServiceActors(serviceRecords, pendingMaps, pendingActors, log, config.country)) {
        return false;
    }
    maps = std::move(pendingMaps);
    itemDefinitions = std::move(pendingItems);
    serviceActors = std::move(pendingActors);
    skillDefinitions = std::move(pendingSkills);
    monsterDefinitions = std::move(pendingMonsters);
    itemGroups = std::move(pendingItemGroups);
    if (quests) {
        *quests = std::move(pendingQuests);
    }
    return true;
}

bool CObjectConfig::OpenFile(const char* path, CLog& log, const std::string& mapDirectory, CWorldMaps& maps,
                             CItemDefinitions& itemDefinitions, ServiceRecords& serviceRecords,
                             CSkillDefinitions& skillDefinitions, CMonsterDefinitions& monsterDefinitions,
                             CItemGroups& itemGroups, CQuestDefinitions& quests, const CMainConfig& config)
{
    std::FILE* opened = nullptr;
    if (fopen_s(&opened, path, "rb") != 0) {
        log.Add(CLog::Error, "'%s' File open failed at CObjectDB::Open", path);
        return false;
    }
    const std::unique_ptr<std::FILE, decltype(&std::fclose)> file(opened, std::fclose);
    line_ = 1;
    for (Token token = ReadToken(opened); token != Token::End; token = ReadToken(opened)) {
        if (token == Token::Newline) {
            continue;
        }
        if (token == Token::Close) {
            log.Add(CLog::Error, "Unmatched close parenthesis at CObjectDB::Open, %s(%d)", path, line_);
            continue;
        }
        if (token == Token::Open) {
            token = ReadToken(opened);
            if (token == Token::Variable && IsKnownClass(symbol_.c_str())) {
                const bool isQuest = _stricmp(symbol_.c_str(), "quest") == 0;
                const bool isMap = _stricmp(symbol_.c_str(), "initmap") == 0;
                const bool isGoods = _stricmp(symbol_.c_str(), "goods") == 0;
                const bool isGoto = _stricmp(symbol_.c_str(), "goto") == 0;
                const bool isPortal = _stricmp(symbol_.c_str(), "portal") == 0;
                const bool isItem = _stricmp(symbol_.c_str(), "item") == 0;
                const bool isPrefix = _stricmp(symbol_.c_str(), "prefix") == 0;
                const bool isOuterGroup = _stricmp(symbol_.c_str(), "itemgroup") == 0;
                const bool isItemGroup = isOuterGroup || _stricmp(symbol_.c_str(), "group") == 0;
                const bool isSkill = _stricmp(symbol_.c_str(), "skill") == 0;
                const bool isMonster = _stricmp(symbol_.c_str(), "monster") == 0;
                const bool isMonsterArea = _stricmp(symbol_.c_str(), "genmonster") == 0;
                const bool isServicePlacement = _stricmp(symbol_.c_str(), "gennpc") == 0;
                const bool isService = isServicePlacement || _stricmp(symbol_.c_str(), "npc") == 0;
                const bool supported = isQuest || isMap || isGoods || isGoto || isPortal || isItem || isPrefix || isItemGroup || isService || isSkill || isMonster || isMonsterArea;
                std::vector<RecordToken> record;
                if (!ReadRecord(opened, path, log, supported ? &record : nullptr)) {
                    log.Add(CLog::Error, "Invalid format %s(%d) at CObjectDB::Open(Load())", path, line_);
                    return false;
                }
                // Class dispatch and OnLoad state belong to the object owners.
                if (!supported) {
                    return false;
                }
                bool registered;
                bool recordPropertyFailed = false;
                if (isQuest) {
                    registered = RegisterQuest(record, quests, log);
                } else if (isMap) {
                    registered = RegisterMap(record, mapDirectory, maps);
                } else if (isGoods) {
                    registered = RegisterGoods(record, log);
                } else if (isGoto) {
                    registered = RegisterGoto(record, maps, config, log);
                } else if (isPortal) {
                    registered = RegisterPortal(record, maps, config.country);
                } else if (isItem) {
                    registered = RegisterItem(record, itemDefinitions, log, config, recordPropertyFailed);
                } else if (isPrefix) {
                    registered = RegisterPrefix(record, itemDefinitions, log, recordPropertyFailed);
                } else if (isItemGroup) {
                    registered = RegisterItemGroup(record, isOuterGroup, itemGroups, config.systemFlags, log);
                } else if (isSkill) {
                    registered = RegisterSkill(record, skillDefinitions, log);
                } else if (isMonster) {
                    registered = RegisterMonster(record, monsterDefinitions, config, log);
                } else if (isMonsterArea) {
                    registered = RegisterMonsterArea(record, monsterDefinitions, maps, log);
                } else {
                    registered = RegisterServiceRecord(record, isServicePlacement, maps, serviceRecords, log);
                }
                if (!registered) {
                    if (isQuest || isSkill || isMonster || isMonsterArea || isItemGroup || recordPropertyFailed) {
                        log.Add(CLog::Error, "Invalid format %s line(%d) at CObjectDB::Load", path, line_);
                    }
                    log.Add(CLog::Error, "Invalid format %s(%d) at CObjectDB::Open(Load())", path, line_);
                    return false;
                }
                continue;
            }
        }
        log.Add(CLog::Error, "Invalid format %s(%d) at CObjectDB::Open", path, line_);
        ConsumeLine(opened, token);
    }
    return true;
}

bool CObjectConfig::ReadRecord(std::FILE* file, const char* path, CLog& log, std::vector<RecordToken>* record)
{
    int depth = 0;
    Token token = ReadToken(file);
    for (;; token = ReadToken(file)) {
        if (token == Token::Open) {
            ++depth;
        } else if (token == Token::Close) {
            if (!depth) {
                return true;
            }
            --depth;
        } else if (token != Token::Variable && token != Token::String && token != Token::Newline) {
            break;
        }
        if (record && token != Token::Newline) {
            record->push_back({token, token == Token::Variable || token == Token::String ? symbol_ : std::string{}});
        }
    }

    log.Add(CLog::Error, "Invalid format %s line(%d) token(%d) at CObjectDB::Load",
            path, line_, static_cast<int>(token));
    while (depth >= 0) {
        if (token == Token::End) {
            log.Add(CLog::Error, "Unmatched open parenthesis at CObjectDB::Load");
            break;
        }
        if (token == Token::Open) {
            ++depth;
        } else if (token == Token::Close) {
            --depth;
        }
        token = ReadToken(file);
    }
    return false;
}

bool CObjectConfig::RegisterGoto(const std::vector<RecordToken>& record, CWorldMaps& maps,
                                 const CMainConfig& config, CLog& log)
{
    int language = 0;
    WorldDestination destination;
    int* fields[] = {&language, &destination.map, &destination.x, &destination.y, &destination.z};
    if (record.size() != 5) return false;
    for (std::size_t i = 0; i < 5; ++i) {
        if (record[i].token != Token::Variable || !ReadInteger(record[i].text, *fields[i])) return false;
    }
    const auto name = config.language.find(language);
    if (name == config.language.end()) {
        log.Add(CLog::Error, "Can't find words in LanguageMap. (index:%d)", language);
        maps.RegisterDestination("", destination);
    } else maps.RegisterDestination(name->second, destination);
    return true;
}

bool CObjectConfig::RegisterPortal(const std::vector<RecordToken>& record, CWorldMaps& maps, int country)
{
    WorldPortal portal;
    std::uint32_t countries = 0;
    std::size_t cursor = 0;
    const auto number = [&](std::int32_t& value) {
        return cursor < record.size() && record[cursor].token == Token::Variable &&
            ReadInteger(record[cursor++].text, value);
    };
    while (cursor < record.size()) {
        if (record[cursor++].token != Token::Open || cursor == record.size() ||
            record[cursor].token != Token::Variable) return false;
        const auto property = record[cursor++].text;
        if (_stricmp(property.c_str(), "country") == 0) {
            while (cursor < record.size() && record[cursor].token != Token::Close) {
                std::int32_t bit = 0;
                if (!number(bit) || bit < 0 || bit >= 32) return false;
                countries |= std::uint32_t{1} << bit;
            }
        } else if (_stricmp(property.c_str(), "from") == 0) {
            if (!number(portal.sourceMap) || !number(portal.left) || !number(portal.top) ||
                !number(portal.right) || !number(portal.bottom)) return false;
        } else if (_stricmp(property.c_str(), "to") == 0) {
            if (!number(portal.destination.map) || !number(portal.destination.x) ||
                !number(portal.destination.y) || !number(portal.destination.z)) return false;
        } else return false;
        if (cursor == record.size() || record[cursor++].token != Token::Close) return false;
    }
    if (country >= 0 && country < 32 && (countries & (std::uint32_t{1} << country)))
        maps.RegisterPortal(portal);
    return true;
}

bool CObjectConfig::RegisterGoods(const std::vector<RecordToken>& record, CLog& log)
{
    int index = 0;
    std::vector<GoodsItem> items;
    std::size_t cursor = 0;
    const auto number = [&](int& value) {
        return cursor < record.size() && record[cursor].token == Token::Variable &&
            ReadInteger(record[cursor++].text, value);
    };
    while (cursor < record.size()) {
        if (record[cursor++].token != Token::Open || cursor == record.size() ||
            record[cursor].token != Token::Variable) return false;
        const auto property = record[cursor++].text;
        if (_stricmp(property.c_str(), "index") == 0) {
            if (!number(index)) return false;
        } else if (_stricmp(property.c_str(), "item") == 0) {
            while (cursor < record.size() && record[cursor].token == Token::Open) {
                ++cursor;
                GoodsItem item{};
                if (!number(item.index) || !number(item.prefix) || !number(item.quantity) ||
                    cursor == record.size() || record[cursor++].token != Token::Close) return false;
                items.push_back(item);
            }
        } else return false;
        if (cursor == record.size() || record[cursor++].token != Token::Close) return false;
    }
    if (!goods_.emplace(index, std::move(items)).second) {
        log.Add(CLog::Error, "CGoods::OnLoad() Duplicate Index. (Index:%d)", index);
        return false;
    }
    return true;
}

bool CObjectConfig::RegisterMap(const std::vector<RecordToken>& record, const std::string& directory, CWorldMaps& maps)
{
    int index = 0;
    int kind = 0;
    int x = -1;
    int y = -1;
    std::size_t cursor = 0;
    const auto readNumber = [&](int& value) {
        return cursor < record.size() && record[cursor].token == Token::Variable &&
            ReadInteger(record[cursor++].text, value);
    };
    while (cursor < record.size()) {
        if (record[cursor++].token != Token::Open || cursor == record.size() ||
            record[cursor].token != Token::Variable) {
            return false;
        }
        const auto& property = record[cursor++].text;
        bool complete = false;
        if (_stricmp(property.c_str(), "index") == 0) {
            complete = readNumber(index);
        } else if (_stricmp(property.c_str(), "kind") == 0) {
            complete = readNumber(kind);
        } else if (_stricmp(property.c_str(), "xy") == 0) {
            complete = readNumber(x) && readNumber(y);
        } else if (_stricmp(property.c_str(), "filename") == 0 && cursor < record.size()) {
            const auto value = record[cursor++].token;
            complete = value == Token::Variable || value == Token::String;
        }
        if (!complete || cursor == record.size() || record[cursor++].token != Token::Close) {
            return false;
        }
    }
    return maps.LoadTile(directory, index, kind, x, y);
}

bool CObjectConfig::RegisterItem(const std::vector<RecordToken>& record, CItemDefinitions& itemDefinitions, CLog& log,
                                const CMainConfig& config, bool& propertyFailed)
{
    propertyFailed = true;
    int index = -1;
    bool hasName = false;
    auto itemKind = InventoryItemKind::Unsupported;
    int plural = 0;
    int buy = 0;
    int sell = 0;
    int pay = 0;
    int refreshCooldown = 0;
    int refreshEffect = 0;
    std::uint32_t movementBuffMilliseconds = 0;
    std::uint8_t paidRevivalPercent = 0;
    bool damageBuff51 = false;
    bool monsterDefenseBuff52 = false;
    bool monsterHitBuff56 = false;
    std::uint32_t protectionCharges58 = 0;
    bool healthBuff107 = false;
    std::uint8_t paidEpochBuff = 0;
    std::uint8_t attackBuff = 0;
    std::uint8_t restBuff = 0;
    std::int32_t restBuffMagnitude = 0;
    int restBuffMinimumLevel = 0;
    std::int32_t teleportScrollDestination = -1;
    std::int32_t teleportScrollMode = 0;
    int cocoonRace = 0;
    bool cocoonRaceValid = true;
    std::uint32_t countryMask = 0;
    CItemDefinitions::VitalRefresh refresh{};
    CItemDefinitions::Weapon weapon;
    ArmorDefinition armor;
    OrnamentDefinition ornament;
    ItemProtectionRules protection;
    std::int32_t recipeSubtype=0;
    const std::string* classLimit = nullptr;
    std::vector<std::pair<std::size_t, std::size_t>> specialties;
    bool hasUseLimit = false;
    bool hasUseProperty = false;
    bool generalEtc = false;
    bool hasGeneralGrade = false;
    bool hasWeaponMetadata = false;
    bool hasNonPresentationMetadata = false;
    bool neutralFields = true;
    // Recognize a narrow set of General definitions for ownership only.
    // Their authored operations are not yet safe to execute.
    bool generalLoadOnlyShape = true;
    bool questCommonShape = true;
    std::size_t cursor = 0;
    const auto readNumber = [&](std::size_t position, int& value) {
        return record[position].token == Token::Variable && ReadInteger(record[position].text, value);
    };
    while (cursor < record.size()) {
        if (record[cursor++].token != Token::Open || cursor == record.size() ||
            record[cursor].token != Token::Variable) {
            return false;
        }
        const auto& property = record[cursor++].text;
        const char* generalLoadFields[] = {"index", "name", "class", "image", "desc", "code", "country",
            "use", "plural", "cooltime", "buy", "sell", "effect", "specialty", "pay", "level", "limit"};
        if (std::none_of(std::begin(generalLoadFields), std::end(generalLoadFields),
            [&property](const char* field) { return _stricmp(property.c_str(), field) == 0; }))
            generalLoadOnlyShape = false;
        const char* questFields[] = {"index", "name", "class", "image", "desc", "code", "country", "plural", "buy", "sell", "pay"};
        if (std::none_of(std::begin(questFields), std::end(questFields),
            [&property](const char* field) { return _stricmp(property.c_str(), field) == 0; }))
            questCommonShape = false;
        const auto first = cursor;
        unsigned depth = 1;
        for (; cursor < record.size(); ++cursor) {
            const auto token = record[cursor].token;
            if (token == Token::Open) {
                ++depth;
            } else if (token == Token::Close && --depth == 0) {
                break;
            }
        }
        if (cursor == record.size()) {
            return false;
        }
        const auto count = cursor++ - first;
        if (_stricmp(property.c_str(), "use") == 0 || _stricmp(property.c_str(), "cooltime") == 0 ||
            _stricmp(property.c_str(), "effect") == 0 || _stricmp(property.c_str(), "desc") == 0) {
            if (_stricmp(property.c_str(), "use") == 0) hasUseProperty = true;
            int ignored = 0;
            if (count != 1 || !readNumber(first, ignored)) generalLoadOnlyShape = false;
            else if (_stricmp(property.c_str(), "cooltime") == 0) refreshCooldown = ignored;
            else if (_stricmp(property.c_str(), "effect") == 0) refreshEffect = ignored;
        }
        if (_stricmp(property.c_str(), "index") == 0) {
            if (count != 1 || !readNumber(first, index) || index < 0 ||
                index > (std::numeric_limits<std::uint16_t>::max)()) {
                return false;
            }
        } else if (_stricmp(property.c_str(), "name") == 0) {
            int name = 0;
            if (count != 1 || !readNumber(first, name)) {
                return false;
            }
            const auto entry = config.language.find(name);
            const char* text = "";
            if (entry == config.language.end()) {
                log.Add(CLog::Error, "Can't find words in LanguageMap. (index:%d)", name);
            } else text = entry->second.c_str();
            //41D6D0 validates the referenced bytes, not the ID or whole language file.
            const auto length = std::strlen(text);
            if (!length || length > 30) {
                log.Add(CLog::Error, "CInitItem::Set() Invalid Name. (Name:%s)", text);
                return false;
            }
            hasName = true;
        } else if (_stricmp(property.c_str(), "class") == 0) {
            itemKind = InventoryItemKind::Unsupported;
            if (count == 2 && record[first].token == Token::Variable && record[first + 1].token == Token::Variable) {
                const auto* itemClass = record[first].text.c_str();
                const auto* subtype = record[first + 1].text.c_str();
                recipeSubtype=LookupItemSymbol(record[first+1].text);
                const bool isEtc = _stricmp(subtype, "etc") == 0;
                generalEtc = _stricmp(itemClass, "general") == 0 && isEtc;
                if (_stricmp(itemClass, "general") == 0 &&
                    (isEtc || _stricmp(subtype, "refresh") == 0 || _stricmp(subtype, "repair") == 0 || _stricmp(subtype, "charm") == 0)) {
                    itemKind = InventoryItemKind::General;
                } else if (_stricmp(itemClass, "quest") == 0 && _stricmp(subtype, "common") == 0) {
                    itemKind = InventoryItemKind::QuestCommon;
                } else if (_stricmp(itemClass, "money") == 0) {
                    itemKind = InventoryItemKind::Currency;
                } else if (_stricmp(itemClass, "transform") == 0 && _stricmp(subtype, "cocoon") == 0) {
                    itemKind = InventoryItemKind::Cocoon;
                } else if (_stricmp(itemClass, "weapon") == 0 &&
                           (_stricmp(subtype, "sword") == 0 || _stricmp(subtype, "sword2h") == 0 || _stricmp(subtype, "wand") == 0 || _stricmp(subtype, "bow") == 0)) {
                    itemKind = InventoryItemKind::Weapon;
                    weapon.subtype = _stricmp(subtype, "sword2h") == 0 ? WeaponSubtype::Sword2h :
                        (_stricmp(subtype, "wand") == 0 ? WeaponSubtype::Wand :
                         (_stricmp(subtype, "bow") == 0 ? WeaponSubtype::Bow : WeaponSubtype::Sword));
                } else if (_stricmp(itemClass, "defense") == 0) {
                    const char* bodyKeys[] = {"shield", "helmet", "upperarmor", "lowerarmor", "gauntlet", "boots"};
                    for (std::size_t slot = 0; slot < 6; ++slot) {
                        if (_stricmp(subtype, bodyKeys[slot]) == 0) {
                            itemKind = InventoryItemKind::Armor;
                            armor.slot = static_cast<ArmorSlot>(slot + 1);
                            break;
                        }
                    }
                } else if (LookupItemSymbol(itemClass) == 2) {
                    const auto mappedSubtype = LookupItemSymbol(subtype);
                    OrnamentSlot slot;
                    const auto candidate = static_cast<OrnamentSubtype>(mappedSubtype);
                    if (TryOrnamentSlot(candidate, slot)) {
                        itemKind = InventoryItemKind::Ornament;
                        ornament.subtype = candidate;
                    }
                }
            }
        } else if (_stricmp(property.c_str(), "buy") == 0 || _stricmp(property.c_str(), "sell") == 0) {
            if (count != 1 || !readNumber(first, _stricmp(property.c_str(), "buy") == 0 ? buy : sell)) {
                return false;
            }
        } else if (_stricmp(property.c_str(), "level") == 0 || _stricmp(property.c_str(), "maxprotect") == 0) {
            if (_stricmp(property.c_str(), "level") == 0) hasGeneralGrade = true;
            auto& value = _stricmp(property.c_str(), "level") == 0 ? protection.grade : protection.maximumApplications;
            if (count != 1 || !readNumber(first, value)) return false;
        } else if (_stricmp(property.c_str(), "pay") == 0) {
            if (count != 1 || !readNumber(first, pay)) return false;
            // Positive/negative paid constructors stay unsupported; retain the raw veto field.
            if (pay) neutralFields = false;
        } else if (_stricmp(property.c_str(), "plural") == 0) {
            if (count != 1 || !readNumber(first, plural)) {
                return false;
            }
        } else if (_stricmp(property.c_str(), "country") == 0) {
            for (auto position = first; position < first + count; ++position) {
                int country = 0;
                if (!readNumber(position, country) || country < 0 || country >= 32) {
                    return false;
                }
                countryMask |= std::uint32_t{1} << country;
            }
        } else if (_stricmp(property.c_str(), "specialty") == 0) {
            specialties.emplace_back(first, first + count);
        } else if (_stricmp(property.c_str(), "race") == 0) {
            cocoonRaceValid = cocoonRaceValid && count == 1 && readNumber(first, cocoonRace);
            neutralFields = false;
        } else if (_stricmp(property.c_str(), "limit") == 0) {
            if (count != 2 || record[first].token != Token::Variable || !readNumber(first + 1, refresh.minimumLevel)) {
                neutralFields = false;
                generalLoadOnlyShape = false;
            } else {
                classLimit = &record[first].text;
                if (_stricmp(classLimit->c_str(), "all") != 0 || refresh.minimumLevel < 0) generalLoadOnlyShape = false;
            }
            hasUseLimit = true;
        } else if (_stricmp(property.c_str(), "endurance") == 0) {
            if (count != 1 || !readNumber(first, weapon.maximumEndurance)) neutralFields = false;
            armor.maximumEndurance = weapon.maximumEndurance;
            hasWeaponMetadata = true;
            hasNonPresentationMetadata = true;
        } else if (_stricmp(property.c_str(), "range") == 0) {
            if (count != 1 || !readNumber(first, weapon.range)) {
                neutralFields = false;
            }
            hasWeaponMetadata = true;
            hasNonPresentationMetadata = true;
        } else if (std::any_of(std::begin(weaponMetadataProperties), std::end(weaponMetadataProperties),
                              [&property](const char* field) { return _stricmp(property.c_str(), field) == 0; })) {
            hasWeaponMetadata = true;
            if (_stricmp(property.c_str(), "image") != 0 && _stricmp(property.c_str(), "code") != 0)
                hasNonPresentationMetadata = true;
        } else {
            neutralFields = false;
        }
    }
    if (index < 0) {
        return false;
    }
    const auto itemIndex = static_cast<std::uint16_t>(index);
    bool duplicateEquipmentModifier = false;
    const auto readEquipmentModifier = [&](const FlatModifierConstructor& constructor, std::size_t& position,
                                           std::size_t end, ItemModifierMap& modifiers) {
        int value = 0;
        if (position == end || !readNumber(position++, value)) return false;
        auto modifier = MakeFlatModifier(constructor, value, 0);
        if (position != end && record[position].token != Token::Close &&
            !readNumber(position++, modifier.absoluteSelector)) return false;
        if (position == end || record[position++].token != Token::Close) return false;
        if (!modifiers.emplace(constructor.symbol, modifier).second) {
            log.Add(CLog::Error, "CInitItem::Set() Duplicate Specialty. (Symbol:%d)",
                    static_cast<int>(constructor.symbol));
            duplicateEquipmentModifier = true;
            return false;
        }
        return true;
    };
    bool registered;
    if (itemKind == InventoryItemKind::QuestCommon) {
        // Class4 shares the general wire initializer, including country2 pay version.
        // Other quest subtypes and authored active specialties remain outside this slice.
        const auto kind = hasName && questCommonShape && specialties.empty()
            ? itemKind : InventoryItemKind::Unsupported;
        registered = itemDefinitions.Register(itemIndex, kind, countryMask, plural != 0, {}, buy, sell, pay);
    } else if (itemKind == InventoryItemKind::Cocoon) {
        if (hasName && !pay && !plural && cocoonRaceValid && IsCocoonSpecies(cocoonRace)) {
            registered = itemDefinitions.RegisterCocoon(itemIndex, countryMask,
                static_cast<std::uint8_t>(cocoonRace), buy, sell);
        } else {
            registered = itemDefinitions.Register(itemIndex, InventoryItemKind::Unsupported, countryMask,
                false, {}, buy, sell, pay);
        }
    } else if (itemKind == InventoryItemKind::Ornament) {
        ornament.minimumLevel = refresh.minimumLevel;
        if (classLimit) ornament.classLimit = LookupItemSymbol(*classLimit);
        ItemModifierMap modifiers;
        bool supportedModifiers = true;
        for (const auto& span : specialties) {
            auto position = span.first;
            while (position < span.second) {
                if (record[position++].token != Token::Open || position == span.second ||
                    record[position].token != Token::Variable) return false;
                const auto* constructor = FindFlatModifier(record[position++].text.c_str(),false);
                const auto arguments = position;
                while (position < span.second && record[position].token == Token::Variable) ++position;
                if (position == span.second || record[position++].token != Token::Close) return false;
                const auto argumentCount = position - arguments - 1;
                if (!constructor) {
                    // Other specialty virtuals still require their actual consumers.
                    supportedModifiers = false;
                    continue;
                }
                int first = 0, second = 0;
                if (argumentCount < constructor->operands || !readNumber(arguments,first) ||
                    (constructor->operands == 2 && !readNumber(arguments+1,second))) return false;
                auto modifier = MakeFlatModifier(*constructor,first,second);
                if (argumentCount > constructor->operands &&
                    !readNumber(arguments+constructor->operands,modifier.absoluteSelector)) return false;
                if (!modifiers.emplace(constructor->symbol,modifier).second) {
                    log.Add(CLog::Error,"CInitItem::Set() Duplicate Specialty. (Symbol:%d)",
                        static_cast<int>(constructor->symbol));
                    return false;
                }
            }
        }
        // The common metadata setter records image, wear and endurance for
        // ornaments as well. Class 2 retains the common inventory row.
        const bool supported = hasName && neutralFields && plural == 0 && supportedModifiers;
        registered = supported ? itemDefinitions.RegisterOrnament(itemIndex, countryMask, ornament, buy, sell, protection, modifiers)
            : itemDefinitions.Register(itemIndex, InventoryItemKind::Unsupported, countryMask, false, {}, 0, 0, pay);
    } else if (itemKind == InventoryItemKind::Armor) {
        //41DCC0 finalizes defense using base grade, before any item-prefix adjustment.
        if (protection.grade >= item_protection::minimumGrade) {
            protection.maximumApplications = item_protection::defenseMaximumApplications;
        }
        armor.minimumLevel = refresh.minimumLevel;
        if (classLimit) {
            const auto match = std::find_if(std::begin(weaponWearerClassKeys), std::end(weaponWearerClassKeys),
                [classLimit](const char* key) { return _stricmp(classLimit->c_str(), key) == 0; });
            if (match != std::end(weaponWearerClassKeys)) {
                armor.classLimit = static_cast<int>(match - std::begin(weaponWearerClassKeys));
            }
        }
        const auto readArmorSpecialty = [&](const std::pair<std::size_t, std::size_t>& span) {
            auto position = span.first;
            while (position < span.second) {
                if (span.second - position < 4 || record[position++].token != Token::Open ||
                    record[position].token != Token::Variable) {
                    return false;
                }
                const auto* effect = record[position++].text.c_str();
                int* value = nullptr;
                bool* present = nullptr;
                if (_stricmp(effect, "dodge") == 0) {
                    value = &armor.dodge; present = &armor.hasDodge;
                } else if (_stricmp(effect, "defense") == 0) {
                    value = &armor.defense; present = &armor.hasDefense;
                } else if (_stricmp(effect, "absorb") == 0) {
                    value = &armor.absorption; present = &armor.hasAbsorption;
                } else {
                    const auto* constructor = FindFlatModifier(effect, false);
                    if (!constructor) return false;
                    auto* modifiers = constructor->symbol < ItemModifierSymbol::Hit ? &armor.attributeModifiers :
                        constructor->symbol >= ItemModifierSymbol::FireResistance ? &armor.resistanceModifiers : nullptr;
                    if (!modifiers || !readEquipmentModifier(*constructor, position, span.second, *modifiers)) return false;
                    continue;
                }
                if (*present || !readNumber(position++, *value)) {
                    return false;
                }
                *present = true;
                // The optional trailing mode defaults to flat (one); percentage mode stays unsupported.
                if (position < span.second && record[position].token != Token::Close) {
                    int mode = 0;
                    if (!readNumber(position++, mode) || mode != 1) {
                        return false;
                    }
                }
                if (position == span.second || record[position++].token != Token::Close) {
                    return false;
                }
            }
            return true;
        };
        const bool supported = hasName && neutralFields && plural == 0 &&
            std::all_of(specialties.begin(), specialties.end(), readArmorSpecialty);
        if (duplicateEquipmentModifier) return false;
        registered = supported ? itemDefinitions.RegisterArmor(itemIndex, countryMask, armor, buy, sell, protection)
            : itemDefinitions.Register(itemIndex, InventoryItemKind::Unsupported, countryMask, false, {}, 0, 0, pay);
    } else if (itemKind == InventoryItemKind::Weapon) {
        weapon.minimumLevel = refresh.minimumLevel;
        if (classLimit) {
            const auto begin = std::begin(weaponWearerClassKeys);
            const auto end = std::end(weaponWearerClassKeys);
            const auto match = std::find_if(begin, end, [classLimit](const char* key) {
                return _stricmp(classLimit->c_str(), key) == 0;
            });
            if (match != end) {
                weapon.classLimit = static_cast<int>(match - begin);
            }
        }
        const auto readSpecialty = [&](const std::pair<std::size_t, std::size_t>& span) {
            auto position = span.first;
            const auto end = span.second;
            while (position < end) {
                if (end - position < 4 || record[position++].token != Token::Open ||
                    record[position].token != Token::Variable) {
                    return false;
                }
                const char* effect = record[position++].text.c_str();
                if (_stricmp(effect, "hit") == 0) {
                    if (weapon.hasHit || !readNumber(position++, weapon.hit)) {
                        return false;
                    }
                    weapon.hasHit = true;
                } else if (_stricmp(effect, "attack") == 0) {
                    if (end - position < 3 || weapon.hasAttack || !readNumber(position++, weapon.minimumAttack) ||
                        !readNumber(position++, weapon.maximumAttack)) {
                        return false;
                    }
                    weapon.hasAttack = true;
                } else if (_stricmp(effect, "magic") == 0) {
                    if (end - position < 3 || weapon.hasMagic || !readNumber(position++, weapon.minimumMagic) ||
                        !readNumber(position++, weapon.maximumMagic)) {
                        return false;
                    }
                    weapon.hasMagic = true;
                } else if (_stricmp(effect, "aspeed") == 0) {
                    if (weapon.hasAttackSpeed || !readNumber(position++, weapon.attackSpeed)) {
                        return false;
                    }
                    weapon.hasAttackSpeed = true;
                } else {
                    const auto* constructor = FindFlatModifier(effect, false);
                    if (!constructor || constructor->symbol >= ItemModifierSymbol::Hit ||
                        !readEquipmentModifier(*constructor, position, end, weapon.attributeModifiers)) return false;
                    continue;
                }
                if (record[position++].token != Token::Close) {
                    return false;
                }
            }
            return true;
        };
        const bool supported = hasName && neutralFields && plural == 0 &&
            std::all_of(specialties.begin(), specialties.end(), readSpecialty);
        if (duplicateEquipmentModifier) return false;
        registered = supported
            ? itemDefinitions.RegisterWeapon(itemIndex, countryMask, weapon, protection)
            : itemDefinitions.Register(itemIndex, InventoryItemKind::Unsupported, countryMask, false, {}, 0, 0, pay);
    } else {
        ItemTargetOperation targetOperation = ItemTargetOperation::None;
        protocol::main_to_db::itemCharming::Property charmProperty{};
        ItemPrefixChangeRules prefixChange;
        const auto readTargetSpecialties = [&] {
            std::map<unsigned, ItemTargetOperation> actions;
            for (const auto& span : specialties) {
                auto position = span.first;
                while (position < span.second) {
                    if (record[position++].token != Token::Open || position == span.second ||
                        record[position].token != Token::Variable) return false;
                    const auto& name = record[position++].text;
                    const auto arguments = position;
                    while (position < span.second && record[position].token == Token::Variable) ++position;
                    if (position == span.second || record[position].token != Token::Close) return false;
                    const auto argumentCount = position++ - arguments;
                    unsigned token = 0;
                    auto action = ItemTargetOperation::Unsupported;
                    if (_stricmp(name.c_str(), "repair") == 0) {
                        token = item_specialty_token::repair;
                        action = ItemTargetOperation::Repair; //41DD00 ignores the authored arguments.
                    } else if (_stricmp(name.c_str(), "hp") == 0) {
                        int amount = 0, mode = 0;
                        if (argumentCount != 2 || !readNumber(arguments, amount) || amount ||
                            !readNumber(arguments + 1, mode) || mode != 1) return false;
                        token = item_specialty_token::hp;
                        action = ItemTargetOperation::None; // Its target-item virtual+C is41EB10.
                    } else if (_stricmp(name.c_str(), "protect") == 0) {
                        token = item_specialty_token::protect;
                        action = ItemTargetOperation::Protect; //41DD00 ignores the authored arguments.
                    } else if (_stricmp(name.c_str(), "charming") == 0) {
                        token = item_specialty_token::charming;
                        if (!argumentCount) return false;
                        charmProperty = static_cast<protocol::main_to_db::itemCharming::Property>(
                            LookupItemSymbol(record[arguments].text));
                        action = ItemTargetOperation::Charm;
                    } else if (_stricmp(name.c_str(), "changeprefix") == 0) {
                        token = item_specialty_token::changePrefix;
                        if (argumentCount < 5) return false;
                        prefixChange.selector = LookupItemSymbol(record[arguments].text);
                        for (unsigned n=0;n<2;++n) {
                            if (!readNumber(arguments+1+n*2,prefixChange.choices[n].threshold) ||
                                !readNumber(arguments+2+n*2,prefixChange.choices[n].prefixId)) return false;
                        }
                        action = ItemTargetOperation::ChangePrefix;
                    } else return false;
                    if (!actions.emplace(token, action).second) return false;
                }
            }
            if (actions.empty()) return false;
            targetOperation = actions.begin()->second;
            return targetOperation != ItemTargetOperation::Unsupported;
        };
        bool supportedUse = !hasUseLimit;
        if (!specialties.empty()) {
            const auto first = specialties.front().first;
            const auto count = specialties.front().second - first;
            supportedUse = itemKind == InventoryItemKind::General && specialties.size() == 1 &&
                count == 5 && record[first].token == Token::Open && record[first + 1].token == Token::Variable &&
                _stricmp(record[first + 1].text.c_str(), "refresh") == 0 && record[first + 2].token == Token::Variable &&
                readNumber(first + 3, refresh.amount) && refresh.amount > 0 && record[first + 4].token == Token::Close;
            if (supportedUse && _stricmp(record[first + 2].text.c_str(), "mp") == 0) {
                refresh.target = CItemDefinitions::RefreshTarget::Mp;
            } else if (supportedUse && _stricmp(record[first + 2].text.c_str(), "hp") != 0) {
                supportedUse = false;
            }
            if (!supportedUse && itemKind == InventoryItemKind::General) supportedUse = readTargetSpecialties();
        }
        const bool metadataSupported = !hasWeaponMetadata ||
            (itemKind == InventoryItemKind::Currency && !hasNonPresentationMetadata);
        auto kind = hasName && neutralFields && supportedUse && metadataSupported
            ? itemKind : InventoryItemKind::Unsupported;
        // D7 425D00 case3 constructs the General family regardless of pay;
        // 4268E0 retains the Country2 paid version and 42D6E0 handles plural
        // quantity changes. Admit only the two supplied announcement tokens
        // with their verified shape; other paid General definitions stay held.
        if (kind == InventoryItemKind::Unsupported && itemKind == InventoryItemKind::General && generalEtc &&
            (index == 513 || index == 515) && countryMask == (std::uint32_t{1} << 2) && hasName &&
            generalLoadOnlyShape && !hasUseProperty && !hasUseLimit && !hasGeneralGrade &&
            specialties.empty() && plural == 1 && pay == 1 &&
            refreshCooldown == 0 && refreshEffect == 17 && buy == 0 && sell == 0) {
            kind = InventoryItemKind::General;
        }
        // The Auth reward producer can select these paid General items. Retain
        // a passive authored definition without enabling unrelated paid mutations.
        if (kind == InventoryItemKind::Unsupported && itemKind == InventoryItemKind::General && generalEtc &&
            (index == 362 || index == 469 || index == 473 || index == 759) &&
            countryMask == (std::uint32_t{1} << 2) && hasName && generalLoadOnlyShape &&
            !hasUseProperty && !hasUseLimit && !hasGeneralGrade && specialties.empty() && plural == 1 && pay == 1 &&
            refreshCooldown == 0 && refreshEffect == 0 && buy == 0 && sell == 0) {
            kind = InventoryItemKind::CarriedGeneral;
        }
        if (kind == InventoryItemKind::Unsupported && itemKind == InventoryItemKind::General &&
            hasName && generalLoadOnlyShape && specialties.size() == 1) {
            const auto first = specialties.front().first;
            const auto count = specialties.front().second - first;
            if (count >= 4 && record[first].token == Token::Open &&
                record[first + 1].token == Token::Variable && record[first + count - 1].token == Token::Close) {
                const auto& operation = record[first + 1].text;
                const bool buff = _stricmp(operation.c_str(), "buff") == 0 && count == 6;
                const bool teleport = _stricmp(operation.c_str(), "teleport") == 0 && count == 5;
                const bool repair = _stricmp(operation.c_str(), "repair") == 0 && count == 5;
                const bool charm = _stricmp(operation.c_str(), "charming") == 0 && count == 4 &&
                    record[first + 2].token == Token::Variable &&
                    (_stricmp(record[first + 2].text.c_str(), "xattack") == 0 ||
                     _stricmp(record[first + 2].text.c_str(), "xmagic") == 0 ||
                     _stricmp(record[first + 2].text.c_str(), "xhit") == 0 ||
                     _stricmp(record[first + 2].text.c_str(), "xdefense") == 0 ||
                     _stricmp(record[first + 2].text.c_str(), "xdodge") == 0);
                const bool revival = _stricmp(operation.c_str(), "revival") == 0 && count == 4;
                const bool refreshShape = _stricmp(operation.c_str(), "refresh") == 0 && count == 5 &&
                    record[first + 2].token == Token::Variable &&
                    (_stricmp(record[first + 2].text.c_str(), "hp") == 0 || _stricmp(record[first + 2].text.c_str(), "mp") == 0);
                const bool prefix = _stricmp(operation.c_str(), "changeprefix") == 0 && count == 8 &&
                    record[first + 2].token == Token::Variable &&
                    (_stricmp(record[first + 2].text.c_str(), "weapon") == 0 ||
                     _stricmp(record[first + 2].text.c_str(), "defense") == 0 ||
                     _stricmp(record[first + 2].text.c_str(), "ornament") == 0);
                const std::size_t arguments = first + ((refreshShape || prefix || charm) ? 3 : 2);
                bool valid = buff || teleport || revival || refreshShape || prefix || repair || charm;
                for (auto position = arguments; valid && position + 1 < first + count; ++position) {
                    int value = 0;
                    valid = readNumber(position, value);
                }
                if (valid) {
                    if (buff && !hasUseLimit && !hasGeneralGrade && pay == 1 && plural == 1 && refreshCooldown == 2000) {
                        int type = 0, duration = 0, magnitude = 0;
                        readNumber(first + 2, type); readNumber(first + 3, duration); readNumber(first + 4, magnitude);
                        if (duration == 86400 && magnitude == 0 &&
                            ((type == 30 && refreshEffect == 19) || (type == 31 && refreshEffect == 20) ||
                             (type == 32 && refreshEffect == 18)))
                            paidEpochBuff = static_cast<std::uint8_t>(type);
                    }
                    if (buff && !hasUseLimit && !hasGeneralGrade && pay == 0 && refreshCooldown == 1300 && refreshEffect == 1) {
                        int type = 0, duration = 0, magnitude = 0;
                        readNumber(first + 2, type); readNumber(first + 3, duration); readNumber(first + 4, magnitude);
                        healthBuff107 = type == 107 && duration == 1800 && magnitude == 5;
                    }
                    if (buff && !hasUseLimit && !hasGeneralGrade && pay == 0 && refreshCooldown == 1300 && refreshEffect == 5) {
                        int type = 0, duration = 0, magnitude = 0;
                        readNumber(first + 2, type); readNumber(first + 3, duration); readNumber(first + 4, magnitude);
                        damageBuff51 = type == 51 && duration == 3600 && magnitude == 7;
                    }
                    if (buff && !hasUseLimit && !hasGeneralGrade && pay == 0 && refreshCooldown == 1300 && refreshEffect == 6) {
                        int type = 0, duration = 0, magnitude = 0;
                        readNumber(first + 2, type); readNumber(first + 3, duration); readNumber(first + 4, magnitude);
                        monsterDefenseBuff52 = type == 52 && duration == 3600 && magnitude == 7;
                    }
                    if (buff && !hasUseLimit && !hasGeneralGrade && pay == 0 && refreshCooldown == 1300 && refreshEffect == 8) {
                        int type = 0, duration = 0, magnitude = 0;
                        readNumber(first + 2, type); readNumber(first + 3, duration); readNumber(first + 4, magnitude);
                        monsterHitBuff56 = type == 56 && duration == 3600 && magnitude == 5;
                    }
                    if (buff && !hasUseLimit && !hasGeneralGrade && pay == 1 && plural == 1 &&
                        (refreshCooldown == 1000 || refreshCooldown == 1300) && refreshEffect == 10) {
                        int type = 0, charges = 0, magnitude = 0;
                        readNumber(first + 2, type); readNumber(first + 3, charges); readNumber(first + 4, magnitude);
                        if (type == 58 && magnitude == 0 && (charges == 100 || charges == 300 || charges == 500))
                            protectionCharges58 = static_cast<std::uint32_t>(charges);
                    }
                    if (revival && !hasUseLimit && !hasGeneralGrade && pay == 1 &&
                        refreshCooldown == 2000 && refreshEffect == 4) {
                        int percentage = 0;
                        readNumber(first + 2, percentage);
                        if (percentage == 80 || percentage == 100)
                            paidRevivalPercent = static_cast<std::uint8_t>(percentage);
                    }
                    if (buff && pay == 0 && refreshCooldown >= 0 && refreshEffect == 0) {
                        int type = 0, duration = 0, magnitude = 0;
                        readNumber(first + 2, type); readNumber(first + 3, duration); readNumber(first + 4, magnitude);
                        if (!hasUseLimit && !hasGeneralGrade && type == 12 && (duration == 1800 || duration == 3600) && magnitude == 45)
                            movementBuffMilliseconds=static_cast<std::uint32_t>(duration)*1000u;
                        if (!hasUseLimit && !hasGeneralGrade && (type == 5 || type == 6) && duration == 3600 && magnitude == 10)
                            attackBuff = static_cast<std::uint8_t>(type);
                        if ((type == 18 || type == 19) && duration == 30 && magnitude > 0 &&
                            hasUseLimit && classLimit && _stricmp(classLimit->c_str(), "all") == 0) {
                            restBuff=static_cast<std::uint8_t>(type);
                            restBuffMagnitude=magnitude;
                            restBuffMinimumLevel=refresh.minimumLevel;
                        }
                    }
                    if (teleport && !hasUseLimit && !hasGeneralGrade && pay == 0 && refreshCooldown >= 0 && refreshEffect == 0) {
                        int mode = 0, destination = -1;
                        readNumber(first + 2, mode); readNumber(first + 3, destination);
                        if ((mode == 0 || mode == 1) && item_teleport::Find(destination)) {
                            teleportScrollDestination = destination;
                            teleportScrollMode = mode;
                        }
                    }
                    kind = InventoryItemKind::CarriedGeneral;
                    if (refreshShape && !hasUseLimit && !hasGeneralGrade && pay == 0 && refreshCooldown >= 0 && refreshEffect >= 0 && refreshEffect <= 255) {
                        readNumber(first + 3, refresh.amount);
                        refresh.target = _stricmp(record[first + 2].text.c_str(), "mp") == 0
                            ? CItemDefinitions::RefreshTarget::Mp : CItemDefinitions::RefreshTarget::Hp;
                        if (refresh.amount > 0) kind = InventoryItemKind::General;
                    } else {
                        refresh = {0, 0, CItemDefinitions::RefreshTarget::Hp};
                    }
                    targetOperation = ItemTargetOperation::None;
                    // 41EF60 selects the first specialty's target virtual;
                    // these pay-zero weapon/defense/ornament shapes are already owned
                    // by the recovered C2S57 prefix-change flow.
                    if (prefix && !hasUseLimit && !hasGeneralGrade && pay == 0 && refreshCooldown == 0 && refreshEffect == 0 &&
                        readTargetSpecialties() && targetOperation == ItemTargetOperation::ChangePrefix) {
                        kind = InventoryItemKind::General;
                    }
                    if (repair && !hasUseLimit && !hasGeneralGrade && pay == 0 && refreshCooldown == 0 && refreshEffect == 0 &&
                        readTargetSpecialties() && targetOperation == ItemTargetOperation::Repair) {
                        kind = InventoryItemKind::General;
                    }
                    if (charm && !hasUseLimit && !hasGeneralGrade && pay == 0 && refreshCooldown == 0 && refreshEffect == 0 &&
                        readTargetSpecialties() && targetOperation == ItemTargetOperation::Charm) {
                        kind = InventoryItemKind::General;
                    }
                }
            }
        }
        registered = itemDefinitions.Register(itemIndex, kind, countryMask, plural != 0, refresh, buy, sell, pay, targetOperation, protection, charmProperty, prefixChange);
    }
    propertyFailed = false; // Set/finalize completed; insertion failures have their own diagnostic.
    if (!registered) {
        log.Add(CLog::Error, "CItem::InsertInitItem() Duplicate InitItem. (Code:%d)", index);
        return false;
    }
    itemDefinitions.SetEnforceMixDefinition(itemIndex,
        {protection.grade,recipeSubtype,classLimit ? LookupItemSymbol(*classLimit) : -1});
    itemDefinitions.SetRefreshTiming(itemIndex, static_cast<std::uint32_t>(refreshCooldown),
        static_cast<std::uint8_t>(refreshEffect));
    itemDefinitions.SetMovementBuff12(itemIndex, movementBuffMilliseconds);
    itemDefinitions.SetPaidRevivalPercent(itemIndex, paidRevivalPercent);
    itemDefinitions.SetDamageBuff51(itemIndex, damageBuff51);
    itemDefinitions.SetMonsterDefenseBuff52(itemIndex, monsterDefenseBuff52);
    itemDefinitions.SetMonsterHitBuff56(itemIndex, monsterHitBuff56);
    itemDefinitions.SetProtectionCharges58(itemIndex, protectionCharges58);
    itemDefinitions.SetHealthBuff107(itemIndex, healthBuff107);
    itemDefinitions.SetPaidEpochBuff(itemIndex, paidEpochBuff);
    itemDefinitions.SetAttackBuff(itemIndex, attackBuff);
    if (restBuff) itemDefinitions.SetRestBuff(itemIndex,restBuff,restBuffMagnitude,restBuffMinimumLevel);
    itemDefinitions.SetTeleportScrollDestination(itemIndex, teleportScrollDestination, teleportScrollMode);
    return true;
}

bool CObjectConfig::RegisterPrefix(const std::vector<RecordToken>& record, CItemDefinitions& itemDefinitions, CLog& log,
                                    bool& propertyFailed)
{
    propertyFailed = true;
    std::int32_t index = 0;
    CItemDefinitions::Prefix prefix;
    std::size_t cursor = 0;
    while (cursor < record.size()) {
        const char* property = nullptr;
        std::size_t end = 0;
        if (!ReadNestedProperty(record, cursor, property, end)) {
            return false;
        }
        const auto value = ReadRecordInteger(record, cursor, end);
        if (_stricmp(property, "index") == 0) {
            index = value;
        } else if (_stricmp(property, "sell") == 0) {
            prefix.sell = value;
        } else if (_stricmp(property, "level") == 0) {
            prefix.level = value;
        } else {
            const auto* constructor = FindFlatModifier(property,true);
            if (!constructor || end-cursor < constructor->operands) return false;
            int first = 0, second = 0;
            if (record[cursor].token != Token::Variable || !ReadInteger(record[cursor].text,first) ||
                (constructor->operands == 2 && (record[cursor+1].token != Token::Variable ||
                    !ReadInteger(record[cursor+1].text,second)))) return false;
            const auto modifier = MakeFlatModifier(*constructor,first,second);
            if (!prefix.modifiers.emplace(constructor->symbol,modifier).second) {
                log.Add(CLog::Error,"CPrefix::Set() Duplicate Specialty. (Symbol:%d)",
                    static_cast<int>(constructor->symbol));
                return false;
            }
            std::string name = property;
            for (auto& character : name) {
                if (character >= 'A' && character <= 'Z') {
                    character += 'a' - 'A';
                }
            }
            // Retain consumed operands for existing gear support gates. The prefix
            // factory ignores trailing values; they never select percent mode.
            std::vector<std::int32_t> values{first};
            if (constructor->operands == 2) values.push_back(second);
            if (!prefix.attributes.emplace(std::move(name), std::move(values)).second) {
                return false;
            }
        }
        cursor = end + 1;
    }
    propertyFailed = false; // Setter completed; registry insertion has its own diagnostic.
    if (!itemDefinitions.RegisterPrefix(index, prefix)) {
        log.Add(CLog::Error, "CItem::InsertPrefix() Duplicate Prefix. (Index:%d)", index);
        return false;
    }
    return true;
}

bool CObjectConfig::RegisterSkill(const std::vector<RecordToken>& record, CSkillDefinitions& skillDefinitions, CLog& log)
{
    int characterClass = 0;
    int index = 0;
    CSkillDefinitions::Definition definition;
    std::size_t cursor = 0;
    const auto readNumber = [&](int& value) {
        if (cursor < record.size() && record[cursor].token == Token::Close) {
            value = 0;
            return true;
        }
        return cursor < record.size() && record[cursor].token == Token::Variable &&
            ReadInteger(record[cursor++].text, value);
    };
    while (cursor < record.size()) {
        if (record[cursor++].token != Token::Open || cursor == record.size() ||
            record[cursor].token != Token::Variable) {
            return false;
        }
        const char* property = record[cursor++].text.c_str();
        bool complete = false;
        if (_stricmp(property, "class") == 0) {
            complete = readNumber(characterClass);
        } else if (_stricmp(property, "index") == 0) {
            complete = readNumber(index);
        } else if (_stricmp(property, "limit") == 0) {
            int specialtyBit = 0;
            complete = readNumber(definition.minimumLevel) && readNumber(specialtyBit) &&
                readNumber(definition.prerequisiteIndex) && readNumber(definition.prerequisiteRank);
            definition.specialtyMask = std::uint32_t{1} << (static_cast<unsigned>(specialtyBit) & 31u);
        } else if (_stricmp(property, "maxlevel") == 0) {
            complete = readNumber(definition.maximumRank);
        } else if (_stricmp(property, "mp") == 0) {
            complete = readNumber(definition.mpCost);
        } else if (_stricmp(property, "redistribute") == 0) {
            complete = readNumber(definition.redistribute);
        } else if (_stricmp(property, "delay") == 0) {
            complete = readNumber(definition.delay[0]) && readNumber(definition.delay[1]) &&
                readNumber(definition.delay[2]);
        } else if (_stricmp(property, "value2") == 0) {
            int value = 0;
            complete = readNumber(value);
            definition.packedValue2 = static_cast<std::uint32_t>(value);
            while (complete && cursor < record.size() && record[cursor].token != Token::Close) {
                complete = readNumber(value);
                if (complete) definition.packedValue2 = (definition.packedValue2 << 8) | (static_cast<std::uint32_t>(value) & 0xffu);
            }
        } else if (_stricmp(property, "rage") == 0) {
            complete = readNumber(definition.rageCost);
        } else if (_stricmp(property, "value1") == 0) {
            complete = readNumber(definition.transformationSpecies);
        } else if (_stricmp(property, "lasttime") == 0) {
            complete = readNumber(definition.lastTime);
        }
        if (!complete || cursor == record.size() || record[cursor++].token != Token::Close) {
            return false;
        }
    }

    const auto registration = skillDefinitions.Register(characterClass, index, definition);
    if (registration == CSkillDefinitions::Registration::InvalidClass) {
        log.Add(CLog::Error, "CInitSkill::OnLoad() Invalid Skill Class (%d)", characterClass);
    } else if (registration == CSkillDefinitions::Registration::InvalidMonsterIndex) {
        log.Add(CLog::Error, "CInitSkill::OnLoad() Invalid Monster Skill Index (%d)", index);
    }
    return registration == CSkillDefinitions::Registration::Accepted;
}

bool CObjectConfig::ReadNestedProperty(const std::vector<RecordToken>& record, std::size_t& cursor,
                                       const char*& property, std::size_t& end)
{
    if (record[cursor++].token != Token::Open || cursor == record.size() ||
        record[cursor].token != Token::Variable) {
        return false;
    }
    property = record[cursor++].text.c_str();
    unsigned depth = 0;
    for (end = cursor; end < record.size(); ++end) {
        if (record[end].token == Token::Open) {
            ++depth;
        } else if (record[end].token == Token::Close) {
            if (!depth) {
                return true;
            }
            --depth;
        }
    }
    return false;
}

int CObjectConfig::ReadRecordInteger(const std::vector<RecordToken>& record, std::size_t position, std::size_t end)
{
    if (position >= end || (record[position].token != Token::Variable && record[position].token != Token::String)) {
        return 0;
    }
    return static_cast<int>(std::strtol(record[position].text.c_str(), nullptr, 0));
}

bool CObjectConfig::RegisterMonster(const std::vector<RecordToken>& record, CMonsterDefinitions& monsters,
                                     const CMainConfig& config, CLog& log)
{
    CMonsterDefinitions::Definition definition;
    constexpr auto countOffset = CMonsterDefinitions::dropGroupSlots - 1;
    std::array<int, 2 * countOffset + 1> dropFields{};
    auto& usedDropGroups = dropFields.back();
    std::size_t cursor = 0;
    while (cursor < record.size()) {
        const char* property = nullptr;
        std::size_t end = 0;
        if (!ReadNestedProperty(record, cursor, property, end)) {
            return false;
        }
        const int value = ReadRecordInteger(record, cursor, end);
        if (_stricmp(property, "index") == 0) {
            definition.index = value;
        } else if (_stricmp(property, "race") == 0) {
            definition.race = value;
        } else if (_stricmp(property, "ai") == 0) {
            definition.ai = value;
        } else if (_stricmp(property, "level") == 0) {
            definition.level = value;
        } else if (_stricmp(property, "hth") == 0) {
            definition.health = value;
        } else if (_stricmp(property, "str") == 0) {
            definition.strength = value;
        } else if (_stricmp(property, "dex") == 0) {
            definition.dexterity = value;
        } else if (_stricmp(property, "int") == 0) {
            definition.intelligence = value;
        } else if (_stricmp(property, "wis") == 0) {
            definition.wisdom = value;
        } else if (_stricmp(property, "resist") == 0) {
            if (end - cursor > definition.resistance.size()) return false;
            for (auto position = cursor; position < end; ++position) {
                definition.resistance[position - cursor] = static_cast<std::int32_t>(
                    static_cast<std::uint32_t>(ReadRecordInteger(record, position, end)) * 10u);
            }
        } else if (_stricmp(property, "hp") == 0) {
            definition.hp = value;
        } else if (_stricmp(property, "dodge") == 0) {
            definition.dodge = value;
        } else if (_stricmp(property, "defense") == 0) {
            definition.meleeDefense = value;
            definition.rangedDefense = ReadRecordInteger(record, cursor + 1, end);
        } else if (_stricmp(property, "absorb") == 0) {
            definition.absorption = value;
        } else if (_stricmp(property, "exp") == 0) {
            definition.experience = value;
        } else if (_stricmp(property, "hit") == 0) {
            definition.hit = value;
        } else if (_stricmp(property, "attack") == 0) {
            definition.attackType = value;
            definition.minimumAttack = ReadRecordInteger(record, cursor + 1, end);
            definition.maximumAttack = ReadRecordInteger(record, cursor + 2, end);
        } else if (_stricmp(property, "magic") == 0) {
            definition.minimumMagic = value;
            definition.maximumMagic = ReadRecordInteger(record, cursor + 1, end);
        } else if (_stricmp(property, "aspeed") == 0) {
            definition.attackSpeed = value;
        } else if (_stricmp(property, "mspeed") == 0) {
            definition.walkInterval = value;
            definition.runInterval = ReadRecordInteger(record, cursor + 1, end);
        } else if (_stricmp(property, "range") == 0) {
            definition.attackRange = value;
        } else if (_stricmp(property, "sight") == 0) {
            definition.sightRange = value;
            definition.pursuitRange = ReadRecordInteger(record, cursor + 1, end);
        } else if (_stricmp(property, "skill") == 0) {
            auto position = cursor;
            while (position < end) {
                if (record[position].token != Token::Open || position + 3 >= end ||
                    (record[position + 1].token != Token::Variable && record[position + 1].token != Token::String) ||
                    (record[position + 2].token != Token::Variable && record[position + 2].token != Token::String) ||
                    record[position + 3].token != Token::Close) return false;
                definition.skills.push_back({ReadRecordInteger(record, position + 1, end),
                                             ReadRecordInteger(record, position + 2, end)});
                position += 4;
            }
        } else if (_stricmp(property, "itemgroup") == 0) {
            if (usedDropGroups >= 0 && static_cast<std::size_t>(usedDropGroups) <= countOffset) {
                // Slot six overlaps the first attempt count and the used counter in the original flat layout.
                const auto slot = static_cast<std::size_t>(usedDropGroups);
                dropFields[slot] = value;
                dropFields[slot + countOffset] = ReadRecordInteger(record, cursor + 1, end);
                usedDropGroups = static_cast<int>(static_cast<std::uint32_t>(usedDropGroups) + 1u);
            }
        } else if (_stricmp(property, "name") == 0) {
            const auto entry = config.language.find(value);
            const char* name = "";
            if (entry == config.language.end()) {
                log.Add(CLog::Error, "Can't find words in LanguageMap. (index:%d)", value);
            } else {
                name = entry->second.c_str();
            }
            if (!*name || std::strlen(name) > 24) {
                log.Add(CLog::Error, "CMonster::Set() Invalid Name. (Name:%s)", name);
                return false;
            }
        } else if (_stricmp(property, "country") == 0) {
            for (auto position = cursor; position < end; ++position) {
                if (record[position].token != Token::Variable && record[position].token != Token::String) {
                    return false;
                }
                const auto country = static_cast<unsigned>(ReadRecordInteger(record, position, end));
                definition.countries |= std::uint32_t{1} << (country & 31u);
            }
        } else if (std::none_of(std::begin(additionalMonsterProperties), std::end(additionalMonsterProperties),
                               [property](const char* field) { return _stricmp(property, field) == 0; })) {
            return false;
        }
        cursor = end + 1;
    }
    if (usedDropGroups >= 0 && static_cast<std::size_t>(usedDropGroups) <= definition.dropGroups.size()) {
        definition.dropGroupCount = static_cast<std::size_t>(usedDropGroups);
        for (std::size_t i = 0; i < definition.dropGroupCount; ++i) {
            definition.dropGroups[i] = {dropFields[i], dropFields[i + countOffset]};
        }
    }
    if (!monsters.Register(definition)) {
        log.Add(CLog::Error, "CInitMonster::Onload() Duplicate Monster Data. (Index:%d)", definition.index);
        return false;
    }
    return true;
}

bool CObjectConfig::RegisterMonsterArea(const std::vector<RecordToken>& record, CMonsterDefinitions& monsters,
                                         const CWorldMaps& maps, CLog& log)
{
    CMonsterDefinitions::Area area;
    // Until a map property is read, the original area has no surface pointer.
    area.map = (std::numeric_limits<unsigned>::max)();
    std::size_t cursor = 0;
    while (cursor < record.size()) {
        const char* property = nullptr;
        std::size_t end = 0;
        if (!ReadNestedProperty(record, cursor, property, end)) {
            return false;
        }
        const int value = ReadRecordInteger(record, cursor, end);
        if (_stricmp(property, "index") == 0) {
            area.definitionIndex = value;
        } else if (_stricmp(property, "map") == 0) {
            area.map = static_cast<unsigned>(value);
            if (!maps.HasSurface(area.map)) {
                log.Add(CLog::Error, "CGenMonster::Set() Can't find the Map. (index:%d)", value);
                return false;
            }
        } else if (_stricmp(property, "area") == 0) {
            area.id = value;
        } else if (_stricmp(property, "max") == 0) {
            area.maximum = value;
        } else if (_stricmp(property, "cycle") == 0) {
            area.cycle = static_cast<std::uint32_t>(value) * 1000u;
        } else if (_stricmp(property, "rect") == 0) {
            area.left = MonsterPixelCoordinate(value);
            area.top = MonsterPixelCoordinate(ReadRecordInteger(record, cursor + 1, end));
            area.right = MonsterPixelCoordinate(ReadRecordInteger(record, cursor + 2, end));
            area.bottom = MonsterPixelCoordinate(ReadRecordInteger(record, cursor + 3, end));
        } else {
            return false;
        }
        cursor = end + 1;
    }
    if (!monsters.Register(area)) {
        log.Add(CLog::Error, "CGenMosnter::Onload() Duplicate GenArea. (area:%d)", area.id);
        return false;
    }
    return true;
}

bool CObjectConfig::RegisterServiceRecord(const std::vector<RecordToken>& record, bool placement,
                                         const CWorldMaps& maps, ServiceRecords& serviceRecords, CLog& log)
{
    int index = 0;
    int move = 0;
    ServicePlacement service;
    std::size_t cursor = 0;
    const auto readNumber = [&](int& value) {
        return cursor < record.size() && record[cursor].token == Token::Variable &&
            ReadInteger(record[cursor++].text, value);
    };
    while (cursor < record.size()) {
        if (record[cursor++].token != Token::Open || cursor == record.size() ||
            record[cursor].token != Token::Variable) {
            return false;
        }
        const auto& property = record[cursor++].text;
        bool complete = false;
        if (_stricmp(property.c_str(), "kind") == 0) {
            complete = readNumber(service.kind);
        } else if (!placement && _stricmp(property.c_str(), "move") == 0) {
            complete = readNumber(move);
        } else if (placement && _stricmp(property.c_str(), "index") == 0) {
            complete = readNumber(index);
        } else if (placement && _stricmp(property.c_str(), "map") == 0) {
            complete = readNumber(service.map);
            if (complete && !maps.HasSurface(static_cast<unsigned>(service.map))) {
                log.Add(CLog::Error, "CGenNPC::Set() Can't find the Map. (index:%d)", service.map);
                return false;
            }
        } else if (placement && _stricmp(property.c_str(), "xy") == 0) {
            complete = readNumber(service.x) && readNumber(service.y) && readNumber(service.z);
        } else if (placement && _stricmp(property.c_str(), "shape") == 0) {
            complete = readNumber(service.shape);
        } else if (placement && _stricmp(property.c_str(), "html") == 0) {
            // The supplied data contains an empty HTML property; retain the default.
            if (cursor < record.size() && record[cursor].token == Token::Close) {
                service.html = 0;
                complete = true;
            } else complete = readNumber(service.html);
        } else if (placement && _stricmp(property.c_str(), "quest") == 0) {
            int quest = 0, choice = 0;
            complete = readNumber(quest) && readNumber(choice);
            service.questKey |= PackQuestKey(quest, choice);
        } else if (placement && _stricmp(property.c_str(), "cid") == 0) {
            complete = readNumber(service.castleId);
        } else if (placement && _stricmp(property.c_str(), "warrelation") == 0) {
            complete = readNumber(service.warRelation);
        } else if (placement && _stricmp(property.c_str(), "scenario") == 0) {
            complete = readNumber(service.scenario[0]) && readNumber(service.scenario[1]);
        } else if (placement && _stricmp(property.c_str(), "sgxy") == 0) {
            complete = readNumber(service.siegePosition[0]) && readNumber(service.siegePosition[1]);
            // 448070 consumes the first two values; authored files also have Z.
            while (complete && cursor < record.size() && record[cursor].token != Token::Close) {
                int ignored = 0;
                complete = readNumber(ignored);
            }
        } else if (placement && _stricmp(property.c_str(), "sgdir") == 0) {
            complete = readNumber(service.siegeDirection[0]) && readNumber(service.siegeDirection[1]);
        } else if (placement && _stricmp(property.c_str(), "teleport") == 0) {
            std::array<int, 3> destination{};
            complete = readNumber(destination[0]) && readNumber(destination[1]) && readNumber(destination[2]);
            if (complete && service.teleports.size() < 6) service.teleports.push_back(destination);
        } else if (placement && _stricmp(property.c_str(), "dir") == 0) {
            int targetX = 0;
            int targetY = 0;
            complete = readNumber(targetX) && readNumber(targetY);
            service.directionX = std::int64_t{targetX} - service.x;
            service.directionY = std::int64_t{targetY} - service.y;
        } else if (placement && _stricmp(property.c_str(), "country") == 0) {
            while (cursor < record.size() && record[cursor].token != Token::Close) {
                int country = 0;
                if (!readNumber(country) || country < 0 || country >= 32) {
                    return false;
                }
                service.countries |= std::uint32_t{1} << country;
            }
            complete = true;
        }
        if (!complete || cursor == record.size() || record[cursor++].token != Token::Close) {
            return false;
        }
    }

    if (placement) {
        if (service.map < 0 || service.x < 0 || service.y < 0) {
            return false;
        }
        if (serviceRecords.placements.emplace(index, service).second) {
            return true;
        }
        log.Add(CLog::Error, "CGenNPC::OnLoad() Duplicated GenNPC.(Index:%d)", index);
        return false;
    }
    if (serviceRecords.definitions.emplace(service.kind, move).second) {
        return true;
    }
    log.Add(CLog::Error, "CInitNPC::OnLoad() Duplicated InitNPC.(Kind:%d)", service.kind);
    return false;
}

bool CObjectConfig::BuildServiceActors(const ServiceRecords& records, const CWorldMaps& maps, CServiceActors& actors,
                                       CLog& log, int country)
{
    constexpr int staticServiceKind = 3;
    const auto countryMask = country >= 0 && country < 32 ? std::uint32_t{1} << country : 0;
    for (const auto& entry : records.placements) {
        const auto& service = entry.second;
        const auto definition = records.definitions.find(service.kind);
        if (definition == records.definitions.end()) {
            log.Add(CLog::Error, "CNPC::Create() Invalid InitNPC.(Index:%d)", service.kind);
            continue;
        }
        // The matching factory creates kinds 1 and 2 even when their template has move=1.
        if ((service.kind != staticServiceKind && service.kind != service_actor_kind::siegeService &&
             !service_actor_kind::HasPlainPage(service.kind)) ||
            (definition->second != 0 && service.kind != 1 && service.kind != 2) ||
            !(service.countries & countryMask)) {
            continue;
        }
        ServiceActor actor{entry.first, static_cast<std::uint8_t>(service.shape),
                                 static_cast<std::uint32_t>(service.x), static_cast<std::uint32_t>(service.y),
                                 service.z, PackNormalizedDirection(service.directionX, service.directionY)};
        actor.kind = service.kind;
        actor.html = service.html;
        actor.castleId = service.castleId;
        actor.questKey = service.questKey;
        actor.warRelation = service.warRelation;
        actor.scenario = service.scenario;
        actor.siegePosition = service.siegePosition;
        actor.siegeDirection = service.siegeDirection;
        actor.teleports = service.teleports;
        actor.map = service.map;
        const auto placed = maps.ContainsPosition(static_cast<unsigned>(service.map), actor.x, actor.y);
        if (!actors.Register(actor, placed)) {
            return false;
        }
    }
    return true;
}

} // namespace mainsvrt
