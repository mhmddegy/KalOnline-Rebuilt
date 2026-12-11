#pragma once

#include <windows.h>

#include <cstdint>
#include <map>
#include <string>

namespace mainsvrt {

namespace protocol {
namespace system_flag {
constexpr std::uint32_t bulletin = 1u;
constexpr std::uint32_t unrestrictedGeneratedItem = 2u;
constexpr std::uint32_t friends = 0x40u;
constexpr std::uint32_t doubleExperience = 0x100u;
constexpr std::uint32_t mailbox = 0x400u;
}
namespace event_flag {
constexpr std::uint32_t doubleExperience = 0x01u;
constexpr std::uint32_t authReward = 0x100u;
}
} // namespace protocol

class CLog;

struct CMainConfig {
    bool Open(HWND window, CLog& log);
    void Close();

    int numberOfThreads = 0;
    int maxUser = 0;
    int serverId = 0;
    int ageLimit = 0;
    std::string map;
    std::string dbServer;
    std::string authServer;
    std::string mailServer;
    std::string mailFrom;
    std::string mailTo;
    long timeStamp = 0;
    int port = 0;
    int dbPort = 0;
    int authPort = 0;
    std::string odbc;
    int itemVersion = 0;
    int country = 0;
    std::string languagePath;
    int mailLimitLevel = 0;
    int protocolSeed = 0;
    std::uint32_t eventFlags = 0;
    std::uint32_t systemFlags = 0;
    std::map<int, std::string> language;
};

} // namespace mainsvrt
