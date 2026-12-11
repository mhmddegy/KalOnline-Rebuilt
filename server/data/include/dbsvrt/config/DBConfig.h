#pragma once

#include <string>
#include <vector>

namespace dbsvrt { namespace config {

struct IPAddrMask {
    unsigned long m_nAddr;
    unsigned long m_nMask;
};

class CDBConfig {
public:
    static bool Open(const char* path = "DBConfig.txt");
    static void Close();

    static std::string s_strODBC;
    static std::string s_strMailServer;
    static std::string s_strMailFrom;
    static std::string s_strMailTo;
    static std::string s_strTitle;
    static std::string s_strSubNet;
    static std::vector<IPAddrMask> s_vSubNet;
    static int s_nNumberOfThreads;
    static int s_nNewUID;
    static int s_nTimeStamp;
    static int s_nSystem;
    static int s_nSystemFlags;
    static int s_nEvent;
    static int s_nPort;
    static int s_nSqlTick;
    static int s_nCountry;
    static int s_nStartX;
    static int s_nStartY;

private:
    static void Reset();
};

} } // namespace dbsvrt::config
