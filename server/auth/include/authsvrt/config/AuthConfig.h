#pragma once

#include <atomic>

#include <string>
#include <vector>

namespace authsvrt { namespace config {

struct IPAddrMask {
    unsigned long address;
    unsigned long mask;
};

inline bool MatchesSubnet(unsigned long address, const std::vector<IPAddrMask>& subnets)
{
    if (subnets.empty()) return true;
    for (const auto& range : subnets) {
        if ((address & range.mask) == range.address) return true;
    }
    return false;
}

class CAuthConfig {
public:
    static bool Open();
#ifdef AUTHSVRT_ODBC_FIXTURE
    static bool OpenFixture();
#endif
    static void Close();

    static std::atomic<int> s_nNumberOfThreads;
    static long s_nTimeStamp;
    static std::string s_strODBC;
    static std::string s_strMailServer;
    static std::string s_strMailFrom;
    static std::string s_strMailTo;
    static int s_nPort;
    static int s_nCmdPort;
    static int s_nGameCountry; // -1 selects the IDA build's version-1 greeting.
    static unsigned int s_nEvent;
    static unsigned int s_nSystem;
    static std::vector<IPAddrMask> s_vSubNet;
    static std::vector<IPAddrMask> s_vCmdSubNet;
    static std::string s_strNMAuthSvr;
    static int s_nNMAuthPort;
    static int s_nNMGameCode;
    static int s_nNMServerCode;
    static std::string s_strBillingSvr;
    static int s_nBillingPort;
    static std::string s_strBillingCCode;
    static unsigned int s_nBillingGameNo;

private:
    static bool ReadSettings(bool validateAdapter);
};

} } // namespace authsvrt::config
