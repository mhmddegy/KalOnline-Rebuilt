#include "authsvrt/config/AuthConfig.h"

#include "authsvrt/config/Config.h"
#include "authsvrt/gui/GuiApp.h"

#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <string>
#ifndef _WINSOCK_DEPRECATED_NO_WARNINGS
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#endif
#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>

namespace {

unsigned long UpdateCrc(unsigned long& crc, const unsigned char* data, int length)
{
    if (data == nullptr) {
        crc = 0xFFFFFFFFUL;
        return ~crc;
    }
    for (int index = 0; index < length; ++index) {
        crc ^= data[index];
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc >> 1) ^ ((crc & 1UL) != 0 ? 0xEDB88320UL : 0UL);
        }
    }
    return ~crc;
}

unsigned int ParseBitIndex(const char* text)
{
    while (std::isspace(static_cast<unsigned char>(*text))) ++text;
    const bool negative = *text == '-';
    if (negative || *text == '+') ++text;

    // The native CRT accumulates decimal digits in a 32-bit register without saturation.
    unsigned int index = 0;
    while (*text >= '0' && *text <= '9') {
        index = index * 10U + static_cast<unsigned int>(*text - '0');
        ++text;
    }
    return (negative ? 0U - index : index) & 31U;
}

unsigned int ParseBitList(const char* text)
{
    unsigned int flags = 0;
    while (true) {
        text += std::strspn(text, " ,");
        if (*text == '\0') return flags;
        const unsigned int bit = ParseBitIndex(text);
        flags |= 1U << bit;
        text += std::strcspn(text, " ,");
    }
}

void ReadSubnets(
    const authsvrt::config::CConfig& config,
    const char* key,
    std::vector<authsvrt::config::IPAddrMask>& output)
{
    std::vector<std::vector<std::string> > rows;
    if (!config.GetListRows(key, rows)) return;
    output.reserve(rows.size());
    for (std::vector<std::vector<std::string> >::const_iterator row = rows.begin(); row != rows.end(); ++row) {
        const char* addressText = row->size() > 0 ? (*row)[0].c_str() : "";
        const char* maskText = row->size() > 1 ? (*row)[1].c_str() : "";
        const unsigned long address = inet_addr(addressText);
        const unsigned long mask = inet_addr(maskText);
        const authsvrt::config::IPAddrMask item = { address & mask, mask };
        output.push_back(item);
    }
}

bool ValidateAdapterKey(const char* text)
{
    IP_ADAPTER_INFO adapters[4] = {};
    IP_ADAPTER_INFO* first = adapters;
    ULONG bytes = sizeof(adapters);
    DWORD status = GetAdaptersInfo(first, &bytes);
    std::unique_ptr<IP_ADAPTER_INFO[]> expanded;
    // The IDA build stops at 0x4015BE on overflow. Retry with the size Windows requests.
    if (status == ERROR_BUFFER_OVERFLOW && bytes > sizeof(adapters)) {
        const auto count = 1 + (bytes - 1) / sizeof(IP_ADAPTER_INFO);
        expanded.reset(new (std::nothrow) IP_ADAPTER_INFO[count]);
        if (!expanded) return false;
        first = expanded.get();
        status = GetAdaptersInfo(first, &bytes);
    }
    if (status != ERROR_SUCCESS) return false;

    const unsigned long expected = std::strtoul(text, nullptr, 16);
    static const unsigned char seed[] = "sjpark@inixsoft.co.kr";
    for (const IP_ADAPTER_INFO* adapter = first; adapter != nullptr; adapter = adapter->Next) {
        unsigned long crc = 0;
        UpdateCrc(crc, nullptr, 0);
        UpdateCrc(crc, seed, 21);
        const unsigned long actual = UpdateCrc(crc, adapter->Address, static_cast<int>(adapter->AddressLength));
        if (actual != expected) return true;
    }
    return false;
}

} // namespace

