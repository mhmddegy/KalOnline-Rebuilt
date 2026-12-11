#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/config/ObjectConfig.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/ItemGroups.h"
#include "mainsvrt/world/MonsterDefinitions.h"
#include "mainsvrt/world/ServiceActors.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/world/WorldMaps.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {
constexpr const char* objectFiles[]{
    "InitMap.txt", "InitMonster.txt", "GenMonster.txt", "InitItem.txt", "Prefix.txt",
    "ItemGroup.txt", "Goods.txt", "InitNPC.txt", "InitSkill.txt", "Quest.txt", "Etc.txt"
};
constexpr std::uint16_t targetIndex=61000, sentinelIndex=61001;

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
            std::fprintf(stderr,"Item name fixture could not restore CWD: %lu\n",GetLastError());
        if(created_ && !finished_)
            std::fprintf(stderr,"Item name fixture %s preserved at %s\n",label_,path_.c_str());
    }
    bool Enter()
    {
        char previous[MAX_PATH]{};
        const auto length=GetCurrentDirectoryA(MAX_PATH,previous);
        if(!length || length>=MAX_PATH)return false;
        previous_=previous;
        for(unsigned attempt=0;attempt<64;++attempt){
            path_=previous_+"\\ItemNameFixture-"+std::to_string(GetCurrentProcessId())+"-"+
                std::to_string(GetTickCount64())+"-"+std::to_string(attempt);
            if(CreateDirectoryA(path_.c_str(),nullptr)){created_=true;break;}
            if(GetLastError()!=ERROR_ALREADY_EXISTS)return false;
        }
        if(!created_ || !CreateDirectoryA((path_+"\\Config").c_str(),nullptr) ||
           !CreateDirectoryA((path_+"\\Log").c_str(),nullptr) || !SetCurrentDirectoryA(path_.c_str()))return false;
        entered_=true;
        return true;
    }
    bool WriteInputs(const std::string& item)
    {
        for(const auto* name:objectFiles){
            const std::string relative=std::string("Config\\")+name;
            std::ofstream output(relative,std::ios::binary);
            if(!output)return false;
            if(relative=="Config\\InitItem.txt")output<<item;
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

std::string InvalidName(const std::string& value)
{
    return "CInitItem::Set() Invalid Name. (Name:"+value+")";
}
bool IsParentOpenFailure(const std::string& message)
{
    const std::string begin="Invalid format Config\\InitItem.txt(";
    const std::string end=") at CObjectDB::Open(Load())";
    if(message.compare(0,begin.size(),begin)!=0 || message.size()<=begin.size()+end.size() ||
       message.compare(message.size()-end.size(),end.size(),end)!=0)return false;
    return std::all_of(message.begin()+begin.size(),message.end()-end.size(),[](char ch){return ch>='0' && ch<='9';});
}

bool RunCase(const char* label,std::map<int,std::string> language,const std::string& nameProperties,
             bool expectedLoad,const std::vector<std::string>& expectedErrors={})
{
    Workspace workspace(label);
    if(!workspace.Enter())return false;
    // A valid first record makes every rejection also test pending-definition rollback.
    language.emplace(1000,"Sentinel");
    const std::string input="(item (name 1000) (index 61001) (class general etc) (plural 1) (country 1))\n"
        "(item "+nameProperties+" (index 61000) (class general etc) (plural 1) (country 1))\n";
    if(!workspace.WriteInputs(input))return workspace.Finish(false);
    bool passed=false;
    {
        mainsvrt::CLog log;
        mainsvrt::CMainConfig config;
        config.country=1;
        config.language=std::move(language);
        mainsvrt::CObjectConfig objects;
        mainsvrt::CWorldMaps maps;
        mainsvrt::CItemDefinitions items;
        mainsvrt::CServiceActors actors;
        mainsvrt::CSkillDefinitions skills;
        mainsvrt::CMonsterDefinitions monsters;
        mainsvrt::CItemGroups groups;
        const bool loaded=objects.OpenStartupFiles(log,"",maps,items,actors,skills,monsters,groups,config);
        log.Flush();
        std::vector<std::string> messages;
        const bool readable=ReadErrors(workspace,messages);
        const auto expectedKind=expectedLoad?mainsvrt::InventoryItemKind::General:mainsvrt::InventoryItemKind::Missing;
        passed=loaded==expectedLoad && items.Find(targetIndex,1).kind==expectedKind &&
            items.Find(sentinelIndex,1).kind==expectedKind && readable;
        if(expectedLoad)passed=passed && messages.empty();
        else {
            passed=passed && messages.size()==expectedErrors.size()+2;
            if(passed){
                passed=std::equal(expectedErrors.begin(),expectedErrors.end(),messages.begin()) &&
                    messages[expectedErrors.size()]=="Invalid format Config\\InitItem.txt line(2) at CObjectDB::Load" &&
                    messages.back()=="Invalid format Config\\InitItem.txt(2) at CObjectDB::Open(Load())";
            }
        }
        if(!passed){
            std::fprintf(stderr,"Item name case %s failed: load%d expected%d, errors%zu; workspace %s\n",
                label,loaded?1:0,expectedLoad?1:0,messages.size(),workspace.Path().c_str());
            for(const auto& message:messages)std::fprintf(stderr,"  %s\n",message.c_str());
        }
    }
    return workspace.Finish(passed);
}

bool RunCocoonInventoryCase()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    Workspace workspace("cocoon-inventory");
    if (!workspace.Enter()) return false;
    if (!workspace.WriteInputs(
        "(item (name 1000) (index 61000) (class transform cocoon) (country 2) (race 0) "
        "(wear 1) (imageex \"synthetic\") (specialty (resistfire 2)))\n"
        "(item (name 1000) (index 61001) (class transform cocoon) (country 2) (race 6))\n"
        "(item (name 1000) (index 61002) (class transform cocoon) (country 2) (race 9))\n"
        "(item (name 1000) (index 61003) (class transform cocoon) (country 2) (race -1))\n")) {
        return workspace.Finish(false);
    }

    bool passed = false;
    {
        CLog log;
        CMainConfig config;
        config.country = 2;
        config.language.emplace(1000, "Fixture");
        CObjectConfig objects;
        CWorldMaps maps;
        CItemDefinitions items;
        CServiceActors actors;
        CSkillDefinitions skills;
        CMonsterDefinitions monsters;
        CItemGroups groups;
        const std::array<std::uint8_t, 28> input{{
            1, 0x48, 0xee, 0x40, 0x30, 0x20, 0x10, 7, 9, 0, 0, 0, 0x10, 6, 0, 0,
            1, 8, 0x19, 1, 2, 3, 4, 5, 6, 7, 8, 0x5a
        }};
        const std::array<std::uint8_t, 30> expectedInventory{{
            30, 0, 4, 1, 0x40, 0x30, 0x20, 0x10, 0x48, 0xee, 0, 0x29, 0, 0, 0,
            0x10, 6, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
        }};
        const std::array<std::uint8_t, 17> expectedProgress{{
            17, 0, 20, 0x40, 0x30, 0x20, 0x10, 0x78, 0x56, 0x34, 0x12, 0x10, 6, 0, 0, 1, 0
        }};
        const auto* cursor = input.data();
        std::vector<InventoryItem> inventory;
        std::array<std::uint8_t, expectedInventory.size()> packet;
        packet.fill(0xa5);
        passed = objects.OpenStartupFiles(log, "", maps, items, actors, skills, monsters, groups, config) &&
            items.Find(61000, 2).kind == InventoryItemKind::Cocoon &&
            items.Find(61000, 2).cocoonSpecies == 0 &&
            items.Find(61000, 1).kind == InventoryItemKind::Missing &&
            items.Find(61001, 2).kind == InventoryItemKind::Cocoon &&
            items.Find(61001, 2).cocoonSpecies == 6 &&
            items.Find(61002, 2).kind == InventoryItemKind::Unsupported &&
            items.Find(61003, 2).kind == InventoryItemKind::Unsupported &&
            !DecodeCharacterInventory(cursor, input.data() + 26, items, 2, inventory) &&
            cursor == input.data() && inventory.empty() &&
            DecodeCharacterInventory(cursor, input.data() + input.size(), items, 2, inventory) &&
            cursor == input.data() + 27 && inventory.size() == 1 &&
            inventory[0].quantity == 1 && !inventory[0].stackable && !inventory[0].prefixResolved &&
            inventory[0].version == 0x19 && inventory[0].cocoon.experience == 1552 &&
            inventory[0].cocoon.grade == 1 &&
            EncodeCharacterInventory(inventory, packet.data(), packet.size() - 1) == 0 &&
            std::all_of(packet.begin(), packet.end(), [](std::uint8_t byte) { return byte == 0xa5; }) &&
            EncodeCharacterInventory(inventory, packet.data(), packet.size()) == packet.size() &&
            packet == expectedInventory && EncodeCocoonProgress(0x12345678u, inventory[0]) == expectedProgress;
        log.Flush();
        std::vector<std::string> messages;
        passed = ReadErrors(workspace, messages) && messages.empty() && passed;
    }
    if (!passed) std::fprintf(stderr, "Cocoon inventory projection or progress frame differed\n");
    return workspace.Finish(passed);
}
} // namespace

