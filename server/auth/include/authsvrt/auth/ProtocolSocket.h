#pragma once

#include "authsvrt/auth/Server.h"
#include "authsvrt/protocol/ReceiveFraming.h"
#include "authsvrt/protocol/CommandRequest.h"

#include <memory>

namespace authsvrt { namespace netmarble { class CNMSocket; } }
namespace authsvrt { namespace billing { class CBillingSocket; } }
namespace authsvrt { namespace database { class CDB; } }
namespace authsvrt { namespace protocol { struct BILLINGPACKET; class PacketReader; } }

namespace authsvrt { namespace auth {

struct CLogin;
class CCmdServer;

class CGameSocket : public CSocket {
protected:
    using CSocket::CSocket;
    void BeginGameConnection(const std::vector<config::IPAddrMask>& subnets, std::uint32_t timestamp,
                             int country = -1);
    void OnClose() override;
    virtual LONG GetAllAccount();
    virtual bool LookupLogin(const char* account, CLogin& result);
    virtual bool LookupCompanyEntitlement(std::int32_t address, std::uint8_t& type, long& expiry, long& companyId,
                                          std::unique_ptr<database::CDB>& statement);
    virtual void ClearExpiredLogin(const char* account, int uid, int type);
    virtual void WriteLoginLog(int uid, int serverId, int address, int port, int type);
    virtual void WriteLogoutLog(int uid, int serverId, int address, int port, int elapsed, int reason);
    virtual void ApplyLogoutExpiry(int type, int uid, int companyId, int logoutTime, int elapsed, in_addr address);
    virtual void AddPcRoomTime(in_addr address, int elapsed);
    enum class NetmarbleAccountResult : std::uint8_t { Failed = 0, Found = 1, Underage = 7, InsertFailed };
    virtual void LoginNetmarbleAccount(std::uint32_t clientId, const char* account, const char* birth,
                                       in_addr address, std::uint32_t port);
    void CompleteNetmarbleLogin(std::uint32_t clientId, const char* account, in_addr address, std::uint32_t port,
                                NetmarbleAccountResult lookup, long uid, long type);
    virtual void LoginBillingAccount(billing::CBillingSocket& peer, std::uint32_t clientId,
                                     const char* account, const char* birth, in_addr address, std::uint32_t port);
    void CompleteBillingAccount(billing::CBillingSocket& peer, std::uint32_t clientId,
                                const char* account, in_addr address, std::uint32_t port,
                                NetmarbleAccountResult lookup, long uid, long type);
    virtual void ProcessGamePacket(const protocol::AUTHPACKET* packet);

private:
    friend class CServer;
    friend class netmarble::CNMSocket;
    friend class billing::CBillingSocket;
    friend struct PacketJobs;
    struct NetmarbleAccount {
        long age = 0;
        long uid = 0;
        long type = 0;
    };

    void OnCreate() override;
    void OnRead() final;
    void DispatchGamePacket(const protocol::AUTHPACKET* packet);
    void ProcessRelogin(const protocol::AUTHPACKET& packet);
    void ProcessLogout(const protocol::AUTHPACKET& packet);
    void ProcessLogin(const protocol::AUTHPACKET& packet);
    void SetAccountBlocked(std::uint32_t id, std::uint32_t uid, bool blocked);
    void ProcessEvent(protocol::PacketReader& reader);
    void RedeemEventCard(std::uint32_t id, std::int32_t uid, const char* cardId);
    void RegisterEventSponsor(std::uint32_t id, std::int32_t uid, std::int32_t sponsorUid);
    void SendEventReply(std::uint32_t id, std::uint8_t event, std::uint8_t result, std::uint8_t reward);
    void ForwardCopyRequest(protocol::PacketReader& reader);
    void ForwardCopyAnswer(protocol::PacketReader& reader);
    void OnNetmarbleSuccess(std::uint32_t clientId, const char* account, const char* birth,
                            in_addr address, std::uint32_t port, bool useBilling);
    NetmarbleAccountResult ReadNetmarbleAccount(database::CDB& db, const char* account, const char* birth,
                                                bool billing, NetmarbleAccount& result);
    static std::uint8_t NetmarbleLookupReply(NetmarbleAccountResult lookup, const char* account);
    void CompleteBillingLogin(std::uint32_t clientId, std::int32_t uid, in_addr address, std::uint32_t port,
                              std::int32_t type, const protocol::BILLINGPACKET& frame);
    void SendLoginReply(std::uint32_t id, std::uint32_t uid, std::uint8_t result,
                        std::uint8_t type, std::uint32_t expiry, std::uint32_t companyId);
    void SendUserSize(std::uint32_t requestId, std::uint8_t serverId, LONG users, LONG peak);
    void SendAllUserSize(std::uint32_t requestId);
};

class CCmdSocket : public CSocket {
protected:
    using CSocket::CSocket;
    virtual bool LookupLogin(const char* account, CLogin& result);
    virtual void ProcessCommand(const protocol::CommandRequest& request);

private:
    friend class CCmdServer;
    friend struct PacketJobs;
    void OnCreate() override;
    void OnClose() override;
    void OnRead() final;
    void ProcessLine(char* line);
    const char* LoginReply(const char* account, const char* password);
    const char* ChangePasswordReply(const char* account, const char* password);
    void InsertUser(std::uint32_t key, const char* account, const char* password, const char* birth);
    void UpdateLoginType(std::uint32_t key, const char* account, std::uint32_t statement, int value);
    void SetAccountFlag(std::uint32_t key, const char* account, int value, bool deletion);
    const char* RegisterCompanyReply(const char* arguments);
    void DeleteCompany(std::uint32_t key, int companyId);
    enum class CompanyIpUpdate { Register, Append, Replace };
    const char* CompanyIpReply(CompanyIpUpdate update, int companyId, const char* start, const char* end);
    void WriteCommandReply(std::uint32_t key, const char* body);
};

class CCmdServer : public net::CIOServer {
public:
    bool Start();

private:
    net::CIOSocket* CreateSocket(SOCKET socket, const sockaddr_in& address) override;
};

} } // namespace authsvrt::auth
