#pragma once

#include "authsvrt/net/IOServer.h"
#include "authsvrt/config/AuthConfig.h"

namespace authsvrt { namespace auth {

class CServer;

class CSocket : public net::CIOSocket {
public:
    LONG Id() const { return m_id; }
    static LONG GetUserSize(int section, int index);
    static bool ResetServer(int serverId);
    static LONG UserCount();
    static LONG MaxUserCount();
    static LONG PaidUserCount();
    static LONG MaxPaidUserCount();
    static std::size_t IndexedAddressCount();

protected:
    CSocket(SOCKET socket, in_addr address);
    in_addr PeerAddress() const { return m_address; }
    void BeginConnection();
    void BeginConnection(const std::vector<config::IPAddrMask>& subnets);
    void OnClose() override;
    void RegisterServer(std::uint16_t serverId, std::int32_t infoByte);
    void ClearRegisteredStatus();
    static bool ReadServerCounts(int serverId, LONG& users, LONG& secondary);
    void Relogin(std::int32_t id, std::int32_t uid, in_addr address, std::int32_t port, std::int32_t type);
    void ReloginEx(std::int32_t id, std::int32_t uid, in_addr address, std::int32_t port,
                   std::int32_t type, std::int32_t companyId, std::int32_t expiry);
    void LogoutAll();
    void LogoutUser(std::int32_t id, std::int32_t uid, bool extended, std::int32_t elapsed);
    static void RemoveIndexedAddress(in_addr address);
    LONG ServerId() const;
    LONG LoginAgeLimit() const;
    enum class LoginInsert { Closed, Inserted, Duplicate };
    LoginInsert InsertLogin(std::int32_t id, std::int32_t uid, in_addr address,
                            std::int32_t port, std::int32_t type, bool extended,
                            std::int32_t companyId, std::int32_t expiry,
                            const char* account = nullptr, const char* session = nullptr);
    bool UseCompanyEntitlement(in_addr address, int type, LONG expiry, LONG now, LONG companyId);

private:
    friend class CServer;
    bool InsertRelogin(std::int32_t id, std::int32_t uid, in_addr address, std::int32_t port,
                       std::int32_t type, std::int32_t companyId, std::int32_t expiry);
    void UpdateUserCountsOnInsert();

    struct CLink {
        CLink* next;
        CLink* prev;
    };

    CLink m_link;
    LONG m_serverId;
    LONG m_serverInfoByte;
    LONG m_statusGroup;
    LONG m_statusIndex;
    in_addr m_address;
    LONG m_id;
};

static_assert(sizeof(CSocket) == 0x8C, "CSocket must retain its original Win32 layout");

class CServer : public net::CIOServer {
public:
    bool Start();
    static LONG Size();
    static LONG PendingWrite();
    static LONG PendingPacket();
    static void Shutdown();
    static void BroadcastNotice(int shutdownMinutes, const char* message);
    static volatile LONG s_nPendingPacket;

    // Successful lookups carry a reference for the caller.
    static CSocket* FindSocket(LONG id);
    static CSocket* ScanSocket(LONG serverId);

private:
    friend class CSocket;
    net::CIOSocket* CreateSocket(SOCKET socket, const sockaddr_in& address) override;
    static void Add(CSocket* socket);
    static void Remove(CSocket* socket);
    static CSocket* SocketFromLink(CSocket::CLink* link);
    static CSocket::CLink s_link;
};

} } // namespace authsvrt::auth
