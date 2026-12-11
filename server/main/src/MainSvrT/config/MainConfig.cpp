#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/config/Config.h"
#include "mainsvrt/system/Log.h"

#include <cstdlib>
#include <cstring>
#include <memory>

namespace mainsvrt {
namespace {

void AddFlags(const char* values, std::uint32_t& flags)
{
    constexpr char separators[] = " ,";
    values += std::strspn(values, separators);
    while (*values) {
        const auto bit = static_cast<unsigned long>(std::atol(values)) & 31;
        flags |= std::uint32_t{1} << bit;
        values += std::strcspn(values, separators);
        values += std::strspn(values, separators);
    }
}

} // namespace

bool CMainConfig::Open(HWND window, CLog& log)
{
    CConfig config;
    if (!config.Open("MainConfig.txt", log)) {
        return false;
    }

    SYSTEM_INFO systemInfo = {};
    GetSystemInfo(&systemInfo);
    numberOfThreads = config.GetInt("NumberOfThreads", static_cast<int>(2 * systemInfo.dwNumberOfProcessors));
    maxUser = config.GetInt("MaxUser", 1000);
    serverId = config.GetInt("ServerId");
    ageLimit = config.GetInt("AgeLimit", 18);
    map = config.Get("Map", ".\\Map");
    dbServer = config.Get("DBServer", "127.0.0.1");
    authServer = config.Get("AuthServer", "127.0.0.1");
    mailServer = config.Get("MailServer");
    mailFrom = config.Get("MailFrom");
    mailTo = config.Get("MailTo");
    timeStamp = CConfig::GetTimeStamp();
    port = config.GetInt("Port", 30001);
    dbPort = config.GetInt("DBPort", 40001);
    authPort = config.GetInt("AuthPort", 50001);
    odbc = config.Get("ODBC", "KAL");
    itemVersion = config.GetInt("ItemVer", 1);
    country = config.GetInt("Country");
    languagePath = config.Get("Language", "LanguageM_kr.txt");
    mailLimitLevel = config.GetInt("MailLimitLv");
    protocolSeed = config.GetInt("Seed");

    const char* title = config.Get("Title");
    if (*title && window) {
        const std::string caption = std::string(title) + " on port " + std::to_string(port);
        SetWindowTextA(window, caption.c_str());
    }
    AddFlags(config.Get("Event"), eventFlags);
    AddFlags(config.Get("System"), systemFlags);

    std::FILE* opened = nullptr;
    if (fopen_s(&opened, languagePath.c_str(), "rt") != 0) {
        log.Add(CLog::Error, "Can't open '%s'", languagePath.c_str());
        return false;
    }
    const std::unique_ptr<std::FILE, decltype(&std::fclose)> file(opened, std::fclose);
    for (int entry = 1; !std::feof(opened); ++entry) {
        int index = 0;
        if (fscanf_s(opened, "%d ", &index) != 1) {
            if (std::feof(opened)) {
                break;
            }
            log.Add(CLog::Error, "Can't read '%s'. (line:%d)", languagePath.c_str(), entry);
            return false;
        }

        std::string text;
        for (int ch = std::fgetc(opened); ch != EOF && ch != '\n'; ch = std::fgetc(opened)) {
            text.push_back(static_cast<char>(ch));
        }
        if (text.empty() && std::feof(opened)) {
            break;
        }
        if (text.empty()) {
            log.Add(CLog::Error, "Can't read '%s'. (line:%d)", languagePath.c_str(), entry);
            return false;
        }
        const auto result = language.emplace(index, text.c_str());
        if (!result.second) {
            log.Add(CLog::Error, "Can't insert into LanguageMap.(index:%d, string:%s)", index, text.c_str());
            return false;
        }
    }
    return true;
}

void CMainConfig::Close()
{
    language.clear();
}

} // namespace mainsvrt
