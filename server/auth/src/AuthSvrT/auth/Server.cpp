#include "authsvrt/auth/Server.h"
#include "authsvrt/auth/ProtocolSocket.h"
#include "authsvrt/billing/BillingSocket.h"
#include "authsvrt/protocol/PacketCodec.h"
#include "authsvrt/system/Log.h"
#include "authsvrt/system/SpinLock.h"

#include <cstddef>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <new>

namespace authsvrt { namespace auth {
namespace {

system::CIOSpinLock g_lock;
std::map<LONG, CSocket*> g_sockets;
volatile LONG g_count = 0;
volatile LONG g_id = 0;

struct CUser {
    CUser(std::int32_t id, std::int32_t uid, in_addr address, std::int32_t port,
          std::int32_t type, std::int32_t companyId, std::int32_t expiry, CSocket& owner)
        : id(id), uid(uid), address(address), port(port), type(type), companyId(companyId), expiry(expiry),
          owner(&owner), account{}, session{}
    {
        owner.AddRef();
    }

    ~CUser() { owner->Release(); }
    CUser(const CUser&) = delete;
    CUser& operator=(const CUser&) = delete;

    std::int32_t id;
    std::int32_t uid;
    in_addr address;
    std::int32_t port;
    std::int32_t type;
    std::int32_t companyId;
    std::int32_t expiry;
    CSocket* owner;
    char account[13];
    char session[33];
};

static_assert(sizeof(CUser) == 0x50 && offsetof(CUser, owner) == 0x1C, "native CUser layout");

std::mutex g_userLock;
std::map<std::int32_t, std::unique_ptr<CUser>> g_users;
volatile LONG g_maxUsers = 0;
volatile LONG g_paidUsers = 0;
volatile LONG g_maxPaidUsers = 0;
std::mutex g_ipLock;
// The native index borrows these pointers and ordinary game close leaves its entries intact.
std::map<unsigned long, CSocket*> g_ipIndex;

struct SERVERSTATUS {
    volatile LONG users = -1;
    volatile LONG secondary = -1;
};

// The seventeenth entry in each section is separate from the visible slots.
SERVERSTATUS g_status[2][17];
static_assert(sizeof(SERVERSTATUS) == 8 && sizeof(g_status[0]) == 0x88, "native status table layout");

bool LocateStatus(int serverId, int& section, int& index)
{
    if (serverId < 1) return false;
    section = (serverId - 1) / 100;
    index = (serverId - 1) % 100;
    return section < 2 && index < 16;
}

void ClearNegative(volatile LONG& count)
{
    LONG value = count;
    while (value < 0) {
        const LONG current = InterlockedCompareExchange(&count, 0, value);
        if (current == value) return;
        value = current;
    }
}

class SocketListLock {
public:
    SocketListLock() { g_lock.Enter(); }
    ~SocketListLock() { g_lock.Leave(); }
    SocketListLock(const SocketListLock&) = delete;
    SocketListLock& operator=(const SocketListLock&) = delete;
};

} // namespace

CSocket::CLink CServer::s_link{&CServer::s_link, &CServer::s_link};
volatile LONG CServer::s_nPendingPacket = 0;

bool CServer::Start()
{
    return CIOServer::Start(config::CAuthConfig::s_nPort);
}

net::CIOSocket* CServer::CreateSocket(SOCKET socket, const sockaddr_in& address)
{
    return new (std::nothrow) CGameSocket(socket, address.sin_addr);
}

LONG CServer::PendingPacket()
{
    return s_nPendingPacket;
}

CSocket::CSocket(SOCKET socket, in_addr address)
    : CIOSocket(socket), m_link{}, m_serverId(0), m_serverInfoByte(0), m_statusGroup(1),
      m_statusIndex(16), m_address(address), m_id(InterlockedIncrement(&g_id))
{
}

void CSocket::BeginConnection()
{
    CServer::Add(this);
    CIOSocket::OnCreate();
}

void CSocket::BeginConnection(const std::vector<config::IPAddrMask>& subnets)
{
    BeginConnection();
    if (!config::MatchesSubnet(m_address.s_addr, subnets)) Close();
}

void CSocket::OnClose()
{
    CServer::Remove(this);
}

LONG CSocket::UserCount()
{
    std::lock_guard<std::mutex> guard(g_userLock);
    return static_cast<LONG>(g_users.size());
}

LONG CSocket::MaxUserCount()
{
    return g_maxUsers;
}

LONG CSocket::PaidUserCount() { return g_paidUsers; }
LONG CSocket::MaxPaidUserCount() { return g_maxPaidUsers; }

std::size_t CSocket::IndexedAddressCount()
{
    std::lock_guard<std::mutex> guard(g_ipLock);
    return g_ipIndex.size();
}

void CSocket::Relogin(std::int32_t id, std::int32_t uid, in_addr address, std::int32_t port, std::int32_t type)
{
    std::lock_guard<std::mutex> guard(g_userLock);
    if (!SocketOpen()) return;
    InsertRelogin(id, uid, address, port, type, 0, 0);
}

void CSocket::ReloginEx(std::int32_t id, std::int32_t uid, in_addr address, std::int32_t port,
                        std::int32_t type, std::int32_t companyId, std::int32_t expiry)
{
    {
        std::lock_guard<std::mutex> guard(g_userLock);
        if (!SocketOpen()) return;
        if (InsertRelogin(id, uid, address, port, type, companyId, expiry) && (type & 0xF0) != 0) {
            const LONG count = InterlockedIncrement(&g_paidUsers);
            if (g_maxPaidUsers < count) g_maxPaidUsers = count;
        }
    }

    if ((type & 0x10) != 0) {
        std::lock_guard<std::mutex> guard(g_ipLock);
        const auto key = ntohl(address.s_addr);
        if (!g_ipIndex.emplace(key, this).second) {
#pragma warning(suppress : 4996) // IDA 0x418FF9 uses inet_ntoa.
            system::LOG_ERR("CSocket::ReloginEx() Can't insert IPMap. IP:%s(%X)", inet_ntoa(address), static_cast<unsigned>(key));
        }
    }
}

bool CSocket::InsertRelogin(std::int32_t id, std::int32_t uid, in_addr address, std::int32_t port,
                            std::int32_t type, std::int32_t companyId, std::int32_t expiry)
{
    auto user = std::make_unique<CUser>(id, uid, address, port, type, companyId, expiry, *this);
    const auto insertion = g_users.emplace(uid, nullptr);
    if (!insertion.second) {
        const CUser& old = *insertion.first->second;
        // IDA 0x418C7F and 0x418E77 start the shared-buffer conversions in this order.
#pragma warning(push)
#pragma warning(disable : 4996)
        const char* serverIp = inet_ntoa(old.owner->PeerAddress());
        const char* oldIp = inet_ntoa(old.address);
        const char* newIp = inet_ntoa(address);
#pragma warning(pop)
        system::LOG_NORMAL("Same User Relogin (UID %d) (New IP %s %d) (Old IP %s %d) is playing at Server %s",
                           uid, newIp, port, oldIp, old.port, serverIp);
        return false;
    }

    insertion.first->second = std::move(user);
    UpdateUserCountsOnInsert();
    return true;
}

void CSocket::UpdateUserCountsOnInsert()
{
    SocketListLock statusGuard;
    auto& status = g_status[m_statusGroup][m_statusIndex];
    const LONG count = InterlockedIncrement(&status.users);
    if (status.secondary < count) status.secondary = count;
    const auto total = static_cast<LONG>(g_users.size());
    if (g_maxUsers < total) g_maxUsers = total;
}

void CSocket::LogoutAll()
{
    std::lock_guard<std::mutex> guard(g_userLock);
    for (auto position = g_users.begin(); position != g_users.end();) {
        if (position->second->owner == this) {
            position->second.reset();
            position = g_users.erase(position);
        } else {
            ++position;
        }
    }
}

LONG CSocket::ServerId() const
{
    SocketListLock guard;
    return m_serverId;
}

LONG CSocket::LoginAgeLimit() const
{
    SocketListLock guard;
    return m_serverInfoByte;
}

CSocket::LoginInsert CSocket::InsertLogin(std::int32_t id, std::int32_t uid, in_addr address,
                                          std::int32_t port, std::int32_t type, bool extended,
                                          std::int32_t companyId, std::int32_t expiry,
                                          const char* account, const char* session)
{
    std::unique_ptr<CUser> candidate;
    std::unique_ptr<CUser> displaced;
    {
        std::lock_guard<std::mutex> guard(g_userLock);
        if (!SocketOpen()) return LoginInsert::Closed;
        candidate = std::make_unique<CUser>(id, uid, address, port, type, companyId, expiry, *this);
        if (account != nullptr && session != nullptr) {
            std::strncpy(candidate->account, account, sizeof(candidate->account) - 1);
            std::strncpy(candidate->session, session, sizeof(candidate->session) - 1);
        }

        const auto insertion = g_users.emplace(uid, nullptr);
        if (insertion.second) {
            insertion.first->second = std::move(candidate);
            UpdateUserCountsOnInsert();
            if (extended && (type & 0xF0) != 0) {
                const LONG count = InterlockedIncrement(&g_paidUsers);
                if (g_maxPaidUsers < count) g_maxPaidUsers = count;
            }
            return LoginInsert::Inserted;
        }

        displaced = std::move(insertion.first->second);
        g_users.erase(insertion.first);
        SocketListLock statusGuard;
        // Native duplicate login debits the requesting socket's slot.
        InterlockedDecrement(&g_status[m_statusGroup][m_statusIndex].users);
        if (extended && (displaced->type & 0xF0) != 0) InterlockedDecrement(&g_paidUsers);
    }

    if (account != nullptr) {
        // The native login paths format all three addresses in this order.
#pragma warning(push)
#pragma warning(disable : 4996) // Keep inet_ntoa's shared string buffer for parity.
        const char* serverIp = inet_ntoa(displaced->owner->PeerAddress());
        const char* oldIp = inet_ntoa(displaced->address);
        const char* newIp = inet_ntoa(address);
#pragma warning(pop)
        const char* format = extended
            ? "Same User (Name %s) (UID %d) (New IP %s %d) (Old IP %s %d) is playing at Server %s"
            : "Same User (Name '%s') (UID %d) (New IP %s %d) (Old IP %s %d) is playing at Server %s";
        system::LOG_NORMAL(format, account, uid, newIp, port, oldIp, displaced->port, serverIp);
    }
    char bytes[7];
    protocol::PacketWriter writer(bytes, sizeof(bytes));
    writer.Word(sizeof(bytes));
    writer.Byte(static_cast<std::uint8_t>(protocol::GameReply::Kickout));
    writer.Dword(static_cast<std::uint32_t>(displaced->id));
    displaced->owner->Write(bytes, sizeof(bytes));
    return LoginInsert::Duplicate;
}

bool CSocket::UseCompanyEntitlement(in_addr address, int type, LONG expiry, LONG now, LONG companyId)
{
    const auto key = ntohl(address.s_addr);
    std::lock_guard<std::mutex> guard(g_ipLock);
    if ((type & 0x10) != 0 && g_ipIndex.find(key) != g_ipIndex.end()) {
#pragma warning(suppress : 4996) // IDA 0x417652 uses inet_ntoa.
        system::LOG_NORMAL("CSocket::LoginEx() Occupied IP(%s), CID:%d", inet_ntoa(address), static_cast<int>(companyId));
        return false;
    }
    if ((type & 0x20) != 0 && expiry > 0) return true;
    if ((type & 0x10) == 0 || expiry <= now) return false;
    if (!g_ipIndex.emplace(key, this).second) {
#pragma warning(suppress : 4996) // IDA 0x4176E2 uses inet_ntoa.
        system::LOG_ERR("CSocket::LoginEx() Can't insert IPMap. IP:%s(%X)", inet_ntoa(address), static_cast<unsigned>(key));
    }
    return true;
}

void CSocket::RemoveIndexedAddress(in_addr address)
{
    std::lock_guard<std::mutex> guard(g_ipLock);
    g_ipIndex.erase(ntohl(address.s_addr));
}

void CSocket::LogoutUser(std::int32_t id, std::int32_t uid, bool extended, std::int32_t elapsed)
{
    std::lock_guard<std::mutex> guard(g_userLock);
    const auto found = g_users.find(uid);
    if (found == g_users.end() || found->second->id != id || found->second->owner != this) return;

    const auto type = found->second->type;
    if (extended && (type & 0xF0) != 0) InterlockedDecrement(&g_paidUsers);
    if (!extended && (type & 8) != 0) {
        // IDA 0x4183F2 writes the normal log before submitting Billing GAMEEND.
        system::LOG_NORMAL("[Logout] UID:%d, Time:%d, Server:%d", uid, elapsed, static_cast<int>(ServerId()));
    }
    if (!extended && (config::CAuthConfig::s_nSystem & 0x88U) == 0x88U) {
        billing::CBillingSocket::GameEnd(found->second->session, found->second->account, found->second->address);
    }
    found->second.reset();
    g_users.erase(found);

    SocketListLock statusGuard;
    InterlockedDecrement(&g_status[m_statusGroup][m_statusIndex].users);
}

LONG CSocket::GetUserSize(int section, int index)
{
    return g_status[section][index].users;
}

bool CSocket::ReadServerCounts(int serverId, LONG& users, LONG& secondary)
{
    int section;
    int index;
    if (!LocateStatus(serverId, section, index)) return false;
    users = g_status[section][index].users;
    secondary = g_status[section][index].secondary;
    return true;
}

bool CSocket::ResetServer(int serverId)
{
    int section;
    int index;
    if (!LocateStatus(serverId, section, index)) return false;
    auto& status = g_status[section][index];
    ClearNegative(status.users);
    ClearNegative(status.secondary);
    return true;
}

void CSocket::RegisterServer(std::uint16_t serverId, std::int32_t infoByte)
{
    SocketListLock guard;
    m_serverInfoByte = infoByte;
    int section;
    int index;
    if (!LocateStatus(serverId, section, index)) return;
    m_serverId = serverId;
    m_statusGroup = section;
    m_statusIndex = index;
    auto& status = g_status[section][index];
    status.users = 0;
    status.secondary = 0;
}

void CSocket::ClearRegisteredStatus()
{
    SocketListLock guard;
    auto& status = g_status[m_statusGroup][m_statusIndex];
    status.users = 0;
    status.secondary = 0;
}

CSocket* CServer::SocketFromLink(CSocket::CLink* link)
{
    static_assert(offsetof(CSocket, m_link) == 0x6C, "CSocket link offset");
    return reinterpret_cast<CSocket*>(reinterpret_cast<char*>(link) - offsetof(CSocket, m_link));
}

void CServer::Add(CSocket* socket)
{
    SocketListLock guard;
    g_sockets.emplace(socket->m_id, socket);
    auto& link = socket->m_link;
    link.prev = s_link.prev;
    link.next = &s_link;
    s_link.prev->next = &link;
    s_link.prev = &link;
    ++g_count;
}

void CServer::Remove(CSocket* socket)
{
    SocketListLock guard;
    auto& link = socket->m_link;
    if (link.next == nullptr) return;
    link.next->prev = link.prev;
    link.prev->next = link.next;
    link.next = link.prev = nullptr;
    --g_count;
    g_sockets.erase(socket->m_id);
}

LONG CServer::Size()
{
    return g_count;
}

LONG CServer::PendingWrite()
{
    SocketListLock guard;
    LONG pending = 0;
    for (auto* link = s_link.next; link != &s_link; link = link->next) {
        pending = SocketFromLink(link)->PendingWrite();
    }
    return pending;
}

void CServer::BroadcastNotice(int shutdownMinutes, const char* message)
{
    // Packed AuthServer 0x415460 writes opcode 12 with format "ds" to registered peers.
    char frame[sizeof(protocol::AUTHPACKET) + sizeof(std::uint32_t) + 512];
    const auto size = sizeof(protocol::AUTHPACKET) + sizeof(std::uint32_t) + std::strlen(message) + 1;
    if (size > sizeof(frame)) return;
    protocol::PacketWriter writer(frame, size);
    writer.Word(static_cast<std::uint16_t>(size));
    writer.Byte(static_cast<std::uint8_t>(protocol::GameReply::Notice));
    writer.Dword(static_cast<std::uint32_t>(shutdownMinutes));
    writer.String(message);

    SocketListLock guard;
    for (const auto& entry : g_sockets) {
        if (entry.second->m_serverId > 0) entry.second->Write(frame, static_cast<DWORD>(size));
    }
}

CSocket* CServer::FindSocket(LONG id)
{
    SocketListLock guard;
    auto found = g_sockets.find(id);
    if (found == g_sockets.end()) return nullptr;
    found->second->AddRef();
    return found->second;
}

CSocket* CServer::ScanSocket(LONG serverId)
{
    SocketListLock guard;
    for (const auto& entry : g_sockets) {
        if (entry.second->m_serverId == serverId) {
            entry.second->AddRef();
            return entry.second;
        }
    }
    return nullptr;
}

void CServer::Shutdown()
{
    for (;;) {
        CSocket* socket;
        {
            SocketListLock guard;
            if (s_link.next == &s_link) return;
            socket = SocketFromLink(s_link.next);
            socket->AddRef();
        }
        socket->Close();
        socket->Release();
    }
}

} } // namespace authsvrt::auth
