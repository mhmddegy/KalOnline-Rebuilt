#include "dbsvrt/config/DBConfig.h"

#include "dbsvrt/config/Config.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <sstream>
#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif
#include <winsock2.h>
#include <windows.h>

namespace {

const char* FirstText(
    const dbsvrt::config::CConfig& config,
    const char* key1,
    const char* key2,
    const char* key3,
    const char* fallback)
{
    const char* value = config.Get(key1, nullptr);
    if (value != nullptr) return value;
    value = config.Get(key2, nullptr);
    if (value != nullptr) return value;
    value = config.Get(key3, nullptr);
    return value != nullptr ? value : fallback;
}

std::string CleanText(const char* value)
{
    if (value == nullptr) return std::string();

    std::string text(value);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
        text.erase(text.begin());
    }
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back()))) {
        text.pop_back();
    }
    if (text.size() >= 2 && text.front() == '"' && text.back() == '"') {
        text = text.substr(1, text.size() - 2);
    }
    return text;
}

int ParseInt(const char* value, int fallback)
{
    const std::string text = CleanText(value);
    return text.empty() ? fallback : std::atoi(text.c_str());
}

int ParseBitList(const char* value, int fallback)
{
    const std::string text = CleanText(value);
    if (text.empty()) return fallback;

    int flags = 0;
    std::string normalized = text;
    std::replace(normalized.begin(), normalized.end(), ',', ' ');
    std::istringstream stream(normalized);
    int bit = 0;
    while (stream >> bit) {
        if (bit >= 0 && bit < 31) flags |= 1 << bit;
    }
    return flags;
}

const char* FirstRaw(
    const dbsvrt::config::CConfig& config,
    const char* key1,
    const char* key2,
    const char* key3)
{
    const char* value = config.Get(key1, nullptr);
    if (value != nullptr) return value;
    value = config.Get(key2, nullptr);
    if (value != nullptr) return value;
    return config.Get(key3, nullptr);
}

int FirstInt(
    const dbsvrt::config::CConfig& config,
    const char* key1,
    const char* key2,
    const char* key3,
    int fallback)
{
    return ParseInt(FirstRaw(config, key1, key2, key3), fallback);
}

int FirstBitList(
    const dbsvrt::config::CConfig& config,
    const char* key1,
    const char* key2,
    const char* key3,
    int fallback)
{
    return ParseBitList(FirstRaw(config, key1, key2, key3), fallback);
}

int DefaultThreadCount()
{
    SYSTEM_INFO info = {};
    GetSystemInfo(&info);
    return static_cast<int>(2 * info.dwNumberOfProcessors);
}

std::string JoinSubNetRows(const std::vector<std::vector<std::string> >& rows)
{
    std::string text;
    for (std::vector<std::vector<std::string> >::const_iterator row = rows.begin(); row != rows.end(); ++row) {
        if (!text.empty()) text.push_back(' ');
        text.push_back('(');
        for (std::vector<std::string>::const_iterator item = row->begin(); item != row->end(); ++item) {
            if (item != row->begin()) text.push_back(' ');
            text += *item;
        }
        text.push_back(')');
    }
    return text;
}

void ParseSubNet(const dbsvrt::config::CConfig& config)
{
    std::vector<std::vector<std::string> > rows;
    if (!config.GetListValues("SubNet", rows)) return;

    dbsvrt::config::CDBConfig::s_strSubNet = JoinSubNetRows(rows);
    dbsvrt::config::CDBConfig::s_vSubNet.reserve(rows.size());
    for (std::vector<std::vector<std::string> >::const_iterator row = rows.begin(); row != rows.end(); ++row) {
        const char* addrText = row->size() > 0 ? (*row)[0].c_str() : "";
        const char* maskText = row->size() > 1 ? (*row)[1].c_str() : "";
        const unsigned long addr = inet_addr(addrText);
        const unsigned long mask = inet_addr(maskText);
        dbsvrt::config::IPAddrMask entry = { mask & addr, mask };
        dbsvrt::config::CDBConfig::s_vSubNet.push_back(entry);
    }
}

} // namespace

