#include "authsvrt/billing/BillingLogin.h"
#include "authsvrt/config/AuthConfig.h"
#include "authsvrt/net/IOObject.h"

#include <cstdlib>
#include <cwctype>
#include <map>
#include <mutex>
#include <objbase.h>
#include <string>

namespace authsvrt { namespace billing {

namespace session_api {
#ifdef AUTHSVRT_BILLING_SESSION_FIXTURE
HRESULT CoCreateGuid(GUID* guid);
int StringFromGUID2(REFGUID guid, wchar_t* text, int capacity);
#else
using ::CoCreateGuid;
using ::StringFromGUID2;
#endif
}

namespace {

constexpr DWORD kSweepPeriod = 5000;

struct Entry {
    CBillingLogin::Pending request;
    DWORD deadline;
    bool hasDeadline;
};

std::map<std::string, Entry> g_pending;
std::mutex g_pendingLock;

class CBillingLoginObject final : public net::CIOObject {
public:
    ~CBillingLoginObject() override
    {
        // Native 0x4039BC clears pending logins during CRT teardown.
        if ((config::CAuthConfig::s_nSystem & 0x88U) != 0x88U) return;
        std::lock_guard<std::mutex> guard(g_pendingLock);
        g_pending.clear();
#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
        shutdown_lifetime_fixture::Record("billing-timer-cleared");
#endif
    }

private:
    void OnTimer(int) override
    {
        {
            std::lock_guard<std::mutex> guard(g_pendingLock);
            for (auto it = g_pending.begin(); it != g_pending.end();) {
                const auto& entry = it->second;
                if (entry.hasDeadline && static_cast<LONG>(entry.deadline - GetTickCount()) <= 0) {
                    it = g_pending.erase(it);
                } else {
                    ++it;
                }
            }
        }
        AddTimer(kSweepPeriod, 0);
    }
};

CBillingLoginObject g_timer;

bool CreateSession(char (&session)[33])
{
    GUID guid;
    if (FAILED(session_api::CoCreateGuid(&guid))) return false;
    wchar_t text[39];
    if (session_api::StringFromGUID2(guid, text, ARRAYSIZE(text)) != ARRAYSIZE(text)) return false;
    auto* output = session;
    for (const wchar_t* character = text; *character != L'\0'; ++character) {
        if (std::iswalnum(*character)) std::wctomb(output++, *character);
    }
    // The native routine terminates the 32 hexadecimal digits at offset 0x20.
    session[32] = '\0';
    return true;
}

} // namespace

void CBillingLogin::Start(unsigned int systemFlags)
{
    if ((systemFlags & 0x88U) == 0x88U) g_timer.AddTimer(kSweepPeriod, 0);
}

CBillingLogin::QueueResult CBillingLogin::Queue(const char* account, const Pending& login,
                                               char (&session)[33], const DWORD* deadline)
{
    std::lock_guard<std::mutex> guard(g_pendingLock);
    // The active IDA insertion leaves the deadline unwritten. Keep that
    // unknown state separate from any timestamp supplied to the sweep.
    const Entry entry{login, deadline ? *deadline : 0, deadline != nullptr};
    const auto insertion = g_pending.emplace(account, entry);
    if (!insertion.second) return QueueResult::Duplicate;
    if (CreateSession(session)) return QueueResult::Queued;
    g_pending.erase(insertion.first);
    return QueueResult::SessionError;
}

bool CBillingLogin::Take(const char* account, Pending& login)
{
    std::lock_guard<std::mutex> guard(g_pendingLock);
    const auto it = g_pending.find(account);
    if (it == g_pending.end()) return false;
    login = it->second.request;
    g_pending.erase(it);
    return true;
}

} } // namespace authsvrt::billing