namespace authsvrt { namespace config {

std::atomic<int> CAuthConfig::s_nNumberOfThreads{0};
long CAuthConfig::s_nTimeStamp = 0;
std::string CAuthConfig::s_strODBC;
std::string CAuthConfig::s_strMailServer;
std::string CAuthConfig::s_strMailFrom;
std::string CAuthConfig::s_strMailTo;
int CAuthConfig::s_nPort = 0;
int CAuthConfig::s_nCmdPort = 0;
int CAuthConfig::s_nGameCountry = -1;
unsigned int CAuthConfig::s_nEvent = 0;
unsigned int CAuthConfig::s_nSystem = 0;
std::vector<IPAddrMask> CAuthConfig::s_vSubNet;
std::vector<IPAddrMask> CAuthConfig::s_vCmdSubNet;
std::string CAuthConfig::s_strNMAuthSvr;
int CAuthConfig::s_nNMAuthPort = 0;
int CAuthConfig::s_nNMGameCode = 0;
int CAuthConfig::s_nNMServerCode = 0;
std::string CAuthConfig::s_strBillingSvr;
int CAuthConfig::s_nBillingPort = 0;
std::string CAuthConfig::s_strBillingCCode;
unsigned int CAuthConfig::s_nBillingGameNo = 0;

bool CAuthConfig::Open()
{
    return ReadSettings(true);
}

#ifdef AUTHSVRT_ODBC_FIXTURE
bool CAuthConfig::OpenFixture()
{
    return ReadSettings(false);
}
#endif

bool CAuthConfig::ReadSettings(bool validateAdapter)
{
    CConfig config;
    if (!config.Open("AuthConfig.txt")) return false;

    SYSTEM_INFO systemInfo = {};
    GetSystemInfo(&systemInfo);
    s_nNumberOfThreads = config.GetInt("NumberOfThreads", 2 * static_cast<int>(systemInfo.dwNumberOfProcessors));
    s_nTimeStamp = CConfig::GetTimeStamp();
    s_strODBC = config.Get("ODBC", "KAL");
    s_strMailServer = config.Get("MailServer");
    s_strMailFrom = config.Get("MailFrom");
    s_strMailTo = config.Get("MailTo");
    s_nPort = config.GetInt("Port", 50001);
    s_nCmdPort = config.GetInt("CmdPort", 50002);
    s_nGameCountry = config.Get("Country", nullptr) == nullptr
        ? -1
        : static_cast<std::uint8_t>(config.GetInt("Country"));

    const char* title = config.Get("Title");
    if (*title != '\0') {
        const auto caption = std::string(title) + " on port " + std::to_string(s_nPort);
        SetWindowTextA(authsvrt::gui::MainWindow(), caption.c_str());
    }

    s_nEvent |= ParseBitList(config.Get("Event", ""));
    s_nSystem |= ParseBitList(config.Get("System", ""));
    ReadSubnets(config, "SubNet", s_vSubNet);
    ReadSubnets(config, "CmdSubNet", s_vCmdSubNet);

    s_strNMAuthSvr = config.Get("NMAuthSvr");
    s_nNMAuthPort = config.GetInt("NMAuthPort");
    s_nNMGameCode = config.GetInt("NMGameCode");
    s_nNMServerCode = config.GetInt("NMServerCode");
    s_strBillingSvr = config.Get("BillingServer");
    s_nBillingPort = config.GetInt("BillingPort");
    s_strBillingCCode = config.Get("BillingCCode", "inix");
    s_nBillingGameNo = static_cast<unsigned int>(config.GetInt("BillingGameNo", 1));

    if ((s_nSystem & 8U) != 0) {
        EnableMenuItem(GetMenu(authsvrt::gui::MainWindow()), authsvrt::gui::IDM_CLEAR_LOGIN,
                       MF_BYCOMMAND | MF_GRAYED);
    }

    return !validateAdapter || ValidateAdapterKey(config.Get("Key"));
}

void CAuthConfig::Close()
{
    // The native function at 0x4016E0 is empty.
}

} } // namespace authsvrt::config
