#pragma once

#include <cstddef>

namespace authsvrt { namespace auth {

struct CLogin {
    static constexpr std::size_t kPasswordCapacity = 16;

    long m_nUID;
    char m_szID[13];
    char m_szPWD[19];
    long m_nAge;
    long m_nType;
    long m_nExpTime;
    long m_nLife;

    static void Start();
    static void Stop();
#ifdef AUTHSVRT_ODBC_FIXTURE
    static void SeedCacheFixture(const CLogin& entry);
#endif
    bool Get(const char* id);
    static bool ChangePWD(const char* id, const char* password);
    static void Remove(const char* id);
    static void Remove(long uid);

    // Called by CLoginObject::OnTimer once the CIOObject timer is connected.
    static void ExpireCacheTick();
};

static_assert(sizeof(CLogin) == 52, "CLogin must retain its original Win32 layout");
static_assert(offsetof(CLogin, m_szID) == 0x04, "CLogin ID offset mismatch");
static_assert(offsetof(CLogin, m_szPWD) == 0x11, "CLogin password offset mismatch");
static_assert(offsetof(CLogin, m_nAge) == 0x24, "CLogin age offset mismatch");
static_assert(offsetof(CLogin, m_nType) == 0x28, "CLogin type offset mismatch");
static_assert(offsetof(CLogin, m_nExpTime) == 0x2C, "CLogin expiry offset mismatch");
static_assert(offsetof(CLogin, m_nLife) == 0x30, "CLogin cache-life offset mismatch");

} } // namespace authsvrt::auth
