#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/config/ObjectConfig.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/GeneratedItems.h"
#include "mainsvrt/world/ItemExchange.h"
#include "mainsvrt/world/ItemGroups.h"
#include "mainsvrt/world/MonsterDefinitions.h"
#include "mainsvrt/world/QuestDefinitions.h"
#include "mainsvrt/world/ServiceActors.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/world/WorldMaps.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include <functional>
#include <array>
#include <iterator>
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemDestruction.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/StorageTransfers.h"

namespace {
constexpr const char* objectFiles[]{
    "InitMap.txt", "InitMonster.txt", "GenMonster.txt", "InitItem.txt", "Prefix.txt",
    "ItemGroup.txt", "Goods.txt", "InitNPC.txt", "InitSkill.txt", "Quest.txt", "Etc.txt"
};
constexpr std::uint16_t targetIndex=61020, sentinelIndex=61021;

bool IsErrorLogName(const std::string& name)
{
    return name.size()==14 && name.compare(6,8,".err.log")==0 &&
        std::all_of(name.begin(),name.begin()+6,[](char ch){return ch>='0' && ch<='9';});
}

class Workspace {
public:
    explicit Workspace(const char* label) : label_(label) {}
    ~Workspace()
    {
        if(entered_ && !SetCurrentDirectoryA(previous_.c_str()))
            std::fprintf(stderr,"Item modifier fixture could not restore CWD: %lu\n",GetLastError());
        if(created_ && !finished_)
            std::fprintf(stderr,"Item modifier fixture %s preserved at %s\n",label_,path_.c_str());
    }
    bool Enter()
    {
        char previous[MAX_PATH]{};
        const auto length=GetCurrentDirectoryA(MAX_PATH,previous);
        if(!length || length>=MAX_PATH)return false;
        previous_=previous;
        for(unsigned attempt=0;attempt<64;++attempt){
            path_=previous_+"\\ItemModifierFixture-"+std::to_string(GetCurrentProcessId())+"-"+
                std::to_string(GetTickCount64())+"-"+std::to_string(attempt);
            if(CreateDirectoryA(path_.c_str(),nullptr)){created_=true;break;}
            if(GetLastError()!=ERROR_ALREADY_EXISTS)return false;
        }
        if(!created_ || !CreateDirectoryA((path_+"\\Config").c_str(),nullptr) ||
           !CreateDirectoryA((path_+"\\Log").c_str(),nullptr) || !SetCurrentDirectoryA(path_.c_str()))return false;
        entered_=true;
        return true;
    }
    bool WriteInputs(const std::string& item,const std::string& prefix)
    {
        for(const auto* name:objectFiles){
            const std::string relative=std::string("Config\\")+name;
            std::ofstream output(relative,std::ios::binary);
            if(!output)return false;
            if(relative=="Config\\InitItem.txt")output<<item;
            if(relative=="Config\\Prefix.txt")output<<prefix;
            if(relative=="Config\\Quest.txt")output<<"(quest (index 7000 2) (case (then (guide 0))))\n";
            if(relative=="Config\\Goods.txt") {
                char path[MAX_PATH]{};
                const DWORD length=GetEnvironmentVariableA("MAINSVRT_TEST_GOODS_FILE",path,MAX_PATH);
                if(length && length<MAX_PATH) {
                    std::ifstream input(path,std::ios::binary);
                    if(!input)return false;
                    output<<input.rdbuf();
                } else output<<"(goods (index 22) (item (509 0 1) (511 0 10)))\n";
            }
            output.close();
            if(!output)return false;
        }
        return true;
    }
    void RememberLog(const std::string& name) { logs_.push_back(name); }
    bool Finish(bool passed)
    {
        // Called after all CLog/ifstream/ofstream owners have left scope.
        if(entered_){
            if(!SetCurrentDirectoryA(previous_.c_str()))return false;
            entered_=false;
        }
        if(!passed)return false;
        bool removed=true;
        for(const auto* name:objectFiles)
            if(!DeleteFileA((path_+"\\Config\\"+name).c_str()))removed=false;
        for(const auto& name:logs_)
            if(!DeleteFileA((path_+"\\Log\\"+name).c_str()))removed=false;
        if(!removed)return false;
        if(!RemoveDirectoryA((path_+"\\Config").c_str()) || !RemoveDirectoryA((path_+"\\Log").c_str()) ||
           !RemoveDirectoryA(path_.c_str()))return false;
        finished_=true;
        return true;
    }
    const std::string& Path() const { return path_; }
private:
    const char* label_;
    std::string previous_,path_;
    std::vector<std::string> logs_;
    bool created_=false,entered_=false,finished_=false;
};

struct ErrorFile { std::string name; FILETIME created; };
bool ReadErrors(Workspace& workspace,std::vector<std::string>& messages)
{
    WIN32_FIND_DATAA entry{};
    HANDLE find=FindFirstFileA("Log\\*.err.log",&entry);
    if(find==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
    std::vector<ErrorFile> files;
    bool valid=true;
    do {
        if((entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || !IsErrorLogName(entry.cFileName)){valid=false;break;}
        files.push_back({entry.cFileName,entry.ftCreationTime});
    } while(FindNextFileA(find,&entry));
    const auto error=GetLastError();
    FindClose(find);
    if(!valid || error!=ERROR_NO_MORE_FILES)return false;
    std::sort(files.begin(),files.end(),[](const ErrorFile& left,const ErrorFile& right){
        const auto order=CompareFileTime(&left.created,&right.created);
        return order ? order<0 : left.name<right.name;
    });
    for(const auto& file:files){
        workspace.RememberLog(file.name);
        std::ifstream input(std::string("Log\\")+file.name,std::ios::binary);
        if(!input)return false;
        std::string line;
        while(std::getline(input,line)){
            if(!line.empty() && line.back()=='\r')line.pop_back();
            // CLog's timestamp is YY/MM/DD HH:MM:SS followed by one space.
            if(line.size()<18 || line[2]!='/' || line[5]!='/' || line[8]!=' ' ||
               line[11]!=':' || line[14]!=':' || line[17]!=' ')return false;
            messages.push_back(line.substr(18));
        }
        if(input.bad())return false;
    }
    return true;
}

using namespace mainsvrt;
using Symbol=ItemModifierSymbol;
using Property=ItemModifierProperty;

struct ExpectedModifier {
    const char* name;
    Symbol symbol;
    Property property;
    bool pair;
    bool duplicateFirst;
    bool prefix;
};
const ExpectedModifier expected[] {
    {"str",Symbol::Strength,Property::Strength,false,false,true},
    {"hth",Symbol::Health,Property::Health,false,false,true},
    {"int",Symbol::Intelligence,Property::Intelligence,false,false,true},
    {"wis",Symbol::Wisdom,Property::Wisdom,false,false,true},
    {"dex",Symbol::Dexterity,Property::Dexterity,false,false,true},
    {"hp",Symbol::MaximumHp,Property::MaximumHp,false,false,true},
    {"mp",Symbol::MaximumMp,Property::MaximumMp,false,false,true},
    {"hit",Symbol::Hit,Property::Hit,false,false,true},
    {"dodge",Symbol::Dodge,Property::Dodge,false,false,true},
    {"attack",Symbol::PhysicalAttack,Property::PhysicalAttack,true,false,true},
    {"magic",Symbol::MagicAttack,Property::MagicAttack,true,false,true},
    {"defense",Symbol::Defense,Property::Defense,false,true,true},
    {"absorb",Symbol::Absorption,Property::Absorption,false,false,true},
    {"aspeed",Symbol::AttackSpeed,Property::AttackSpeed,false,false,false},
    {"mspeed",Symbol::MovementSpeed,Property::MovementSpeed,false,false,false},
    {"resistfire",Symbol::FireResistance,Property::FireResistance,false,false,true},
    {"resistice",Symbol::IceResistance,Property::IceResistance,false,false,true},
    {"resistlitning",Symbol::LightningResistance,Property::LightningResistance,false,false,true},
    {"resistcurse",Symbol::CurseResistance,Property::CurseResistance,false,false,true},
    {"resistpalsy",Symbol::PalsyResistance,Property::PalsyResistance,false,false,true}
};

int Value(const ExpectedModifier& entry)
{
    return 100+static_cast<int>(entry.symbol);
}
int Selector(const ExpectedModifier& entry)
{
    return entry.symbol==Symbol::Strength || entry.symbol==Symbol::PhysicalAttack ||
        entry.symbol==Symbol::Defense ? 0 : entry.symbol==Symbol::Health ? -7 : 1;
}
std::string Effect(const ExpectedModifier& entry,bool prefix)
{
    std::string result="("+std::string(entry.name)+" "+std::to_string(Value(entry));
    if(entry.pair)result+=" "+std::to_string(Value(entry)+20);
    // Prefix deliberately has an ignored trailing0; it must stay absolute.
    result+=" "+std::to_string(prefix ? 0 : Selector(entry));
    return result+")";
}
std::string AuthoredEffects(bool prefix,bool split)
{
    std::string result=prefix ? "" : "(specialty ";
    unsigned count=0;
    for(auto i=std::end(expected);i!=std::begin(expected);){
        const auto& entry=*--i;
        if(prefix && !entry.prefix)continue;
        if(split && ++count==8)result+=") (specialty ";
        result+=Effect(entry,prefix);
    }
    return result+(prefix ? "" : ")");
}
bool Matches(const ItemModifierMap& modifiers,bool prefix)
{
    if(modifiers.size()!=(prefix ? 18u : 20u))return false;
    auto actual=modifiers.begin();
    for(const auto& entry:expected){
        if(prefix && !entry.prefix)continue;
        if(actual==modifiers.end() || actual->first!=entry.symbol ||
           actual->second.property!=entry.property || actual->second.first!=Value(entry) ||
           actual->second.second!=(entry.pair ? Value(entry)+20 : entry.duplicateFirst ? Value(entry) : 0) ||
           actual->second.absoluteSelector!=(prefix ? 1 : Selector(entry)))return false;
        ++actual;
    }
    return actual==modifiers.end();
}
std::string Ornament(const std::string& properties)
{
    return "(item (name 3) (index 61020) (class ornament ring) (country 1 2) "+properties+")";
}
bool RunCase(const char* label,const std::string& item,const std::string& prefix,bool expectedLoad,
             const std::function<bool(const CItemDefinitions&)>& verify,
             const std::vector<std::string>& expectedErrors={})
{
    Workspace workspace(label);
    if(!workspace.Enter())return false;
    const std::string sentinel="(item (name 3) (index 61021) (class general etc) (plural 1) (country 1))\n";
    if(!workspace.WriteInputs(sentinel+item+"\n",prefix))return workspace.Finish(false);
    bool passed=false;
    {
        CLog log;
        CMainConfig config;
        config.country=1;
        config.language.emplace(3,"Modifier");
        CObjectConfig objects;
        CWorldMaps maps;
        CItemDefinitions items;
        CServiceActors actors;
        CSkillDefinitions skills;
        CMonsterDefinitions monsters;
        CItemGroups groups;
        CQuestDefinitions quests;
        const bool loaded=objects.OpenStartupFiles(log,"",maps,items,actors,skills,monsters,groups,config,&quests);
        log.Flush();
        std::vector<std::string> messages;
        const bool readable=ReadErrors(workspace,messages);
        passed=loaded==expectedLoad && readable && messages==expectedErrors;
        if(expectedLoad) {
            const auto goods=objects.Goods().find(22);
            passed=passed && verify(items) && goods!=objects.Goods().end() && goods->second.size()==2 &&
                goods->second[0].index==509 && goods->second[0].quantity==1 &&
                goods->second[1].index==511 && goods->second[1].quantity==10;
            const auto* guide=quests.Find(PackQuestKey(7000,2));
            passed=passed && guide && guide->cases.size()==1 && guide->cases[0].actions.size()==1 &&
                guide->cases[0].actions[0].kind==QuestAction::Kind::Guide;
        }
        else passed=passed && items.Find(targetIndex,1).kind==InventoryItemKind::Missing &&
            items.Find(sentinelIndex,1).kind==InventoryItemKind::Missing && !items.FindPrefix(8);
        if(!passed){
            std::fprintf(stderr,"Item modifier case %s failed: load%d expected%d, errors%zu; workspace %s\n",
                label,loaded?1:0,expectedLoad?1:0,messages.size(),workspace.Path().c_str());
            for(const auto& message:messages)std::fprintf(stderr,"  %s\n",message.c_str());
        }
    }
    return workspace.Finish(passed);
}

bool OtherGearPrefixSupport()
{
    const std::string gear=
        "(item (name 3) (index 61020) (class weapon sword) (country 1) (endurance 10) "
        "(specialty (attack 10 12) (aspeed 1000) (hit 2)))\n"
        "(item (name 3) (index 61022) (class defense helmet) (country 1) (endurance 10) "
        "(specialty (defense 3) (dodge 2)))";
    return RunCase("other-gear-prefix-supported-and-held",gear,"(prefix (index 8) (str 5))",true,[](const CItemDefinitions& definitions){
        if(definitions.Find(61020,1).kind!=InventoryItemKind::Weapon ||
           definitions.Find(61022,1).kind!=InventoryItemKind::Armor)return false;
        for(const auto index:{std::uint16_t{61020},std::uint16_t{61022}}){
            std::array<std::uint8_t,27> bytes{};
            bytes[0]=1;
            protocol::WriteU16(bytes.data()+1,index);
            protocol::WriteU32(bytes.data()+3,900100);
            bytes[7]=8;
            protocol::WriteU32(bytes.data()+12,1);
            const auto* cursor=bytes.data();
            std::vector<protocol::InventoryItem> decoded;
            if(!protocol::DecodeCharacterInventory(cursor,bytes.data()+bytes.size(),definitions,1,decoded) ||
               cursor!=bytes.data()+bytes.size() || decoded.size()!=1 || decoded[0].prefix!=8 ||
               !decoded[0].prefixResolved || definitions.FindPrefix(decoded[0])!=definitions.FindPrefix(8))return false;
            auto held=definitions;
            CItemDefinitions::Prefix unknown;
            unknown.attributes.emplace("unrecovered",std::vector<std::int32_t>{1});
            if(!held.RegisterPrefix(9,unknown))return false;
            bytes[7]=9;cursor=bytes.data();decoded.clear();
            if(protocol::DecodeCharacterInventory(cursor,bytes.data()+bytes.size(),held,1,decoded) ||
               cursor!=bytes.data() || !decoded.empty())return false;
        }
        return true;
    });
}
bool RealNpcConfiguration()
{
    char root[MAX_PATH]{};
    const DWORD length=GetEnvironmentVariableA("MAINSVRT_TEST_SERVER_FILES",root,MAX_PATH);
    if (!length) return true;
    if (length>=MAX_PATH) return false;
    Workspace workspace("real-npc-config");
    if (!workspace.Enter() || !workspace.WriteInputs("", "")) return false;
    const std::string base(root);
    if (!CopyFileA((base+"\\Config\\InitMap.txt").c_str(),"Config\\InitMap.txt",FALSE) ||
        !CopyFileA((base+"\\Config\\InitNPC.txt").c_str(),"Config\\InitNPC.txt",FALSE)) return false;
    bool loaded=false;
    {
        CLog log; CMainConfig config; config.country=2;
        CObjectConfig objects; CWorldMaps maps; CItemDefinitions items; CServiceActors actors;
        CSkillDefinitions skills; CMonsterDefinitions monsters; CItemGroups groups;
        loaded=objects.OpenStartupFiles(log,base+"\\Map",maps,items,actors,skills,monsters,groups,config);
        log.Flush();
        std::vector<std::string> errors;
        if (!ReadErrors(workspace,errors)) loaded=false;
        if (!loaded) for (const auto& error:errors) std::fprintf(stderr,"Real NPC config: %s\n",error.c_str());
    }
    return workspace.Finish(loaded);
}

bool AuthoredEquipmentModifiers()
{
    return RunCase("ornament-with-common-metadata",
        Ornament("(image \"fixture\") (code 1 2 3 4) (wear 1) (endurance 7) (specialty (mp 30) (str 2) (hp 20))"),
        "", true, [](const CItemDefinitions& items) {
            const auto item = items.Find(targetIndex, 1);
            return item.kind == InventoryItemKind::Ornament && item.modifiers.size() == 3 &&
                item.modifiers.at(Symbol::Strength).first == 2 &&
                item.modifiers.at(Symbol::MaximumHp).first == 20 && item.modifiers.at(Symbol::MaximumMp).first == 30;
        }) &&
        RunCase("armor-with-attributes-and-resistance",
            "(item (name 3) (index 61020) (class defense upperarmor) (country 1) (wear 1) (endurance 8) "
            "(specialty (resistlitning 3) (defense 4) (hth 2) (dodge 5)))", "", true,
            [](const CItemDefinitions& items) {
                const auto item = items.Find(targetIndex, 1);
                const auto& armor = item.armor;
                return item.kind == InventoryItemKind::Armor && armor.hasDodge && armor.dodge == 5 &&
                    armor.hasDefense && armor.defense == 4 && armor.attributeModifiers.size() == 1 &&
                    armor.attributeModifiers.at(Symbol::Health).first == 2 && armor.resistanceModifiers.size() == 1 &&
                    armor.resistanceModifiers.at(Symbol::LightningResistance).first == 3;
            }) &&
        RunCase("sword-with-attributes-and-vitals",
            "(item (name 3) (index 61020) (class weapon sword2h) (country 1) (wear 1) (range 3) "
            "(specialty (hit 6) (str 2) (hp 30) (dex 4 0) (attack 3 5) (aspeed 900)))", "", true,
            [](const CItemDefinitions& items) {
                const auto item = items.Find(targetIndex, 1);
                const auto& weapon = item.weapon;
                return item.kind == InventoryItemKind::Weapon && weapon.subtype == WeaponSubtype::Sword2h &&
                    weapon.hasHit && weapon.hit == 6 && weapon.minimumAttack == 3 && weapon.maximumAttack == 5 &&
                    weapon.hasAttackSpeed && weapon.attackSpeed == 900 && weapon.attributeModifiers.size() == 3 &&
                    weapon.attributeModifiers.at(Symbol::Strength).first == 2 &&
                    weapon.attributeModifiers.at(Symbol::MaximumHp).first == 30 &&
                    weapon.attributeModifiers.at(Symbol::Dexterity).absoluteSelector == 0;
            });
}

bool CheckCarriedGeneral(const CItemDefinitions& definitions)
{
    using namespace mainsvrt::protocol;
    const auto definition = definitions.Find(targetIndex, 1);
    if (definition.kind != InventoryItemKind::CarriedGeneral || !definition.stackable ||
        definition.refresh.amount != 0 || definition.targetOperation != ItemTargetOperation::None) return false;

    const std::array<std::uint8_t, 27> persisted{{
        1, 0x5c, 0xee, 0x14, 0x23, 0x32, 0x41, 0, 8, 0, 0, 0, 9, 0, 0, 0, 0, 0, 5
    }};
    const auto* cursor = persisted.data();
    std::vector<InventoryItem> inventory;
    if (!DecodeCharacterInventory(cursor, cursor + persisted.size(), definitions, 1, inventory) ||
        cursor != persisted.data() + persisted.size() || inventory.size() != 1) return false;
    const auto& carried = inventory.front();
    const std::array<std::uint8_t, 19> expectedPacket{{
        19, 0, 4, 1, 0x14, 0x23, 0x32, 0x41, 0x5c, 0xee, 0, 8, 0, 0, 0, 9, 0, 0, 0
    }};
    std::array<std::uint8_t, 19> packet{};
    PersistedItemRow storage;
    std::copy(persisted.begin() + 1, persisted.end(), storage.begin());
    InventoryItem output{};
    return carried.carriedOnly && !carried.SupportsGenericItemOperations() && carried.version == 5 &&
        EncodeCharacterInventory(inventory, packet.data(), packet.size()) == packet.size() && packet == expectedPacket &&
        !CanOfferItem(carried, definition.kind, 1, 2) && !CanMergeGeneralStacks(carried, carried, 1) &&
        !DecodeStoredTransferItem(storage, definitions, 1, output) &&
        !DecodeClaimedGeneralItem(storage, definitions, 1, output) &&
        !MakeGeneratedGeneralStack(targetIndex, 1, definitions, 1, output) &&
        !EncodeStackConsumption(1, carried, item_reason::useItem).size &&
        CreateGeneratedItem(definitions, 1, 0, GeneratedItemRequest{targetIndex, 0, 1, -1}, output) ==
            GeneratedItemStatus::UnsupportedDefinition;
}

bool MonsterSkillDefinitions()
{
    Workspace workspace("monster-skills");
    if (!workspace.Enter() || !workspace.WriteInputs("", "")) return false;
    {
        std::ofstream monster("Config\\InitMonster.txt", std::ios::binary);
        monster << "(monster (name 3) (index 213) (country 2) (race 1) (ai 3) "
                   "(wis 53) (magic 11 27) "
                   "(skill (0 1) (1 2) (0 4)) (skill (13 1)))\n"
                   "(monster (name 3) (index 214) (country 1) (race 1) (ai 1))\n";
        if (!monster) return false;
    }
    {
        std::ofstream skill("Config\\InitSkill.txt", std::ios::binary);
        skill << "(skill (class -2) (index 2) (lasttime 111) (delay 1000 0 1900) (value1 290) (value2 20 90 36))\n"
                 "(skill (class -2) (index 13) (lasttime 0) (value2))\n";
        if (!skill) return false;
    }
    bool passed = false;
    {
        CLog log; CMainConfig config; config.country = 2; config.language.emplace(3, "Monster");
        CObjectConfig objects; CWorldMaps maps; CItemDefinitions items; CServiceActors actors;
        CSkillDefinitions skills; CMonsterDefinitions monsters; CItemGroups groups; CQuestDefinitions quests;
        const bool loaded = objects.OpenStartupFiles(log, "", maps, items, actors, skills, monsters, groups, config, &quests);
        const auto* boss = monsters.Find(213); const auto* other = monsters.Find(214);
        const auto* summon = skills.Find(-2, 2); const auto* empty = skills.Find(-2, 13);
        passed = loaded && summon && empty && summon->lastTime == 111 && summon->packedValue2 == 0x145a24u &&
            summon->transformationSpecies == 290 && summon->delay[0] == 1000 && summon->delay[1] == 0 &&
            summon->delay[2] == 1900 && empty->lastTime == 0 && empty->packedValue2 == 0 &&
            boss && other && boss->wisdom == 53 && boss->minimumMagic == 11 && boss->maximumMagic == 27 &&
            other->wisdom == 0 && other->minimumMagic == 0 && other->maximumMagic == 0 &&
            other->skills.empty() && boss->skills.size() == 4 &&
            boss->skills[0].index == 0 && boss->skills[0].rank == 1 &&
            boss->skills[1].index == 1 && boss->skills[1].rank == 2 &&
            boss->skills[2].index == 0 && boss->skills[2].rank == 4 &&
            boss->skills[3].index == 13 && boss->skills[3].rank == 1;
        log.Flush(); std::vector<std::string> errors;
        passed = passed && ReadErrors(workspace, errors) && errors.empty();
        if (!passed) std::fprintf(stderr, "Monster skill fixture failed: %s\n", workspace.Path().c_str());
    }
    return workspace.Finish(passed);
}

bool RealFullConfiguration()
{
    char root[MAX_PATH]{};
    const DWORD length=GetEnvironmentVariableA("MAINSVRT_TEST_FULL_CONFIG",root,MAX_PATH);
    if (!length) return true;
    if (length>=MAX_PATH) return false;
    Workspace workspace("real-full-config");
    if (!workspace.Enter() || !workspace.WriteInputs("", "")) return false;
    const std::string base(root);
    for (const auto* name:objectFiles) {
        const std::string relative=std::string("Config\\")+name;
        if (!CopyFileA((base+"\\"+relative).c_str(),relative.c_str(),FALSE)) return false;
    }
    if (!CopyFileA((base+"\\MainConfig.txt").c_str(),"MainConfig.txt",FALSE) ||
        !CopyFileA((base+"\\LanguageM_kr.txt").c_str(),"LanguageM_kr.txt",FALSE)) return false;
    bool loaded=false;
    {
        CLog log; CMainConfig config;
        CObjectConfig objects; CWorldMaps maps; CItemDefinitions items; CServiceActors actors;
        CSkillDefinitions skills; CMonsterDefinitions monsters; CItemGroups groups; CQuestDefinitions quests;
        loaded=config.Open(nullptr,log) && objects.OpenStartupFiles(log,base+"\\Map",maps,items,actors,skills,monsters,groups,config,&quests);
        if (loaded && (quests.Size()<487 || objects.Goods().size()!=67 || actors.Actors().empty())) {
            std::fprintf(stderr,"Real full config lost authored quest/goods/NPC records\n");
            loaded=false;
        }
        if (loaded) {
            const auto* boss = monsters.Find(213);
            const int expected[] = {0,1,2,3,4,5,6,7,8,13};
            if (!boss || boss->skills.size() != sizeof(expected)/sizeof(expected[0])) loaded = false;
            else for (std::size_t i=0; i<boss->skills.size(); ++i)
                if (boss->skills[i].index != expected[i] || boss->skills[i].rank != 1) loaded = false;
            if (!loaded) std::fprintf(stderr,"Real full config lost boss skill definitions\n");
        }
        if (loaded) {
            protocol::InventoryItem money{};
            const auto status=CreateGeneratedItem(items,config.country,config.itemVersion,
                GeneratedItemRequest{31,0,123,-1},money);
            if (items.Find(31,config.country).kind!=InventoryItemKind::Currency ||
                status!=GeneratedItemStatus::Created || !money.currency || money.quantity!=123) {
                std::fprintf(stderr,"Real full config could not create currency item 31: kind=%d status=%d currency=%d quantity=%u\n",
                    static_cast<int>(items.Find(31,config.country).kind),static_cast<int>(status),money.currency, money.quantity);
                loaded=false;
            }
        }
        log.Flush();
        std::vector<std::string> errors;
        if (!ReadErrors(workspace,errors)) loaded=false;
        if (!loaded) for (const auto& error:errors) std::fprintf(stderr,"Real full config: %s\n",error.c_str());
    }
    if (loaded && (!DeleteFileA("MainConfig.txt") || !DeleteFileA("LanguageM_kr.txt"))) return false;
    return workspace.Finish(loaded);
}
} // namespace

bool RunItemModifierConfigTests()
{
    if (!MonsterSkillDefinitions()) return false;
    if (ApplySoloMoneyDropBonus(37,0)!=37 || ApplySoloMoneyDropBonus(37,4)!=44 ||
        ApplySoloMoneyDropBonus(37,5)!=44 || ApplySoloMoneyDropBonus(4,4)!=4 ||
        ApplySoloMoneyDropBonus(0x40000000u,4)!=0x40000000u) return false;
    const auto allDefinitions=[](const CItemDefinitions& items){
        const auto item=items.Find(targetIndex,1);
        return item.kind==InventoryItemKind::Ornament && Matches(item.modifiers,false);
    };
    const auto allPrefixes=[](const CItemDefinitions& items){
        const auto* prefix=items.FindPrefix(8);
        if(!prefix || prefix->level!=2 || prefix->sell!=3 || !Matches(prefix->modifiers,true) ||
           prefix->attributes.size()!=18)return false;
        for(const auto& entry:expected){
            if(!entry.prefix)continue;
            const auto found=prefix->attributes.find(entry.name);
            const auto values=entry.pair ? std::vector<std::int32_t>{Value(entry),Value(entry)+20} :
                std::vector<std::int32_t>{Value(entry)};
            if(found==prefix->attributes.end() || found->second!=values)return false;
        }
        return items.Find(targetIndex,1).kind==InventoryItemKind::Ornament;
    };
    const std::vector<std::string> itemDuplicate{
        "CInitItem::Set() Duplicate Specialty. (Symbol:9)",
        "Invalid format Config\\InitItem.txt line(2) at CObjectDB::Load",
        "Invalid format Config\\InitItem.txt(2) at CObjectDB::Open(Load())"
    };
    const std::vector<std::string> prefixDuplicate{
        "CPrefix::Set() Duplicate Specialty. (Symbol:9)",
        "Invalid format Config\\Prefix.txt line(1) at CObjectDB::Load",
        "Invalid format Config\\Prefix.txt(1) at CObjectDB::Open(Load())"
    };
    return RealFullConfiguration() && RealNpcConfiguration() && AuthoredEquipmentModifiers() &&
        RunCase("all-definition-constructors",Ornament(AuthoredEffects(false,false)),"",true,allDefinitions) &&
        RunCase("multiple-definition-containers",Ornament(AuthoredEffects(false,true)),"",true,allDefinitions) &&
        RunCase("prefix-absolute-no-mode",Ornament(""),"(prefix (index 8) (level 2) (sell 3) "+
            AuthoredEffects(true,false)+")",true,allPrefixes) &&
        RunCase("duplicate-in-container",Ornament("(specialty (str 10) (str 20))"),"",false,{},itemDuplicate) &&
        RunCase("duplicate-across-containers",Ornament("(specialty (str 10)) (specialty (str 20))"),"",false,{},itemDuplicate) &&
        RunCase("duplicate-prefix",Ornament(""),"(prefix (index 8) (str 10) (str 20))",false,{},prefixDuplicate) &&
        RunCase("default-absolute",Ornament("(specialty (str 10))"),"",true,[](const CItemDefinitions& definitions){
            const auto modifiers=definitions.Find(targetIndex,1).modifiers;
            const auto str=modifiers.find(Symbol::Strength);
            return modifiers.size()==1 && str!=modifiers.end() && str->second.first==10 &&
                str->second.second==0 && str->second.absoluteSelector==1;
        }) &&
        RunCase("nonflat-specialty-held",Ornament("(specialty (repair))"),"",true,[](const CItemDefinitions& definitions){
            return definitions.Find(targetIndex,1).kind==InventoryItemKind::Unsupported;
        }) &&
        RunCase("currency-unrelated-metadata-held",
            "(item (name 3) (index 61020) (class money coin) (country 1) (plural 1) (range 2))",
            "",true,[](const CItemDefinitions& definitions){
                return definitions.Find(targetIndex,1).kind==InventoryItemKind::Unsupported;
            }) &&
        RunCase("general-buff-owned-only", "(item (name 3) (index 61020) (image \"item146\") (desc 206) (class general refresh) (code 4 8 0 0) (country 1) (use 1) (plural 1) (cooltime 2000) (buy 0) (sell 0) (specialty (buff 12 1800 45)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return CheckCarriedGeneral(d) && v.movementBuffMilliseconds==1800000 && v.refreshCooldown==2000; }) &&
        RunCase("configured-long-movement-potion", "(item (name 3) (index 61020) (image \"item197\") (desc 370) (class general refresh) (code 4 8 0 0) (country 1) (use 1) (plural 1) (cooltime 2000) (buy 0) (sell 0) (specialty (buff 12 3600 45)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return CheckCarriedGeneral(d) && v.movementBuffMilliseconds==3600000 && v.refreshCooldown==2000; }) &&
        RunCase("unrecovered-movement-duration-held", "(item (name 3) (index 61020) (image \"item197\") (class general refresh) (code 4 8 0 0) (country 1) (plural 1) (specialty (buff 12 3601 45)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).movementBuffMilliseconds==0; }) &&
        RunCase("configured-physical-attack-buff", "(item (name 3) (index 61020) (image \"item074\") (class general refresh) (code 4 8 0 0) (country 1) (use 1) (plural 1) (cooltime 1300) (specialty (buff 5 3600 10)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return CheckCarriedGeneral(d) && v.attackBuff==5 && v.refreshCooldown==1300; }) &&
        RunCase("configured-damage-buff51", "(item (name 3) (index 61020) (image \"item199\") (class general refresh) (code 4 8 0 0) (country 1) (use 1) (plural 1) (cooltime 1300) (effect 5) (specialty (buff 51 3600 7)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return CheckCarriedGeneral(d) && v.damageBuff51 && v.refreshEffect==5; }) &&
        RunCase("configured-monster-defense-buff52", "(item (name 3) (index 61020) (image \"item200\") (class general refresh) (code 4 8 0 0) (country 1) (use 1) (plural 1) (cooltime 1300) (effect 6) (specialty (buff 52 3600 7)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return CheckCarriedGeneral(d) && v.monsterDefenseBuff52 && v.refreshEffect==6; }) &&
        RunCase("configured-monster-hit-buff56", "(item (name 3) (index 61020) (image \"item198\") (class general refresh) (code 4 8 0 0) (country 1) (use 1) (plural 1) (cooltime 1300) (effect 8) (specialty (buff 56 3600 5)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return CheckCarriedGeneral(d) && v.monsterHitBuff56 && v.refreshEffect==8; }) &&
        RunCase("configured-health-buff107", "(item (name 3) (index 61020) (image \"item195\") (class general refresh) (code 4 8 0 0) (country 1) (use 1) (plural 1) (cooltime 1300) (effect 1) (specialty (buff 107 1800 5)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return CheckCarriedGeneral(d) && v.healthBuff107 && v.refreshEffect==1; }) &&
        RunCase("paid-epoch30", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (pay 1) (cooltime 2000) (effect 19) (specialty (buff 30 86400 0)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return CheckCarriedGeneral(d) && v.paidEpochBuff==30 && v.refreshCooldown==2000; }) &&
        RunCase("paid-epoch31", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (pay 1) (cooltime 2000) (effect 20) (specialty (buff 31 86400 0)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).paidEpochBuff==31; }) &&
        RunCase("paid-epoch32", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (pay 1) (cooltime 2000) (effect 18) (specialty (buff 32 86400 0)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).paidEpochBuff==32; }) &&
        RunCase("unverified-paid-epoch-duration-held", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (pay 1) (cooltime 2000) (effect 19) (specialty (buff 30 86401 0)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).paidEpochBuff==0; }) &&
        RunCase("configured-magic-attack-buff", "(item (name 3) (index 61020) (image \"item075\") (class general refresh) (code 4 8 0 0) (country 1) (use 1) (plural 1) (cooltime 1300) (specialty (buff 6 3600 10)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return CheckCarriedGeneral(d) && v.attackBuff==6 && v.refreshCooldown==1300; }) &&
        RunCase("paid-chat-configured-tokens", "(item (name 3) (index 513) (image \"shop020\") (desc 260) (class general etc) (code 4 9 0 0) (country 2) (plural 1) (pay 1) (buy 0) (effect 17))\n"
                "(item (name 3) (index 515) (image \"shop021\") (desc 262) (class general etc) (code 4 9 0 0) (country 2) (plural 1) (pay 1) (buy 0) (effect 17))", "", true,
            [](const CItemDefinitions& d) {
                const auto a=d.Find(513,2),b=d.Find(515,2);
                if(a.kind!=InventoryItemKind::General||b.kind!=InventoryItemKind::General||!a.stackable||!b.stackable||a.pay!=1||b.pay!=1||d.Find(513,1).kind!=InventoryItemKind::Missing)return false;
                std::array<std::uint8_t,53> rows{};rows[0]=2;
                auto* first=rows.data()+1;auto* second=first+26;
                mainsvrt::protocol::WriteU16(first,513);mainsvrt::protocol::WriteU32(first+2,981080);mainsvrt::protocol::WriteU32(first+11,2);first[17]=197;
                mainsvrt::protocol::WriteU16(second,515);mainsvrt::protocol::WriteU32(second+2,981081);mainsvrt::protocol::WriteU32(second+11,2);second[17]=196;
                const auto* cursor=rows.data();std::vector<mainsvrt::protocol::InventoryItem> loaded;
                return mainsvrt::protocol::DecodeCharacterInventory(cursor,rows.data()+rows.size(),d,2,loaded)&&cursor==rows.data()+rows.size()&&loaded.size()==2&&
                    loaded[0].SupportsGenericItemOperations()&&loaded[0].quantity==2&&loaded[0].version==197&&loaded[1].version==196&&
                    mainsvrt::protocol::MakeItemDestructionMetadata(loaded[0]).words==std::array<std::uint32_t,3>{{197u<<8,0,0}}&&
                    mainsvrt::protocol::MakeItemDestructionMetadata(loaded[1]).words==std::array<std::uint32_t,3>{{196u<<8,0,0}};
            }) &&
        RunCase("nonplural-quest-common", "(item (name 3) (index 61020) (image \"item003\") (class quest common) (code 4 10 0 0) (country 2) (buy 0))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,2); return v.kind==InventoryItemKind::QuestCommon && !v.stackable; }) &&
        RunCase("paid-chat-unrelated-held", "(item (name 3) (index 61020) (class general etc) (country 2) (plural 1) (pay 1) (effect 17))", "", true,
            [](const CItemDefinitions& d) { return d.Find(61020,2).kind==InventoryItemKind::Unsupported; }) &&
        RunCase("paid-chat-modified-shape-held", "(item (name 3) (index 513) (class general etc) (country 2) (plural 1) (pay 1) (effect 17) (use 1))", "", true,
            [](const CItemDefinitions& d) { return d.Find(513,2).kind==InventoryItemKind::Unsupported; }) &&
        RunCase("paid-attack-buff-held", "(item (name 3) (index 61020) (image \"item074\") (class general refresh) (code 4 8 0 0) (country 1) (plural 1) (pay 1) (specialty (buff 5 3600 10)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).attackBuff==0; }) &&
        RunCase("paid-revival100", "(item (name 3) (index 61020) (image \"shop016\") (class general charm) (code 4 8 0 0) (country 1) (use 1) (plural 1) (pay 1) (cooltime 2000) (buy 0) (effect 4) (specialty (revival 100)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return v.kind==InventoryItemKind::CarriedGeneral && v.paidRevivalPercent==100 && v.refreshEffect==4; }) &&
        RunCase("paid-revival80", "(item (name 3) (index 61020) (image \"shop017\") (class general charm) (code 4 8 0 0) (country 1) (use 1) (plural 1) (pay 1) (cooltime 2000) (effect 4) (specialty (revival 80)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).paidRevivalPercent==80; }) &&
        RunCase("configured-hp-rest-potion", "(item (name 3) (index 61020) (image \"item104\") (desc 164) (class general refresh) (code 4 8 0 0) (country 1) (level 8) (use 1) (plural 1) (limit all 8) (buy 9) (sell 3) (specialty (buff 18 30 9)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return v.kind==InventoryItemKind::CarriedGeneral && v.restBuff==18 && v.restBuffMagnitude==9 && v.refresh.minimumLevel==8; }) &&
        RunCase("configured-mp-rest-potion", "(item (name 3) (index 61020) (image \"item119\") (class general refresh) (code 4 8 0 0) (country 1) (level 8) (plural 1) (limit all 8) (specialty (buff 19 30 3)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return v.kind==InventoryItemKind::CarriedGeneral && v.restBuff==19 && v.restBuffMagnitude==3 && v.refresh.minimumLevel==8; }) &&
        RunCase("paid-rest-potion-held", "(item (name 3) (index 61020) (image \"item104\") (class general refresh) (code 4 8 0 0) (country 1) (plural 1) (pay 1) (limit all 8) (specialty (buff 18 30 9)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).restBuff==0; }) &&
        RunCase("configured-refresh-potion", "(item (name 3) (index 61020) (image \"item002\") (desc 1) (class general refresh) (code 4 8 0 0) (country 1) (use 1) (plural 1) (cooltime 1300) (buy 20) (sell 4) (effect 1) (specialty (refresh hp 100)))", "", true,
            [](const CItemDefinitions& definitions) { const auto item=definitions.Find(targetIndex,1); return item.kind==InventoryItemKind::General && item.stackable && item.refresh.amount==100 && item.refresh.target==CItemDefinitions::RefreshTarget::Hp && item.refreshCooldown==1300 && item.refreshEffect==1; }) &&
        RunCase("general-teleport-owned-only", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (specialty (teleport 0 4)))", "", true,
            [](const CItemDefinitions& definitions) { const auto item=definitions.Find(targetIndex,1); return item.kind==InventoryItemKind::CarriedGeneral && item.teleportScrollDestination==4 && item.refresh.amount==0 && item.targetOperation==ItemTargetOperation::None; }) &&
        RunCase("general-teleport-town-zero", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (specialty (teleport 0 0)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).teleportScrollDestination==0; }) &&
        RunCase("general-teleport-town-one", "(item (name 3) (index 61020) (image \"item038\") (desc 59) (class general etc) (code 4 8 0 0) (country 1) (use 1) (plural 1) (buy 1000) (sell 100) (specialty (teleport 0 1)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).teleportScrollDestination==1; }) &&
        RunCase("general-teleport-town-two", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (specialty (teleport 0 2)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).teleportScrollDestination==2; }) &&
        RunCase("general-teleport-town-three", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (specialty (teleport 0 3)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).teleportScrollDestination==3; }) &&
        RunCase("general-teleport-town-five", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (specialty (teleport 0 5)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).teleportScrollDestination==5; }) &&
        RunCase("general-teleport-outside-table", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (specialty (teleport 0 6)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).teleportScrollDestination==-1; }) &&
        ([] { const std::uint32_t points[6][3]={{258043,259381,16049},{265022,262538,16190},{266040,284976,22650},{255825,288802,27050},{267618,242946,19630},{232954,294672,45300}};
            if (item_teleport::Find(-1) || item_teleport::Find(6)) return false;
            for (int i=0;i<6;++i) { const auto* p=item_teleport::Find(i); if (!p || p->map || p->x!=points[i][0] || p->y!=points[i][1] || p->tableZ!=points[i][2]) return false; } return true; })() &&
        RunCase("general-teleport-solo-mode", "(item (name 3) (index 61020) (image \"item038\") (class general etc) (code 4 8 0 0) (country 1) (use 1) (plural 1) (specialty (teleport 1 4)))", "", true,
            [](const CItemDefinitions& d) { const auto item=d.Find(targetIndex,1); return item.teleportScrollMode==1 && item.teleportScrollDestination==4; }) &&
        RunCase("general-teleport-unrecovered-mode", "(item (name 3) (index 61020) (class general etc) (country 1) (use 1) (plural 1) (specialty (teleport 2 4)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).teleportScrollDestination==-1; }) &&
        RunCase("configured-weapon-prefix-scroll", "(item (name 3) (index 61020) (image \"item017\") (class general charm) (code 3 5 12 0) (country 1) (use 1) (plural 1) (buy 0) (sell 0) (specialty (changeprefix weapon 8 40 44 33)))", "", true,
            [](const CItemDefinitions& definitions) { const auto item=definitions.Find(targetIndex,1); return item.kind==InventoryItemKind::General && item.stackable && item.targetOperation==ItemTargetOperation::ChangePrefix && item.prefixChange.selector==0 && item.prefixChange.choices[0].threshold==8 && item.prefixChange.choices[0].prefixId==40 && item.prefixChange.choices[1].threshold==44 && item.prefixChange.choices[1].prefixId==33; }) &&
        RunCase("configured-defense-prefix-scroll", "(item (name 3) (index 61020) (image \"item017\") (class general charm) (code 3 5 13 0) (country 1) (use 1) (plural 1) (buy 0) (sell 0) (specialty (changeprefix defense 36 56 78 11)))", "", true,
            [](const CItemDefinitions& definitions) { const auto item=definitions.Find(targetIndex,1); return item.kind==InventoryItemKind::General && item.stackable && item.targetOperation==ItemTargetOperation::ChangePrefix && item.prefixChange.selector==1 && item.prefixChange.choices[0].threshold==36 && item.prefixChange.choices[0].prefixId==56 && item.prefixChange.choices[1].threshold==78 && item.prefixChange.choices[1].prefixId==11; }) &&
        RunCase("configured-ornament-prefix-scroll", "(item (name 3) (index 61020) (image \"item017\") (class general charm) (code 3 5 14 0) (country 1) (use 1) (plural 1) (buy 0) (sell 0) (specialty (changeprefix ornament 34 3 80 1)))", "", true,
            [](const CItemDefinitions& definitions) { const auto item=definitions.Find(targetIndex,1); return item.kind==InventoryItemKind::General && item.stackable && item.targetOperation==ItemTargetOperation::ChangePrefix && item.prefixChange.selector==2 && item.prefixChange.choices[0].threshold==34 && item.prefixChange.choices[0].prefixId==3 && item.prefixChange.choices[1].threshold==80 && item.prefixChange.choices[1].prefixId==1; }) &&
        RunCase("configured-repair-stone", "(item (name 3) (index 61020) (image \"item293\") (desc 405) (class general repair) (code 3 7 20 0) (country 1) (use 1) (plural 1) (buy 12000) (sell 0) (specialty (repair 0 5)))", "", true,
            [](const CItemDefinitions& d) { const auto item=d.Find(targetIndex,1); return item.kind==InventoryItemKind::General && item.stackable && item.targetOperation==ItemTargetOperation::Repair; }) &&
        RunCase("configured-charm-stone", "(item (name 3) (index 61020) (image \"item052\") (desc 83) (class general charm) (code 3 6 15 0) (country 1) (use 1) (plural 1) (buy 4500) (sell 0) (specialty (charming xattack)))", "", true,
            [](const CItemDefinitions& d) { const auto item=d.Find(targetIndex,1); return item.kind==InventoryItemKind::General && item.stackable && item.targetOperation==ItemTargetOperation::Charm && static_cast<int>(item.charmProperty)==27; }) &&
        RunCase("paid-configured-charm-held", "(item (name 3) (index 61020) (image \"item052\") (class general charm) (code 3 6 15 0) (country 1) (plural 1) (pay 1) (specialty (charming xattack)))", "", true,
            [](const CItemDefinitions& d) { const auto item=d.Find(targetIndex,1); return item.kind==InventoryItemKind::CarriedGeneral && item.targetOperation==ItemTargetOperation::None; }) &&
        RunCase("paid-configured-repair-held", "(item (name 3) (index 61020) (image \"item293\") (class general repair) (code 3 7 20 0) (country 1) (use 1) (plural 1) (pay 1) (specialty (repair 0 5)))", "", true,
            [](const CItemDefinitions& d) { const auto item=d.Find(targetIndex,1); return item.kind==InventoryItemKind::CarriedGeneral && item.targetOperation==ItemTargetOperation::None; }) &&
        RunCase("configured-repair-unrelated-metadata-held", "(item (name 3) (index 61020) (image \"item293\") (class general repair) (code 3 7 20 0) (country 1) (plural 1) (range 2) (specialty (repair 0 5)))", "", true,
            [](const CItemDefinitions& d) { return d.Find(targetIndex,1).kind==InventoryItemKind::Unsupported; }) &&
        RunCase("paid-weapon-prefix-held", "(item (name 3) (index 61020) (class general charm) (country 1) (use 1) (plural 1) (pay 1) (specialty (changeprefix weapon 8 40 44 33)))", "", true,
            [](const CItemDefinitions& d) { const auto v=d.Find(targetIndex,1); return v.kind==InventoryItemKind::CarriedGeneral && v.targetOperation==ItemTargetOperation::None; }) &&
        RunCase("general-paid-revival-owned-only", "(item (name 3) (index 61020) (class general charm) (country 1) (use 1) (plural 1) (pay 1) (effect 4) (specialty (revival 100)))", "", true,
            [](const CItemDefinitions& definitions) { const auto item=definitions.Find(targetIndex,1); return item.kind==InventoryItemKind::CarriedGeneral && item.pay==1 && item.refresh.amount==0 && item.targetOperation==ItemTargetOperation::None; }) &&
        RunCase("general-malformed-buff-held", "(item (name 3) (index 61020) (class general refresh) (country 1) (plural 1) (specialty (buff 12 1800)))", "", true,
            [](const CItemDefinitions& definitions) { return definitions.Find(targetIndex,1).kind==InventoryItemKind::Unsupported; }) &&
        RunCase("general-unrelated-metadata-held", "(item (name 3) (index 61020) (class general refresh) (country 1) (plural 1) (range 2) (specialty (buff 12 1800 45)))", "", true,
            [](const CItemDefinitions& definitions) { return definitions.Find(targetIndex,1).kind==InventoryItemKind::Unsupported; }) && OtherGearPrefixSupport();
}