bool RunItemNameConfigTests()
{
    const std::string thirty(30,'A'),thirtyOne(31,'A');
    const std::string trailingThirty=std::string(29,'A')+" ";
    const std::string trailingThirtyOne=std::string(30,'A')+" ";
    // CP949's two-byte ga sequence: exact bytes are independent of compiler/codepoint counting.
    std::string multibyteThirty,multibyteThirtyTwo;
    for(unsigned n=0;n<15;++n)multibyteThirty.append("\xB0\xA1",2);
    multibyteThirtyTwo=multibyteThirty+std::string("\xB0\xA1",2);
    return RunCase("empty",{{10,""}},"(name 10)",false,{InvalidName("")}) &&
        RunCase("one-byte",{{10,"A"}},"(name 10)",true) &&
        RunCase("thirty-bytes",{{10,thirty}},"(name 10)",true) &&
        RunCase("thirty-one-bytes",{{10,thirtyOne}},"(name 10)",false,{InvalidName(thirtyOne)}) &&
        RunCase("missing",{},"(name 10)",false,
            {"Can't find words in LanguageMap. (index:10)",InvalidName("")}) &&
        RunCase("zero-id",{{0,"Zero"}},"(name 0)",true) &&
        RunCase("negative-id",{{-1,"Negative"}},"(name -1)",true) &&
        RunCase("unreferenced-long",{{10,"Valid"},{11,std::string(100,'X')}},"(name 10)",true) &&
        RunCase("first-invalid-not-rescued",{{10,thirtyOne},{11,"Valid"}},"(name 10) (name 11)",false,{InvalidName(thirtyOne)}) &&
        RunCase("trailing-space-thirty",{{10,trailingThirty}},"(name 10)",true) &&
        RunCase("trailing-space-thirty-one",{{10,trailingThirtyOne}},"(name 10)",false,{InvalidName(trailingThirtyOne)}) &&
        RunCase("multibyte-thirty",{{10,multibyteThirty}},"(name 10)",true) &&
        RunCase("multibyte-thirty-two",{{10,multibyteThirtyTwo}},"(name 10)",false,{InvalidName(multibyteThirtyTwo)}) &&
        RunCocoonInventoryCase();
}
