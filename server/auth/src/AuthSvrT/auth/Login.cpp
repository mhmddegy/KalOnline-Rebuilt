#include "authsvrt/auth/Login.h"

#include "authsvrt/auth/PasswordCodec.h"
#include "authsvrt/config/AuthConfig.h"
#include "authsvrt/database/Database.h"
#include "authsvrt/database/SqlCatalog.h"
#include "authsvrt/net/IOObject.h"
#include "authsvrt/system/RWLock.h"

#include <cstring>
#include <map>
#include <memory>

namespace {

struct StrCmp {
    bool operator()(const char* left, const char* right) const
    {
        return std::strcmp(left, right) < 0;
    }
};

typedef std::map<const char*, authsvrt::auth::CLogin*, StrCmp> LoginMap;
LoginMap g_loginMap;
authsvrt::system::CRWLock g_loginLock;

class CLoginObject final : public authsvrt::net::CIOObject {
public:
    ~CLoginObject() override { authsvrt::auth::CLogin::Stop(); }

private:
    void OnTimer(int) override
    {
        authsvrt::auth::CLogin::ExpireCacheTick();
        AddTimer(60000, 0);
    }
};

CLoginObject g_login;

} // namespace

namespace authsvrt { namespace auth {

void CLogin::Start()
{
    if ((config::CAuthConfig::s_nSystem & 8U) == 0) g_login.AddTimer(60000, 0);
}

void CLogin::Stop()
{
    if ((config::CAuthConfig::s_nSystem & 8U) != 0) return;
    g_loginLock.WriteLock();
    for (LoginMap::iterator it = g_loginMap.begin(); it != g_loginMap.end(); ++it) delete it->second;
    g_loginMap.clear();
    g_loginLock.WriteUnlock();
}

bool CLogin::Get(const char* id)
{
    g_loginLock.ReadLock();
    LoginMap::const_iterator cached = g_loginMap.find(id);
    if (cached != g_loginMap.end()) {
        std::memcpy(this, cached->second, sizeof(CLogin));
        g_loginLock.ReadUnlock();
        return true;
    }
    g_loginLock.ReadUnlock();

    long uid = 0;
    long age = 0;
    long expiration = 0;
    unsigned char type = 0;
    char password[20] = {};
    SQLLEN passwordLength = 0;
    database::CDB db;
    db.Bind(&uid);
    db.BindCol(SQL_C_BINARY, password, 17, &passwordLength);
    db.Bind(&age);
    db.Bind(&type);
    db.Bind(&expiration);
    if (!db.Execute(database::FindSqlStatement(0x42F248)->text, id) || !db.Fetch() || passwordLength < 0) return false;

    password[passwordLength] = '\0';
    DecodePassword(reinterpret_cast<unsigned char*>(password), static_cast<std::size_t>(passwordLength));
    std::unique_ptr<CLogin> loaded(new CLogin);
    loaded->m_nUID = uid;
    std::strcpy(loaded->m_szID, id);
    std::strcpy(loaded->m_szPWD, password);
    loaded->m_nAge = age;
    loaded->m_nType = type;
    loaded->m_nExpTime = expiration;
    loaded->m_nLife = 10;
    std::memcpy(this, loaded.get(), sizeof(CLogin));

    g_loginLock.WriteLock();
    const std::pair<LoginMap::iterator, bool> result = g_loginMap.insert(
        std::make_pair(static_cast<const char*>(loaded->m_szID), loaded.get()));
    g_loginLock.WriteUnlock();
    if (result.second) loaded.release();
    return true;
}

#ifdef AUTHSVRT_ODBC_FIXTURE
void CLogin::SeedCacheFixture(const CLogin& entry)
{
    std::unique_ptr<CLogin> loaded(new CLogin(entry));
    g_loginLock.WriteLock();
    const bool added = g_loginMap.emplace(loaded->m_szID, loaded.get()).second;
    g_loginLock.WriteUnlock();
    if (added) loaded.release();
}
#endif

bool CLogin::ChangePWD(const char* id, const char* password)
{
    const std::size_t length = std::strlen(password);
    if (length > kPasswordCapacity) return false;

    unsigned char encoded[kPasswordCapacity]{};
    std::memcpy(encoded, password, length);
    EncodePassword(encoded, length);
    SQLLEN indicator = static_cast<SQLLEN>(length);
    database::CDB db;
    db.BindParam(1, SQL_PARAM_INPUT, SQL_C_BINARY, SQL_VARBINARY, kPasswordCapacity, 0,
                 encoded, sizeof(encoded), &indicator);
    if (!db.ExecuteNoData(database::FindSqlStatement(0x42F2B0)->text, id)) return false;

    g_loginLock.WriteLock();
    LoginMap::iterator cached = g_loginMap.find(id);
    if (cached != g_loginMap.end()) std::strcpy(cached->second->m_szPWD, password);
    g_loginLock.WriteUnlock();
    return true;
}

void CLogin::Remove(const char* id)
{
    g_loginLock.WriteLock();
    LoginMap::iterator found = g_loginMap.find(id);
    if (found != g_loginMap.end()) {
        delete found->second;
        g_loginMap.erase(found);
    }
    g_loginLock.WriteUnlock();
}

void CLogin::Remove(long)
{
    // Native 0x416340 immediately returns.
}

void CLogin::ExpireCacheTick()
{
    g_loginLock.WriteLock();
    LoginMap::iterator it = g_loginMap.begin();
    while (it != g_loginMap.end()) {
        if (--it->second->m_nLife > 0) {
            ++it;
        } else {
            delete it->second;
            it = g_loginMap.erase(it);
        }
    }
    g_loginLock.WriteUnlock();
}

} } // namespace authsvrt::auth