namespace dbsvrt { namespace config {

std::string CDBConfig::s_strODBC;
std::string CDBConfig::s_strMailServer;
std::string CDBConfig::s_strMailFrom;
std::string CDBConfig::s_strMailTo;
std::string CDBConfig::s_strTitle;
std::string CDBConfig::s_strSubNet;
std::vector<IPAddrMask> CDBConfig::s_vSubNet;
int CDBConfig::s_nNumberOfThreads = 1;
int CDBConfig::s_nNewUID = 0;
int CDBConfig::s_nTimeStamp = 0;
int CDBConfig::s_nSystem = 0;
int CDBConfig::s_nSystemFlags = 0;
int CDBConfig::s_nEvent = 0;
int CDBConfig::s_nPort = 40001;
int CDBConfig::s_nSqlTick = 5000;
int CDBConfig::s_nCountry = 0;
int CDBConfig::s_nStartX = 0;
int CDBConfig::s_nStartY = 0;

bool CDBConfig::Open(const char* path)
{
    Reset();

    CConfig config;
    const bool opened = config.Open(path != nullptr ? path : "DBConfig.txt");

    s_strTitle = CleanText(FirstText(config, "Title", "szTitle", "Name", s_strTitle.c_str()));
    s_strODBC = CleanText(FirstText(config, "ODBC", "szODBC", "DbDsn", s_strODBC.c_str()));
    s_strMailServer = CleanText(FirstText(config, "MailServer", "szMailServer", "MailSvr", s_strMailServer.c_str()));
    s_strMailFrom = CleanText(FirstText(config, "MailFrom", "szMailFrom", "From", s_strMailFrom.c_str()));
    s_strMailTo = CleanText(FirstText(config, "MailTo", "szMailTo", "To", s_strMailTo.c_str()));
    s_strSubNet = CleanText(FirstText(config, "SubNet", "Subnet", "SubNetwork", s_strSubNet.c_str()));
    ParseSubNet(config);
    s_nNumberOfThreads = FirstInt(config, "NumberOfThreads", "nNumberOfThreads", "Threads", s_nNumberOfThreads);
    s_nNewUID = FirstInt(config, "NewUID", "nNewUID", "NewUid", s_nNewUID);
    s_nTimeStamp = CConfig::GetTimeStamp();
    s_nPort = FirstInt(config, "Port", "nPort", "ServerPort", s_nPort);
    s_nSqlTick = FirstInt(config, "SqlTick", "nSqlTick", "SqlInterval", s_nSqlTick);
    s_nCountry = FirstInt(config, "Country", "nCountry", "Locale", s_nCountry);
    s_nEvent = s_nCountry;
    s_nSystem = FirstBitList(config, "Event", "nSystem", "EventFlags", s_nSystem);
    s_nSystemFlags = FirstBitList(config, "System", "SystemFlags", "FeatureFlags", s_nSystemFlags);
    s_nStartX = FirstInt(config, "StartCoordinates.X", "StartX", "X", s_nStartX);
    s_nStartY = FirstInt(config, "StartCoordinates.Y", "StartY", "Y", s_nStartY);

    return opened;
}

void CDBConfig::Close()
{
    Reset();
}

void CDBConfig::Reset()
{
    s_strODBC = "KAL";
    s_strMailServer.clear();
    s_strMailFrom.clear();
    s_strMailTo.clear();
    s_strTitle = "Database Server";
    s_strSubNet.clear();
    s_vSubNet.clear();
    s_nNumberOfThreads = DefaultThreadCount();
    s_nNewUID = 0;
    s_nTimeStamp = static_cast<int>(std::time(nullptr));
    s_nSystem = 0;
    s_nSystemFlags = 0;
    s_nEvent = 0;
    s_nPort = 40001;
    s_nSqlTick = 5000;
    s_nCountry = 0;
    s_nStartX = 0;
    s_nStartY = 0;
}

} } // namespace dbsvrt::config
