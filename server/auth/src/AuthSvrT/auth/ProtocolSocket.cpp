#include "authsvrt/auth/ProtocolSocket.h"
#include "authsvrt/auth/Login.h"
#include "authsvrt/auth/PasswordCodec.h"
#include "authsvrt/billing/BillingSocket.h"
#include "authsvrt/netmarble/NMSocket.h"
#include "authsvrt/database/Database.h"
#include "authsvrt/database/DatabaseLogs.h"
#include "authsvrt/database/SqlCatalog.h"
#include "authsvrt/net/IOBuffer.h"
#include "authsvrt/net/PacketJobPool.h"
#include "authsvrt/net/PeerPacketJob.h"
#include "authsvrt/protocol/PacketCodec.h"
#include "authsvrt/system/IOException.h"
#include "authsvrt/system/Log.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <memory>
#include <new>
#if defined(AUTHSVRT_PACKET_POOL_FIXTURE) || defined(AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE)
#include <type_traits>
#endif
#include <ws2tcpip.h>

namespace authsvrt { namespace auth {

#ifdef AUTHSVRT_PACKET_POST_FIXTURE
namespace packet_post_fixture {
bool PostToMissingPort(net::CIOObject* job, int payload);
}
#endif

#ifdef AUTHSVRT_PACKET_POOL_FIXTURE
namespace packet_pool_fixture {
void Observe(bool game, const char* action, const void* job);
}
#endif

namespace {

using protocol::GameReply;

void ReleaseSocket(CSocket* socket)
{
    socket->Release();
}

using SocketReference = std::unique_ptr<CSocket, decltype(&ReleaseSocket)>;

bool IsValidName(const char* account)
{
    const auto* byte = reinterpret_cast<const unsigned char*>(account);
    if (*byte == 0) return false;

    while (*byte != 0) {
        if (!std::isalnum(*byte)) {
            if (*byte < 0xB0 || *byte > 0xC8) return false;
            ++byte;
            if (*byte < 0xA1 || *byte > 0xFE) return false;
        }
        ++byte;
    }
    return true;
}

bool IsValidAdminName(const char* account)
{
    const auto* byte = reinterpret_cast<const unsigned char*>(account);
    // The database statements use a quoted SQL literal for the account.
    if (*byte == 0 || std::strchr(account, '\'') != nullptr) return false;

    while (*byte != 0) {
        if (*byte >= 0x80) {
            if (*++byte == 0) return false;
        } else if (!std::isalnum(*byte) && *byte != '<' && *byte != '>') {
            return false;
        }
        ++byte;
    }
    return true;
}

const char* AdminAccountError(const char* account)
{
    if (!IsValidAdminName(account)) return "-Wrong ID";
    if (std::strlen(account) >= sizeof(CLogin::m_szID)) return "-None ID";
    return nullptr;
}

template<class Socket, class Payload, void (Socket::*Process)(Payload*)>
class PacketJob final : public net::CIOObject {
public:
    static bool Post(Socket& socket, net::CIOBuffer& buffer, Payload* payload)
    {
        static_assert(sizeof(PacketJob) == 0x18, "Game and command packet job size");
        InterlockedIncrement(&CServer::s_nPendingPacket);
        auto* job = pool_.Alloc();
        if (job == nullptr) {
            InterlockedDecrement(&CServer::s_nPendingPacket);
            return false;
        }
#ifdef AUTHSVRT_PACKET_POOL_FIXTURE
        packet_pool_fixture::Observe(std::is_same<Socket, CGameSocket>::value, "allocate", job);
#endif

        job->socket_ = &socket;
        job->buffer_ = &buffer;
        buffer.AddRef();
        socket.AddRef();
        static_assert(sizeof(payload) == sizeof(int), "IOCP packet address must fit in a Win32 completion ID");
        const int completionId = static_cast<int>(reinterpret_cast<ULONG_PTR>(payload));
#ifdef AUTHSVRT_PACKET_POST_FIXTURE
        if (packet_post_fixture::PostToMissingPort(job, completionId)) return true;
#else
        if (job->PostObject(completionId)) return true;
#endif
        job->Finish();
        return false;
    }

private:
    friend class net::PacketJobPool<PacketJob>;

#ifdef AUTHSVRT_SHUTDOWN_LIFETIME_FIXTURE
    static void RecordPoolDrain()
    {
        shutdown_lifetime_fixture::Record(std::is_same<Socket, CGameSocket>::value ?
            "game-packet-pool-drained" : "command-packet-pool-drained");
    }
#endif

#ifdef AUTHSVRT_PACKET_POOL_FIXTURE
    ~PacketJob() override
    {
        packet_pool_fixture::Observe(std::is_same<Socket, CGameSocket>::value, "delete", this);
    }
#endif

    void OnIOCallback(BOOL, DWORD transferred, OVERLAPPED*) override
    {
        (socket_->*Process)(reinterpret_cast<Payload*>(static_cast<ULONG_PTR>(transferred)));
        Finish();
    }

    void Finish()
    {
        socket_->Release();
        buffer_->Release();
        pool_.Free(this);
#ifdef AUTHSVRT_PACKET_POOL_FIXTURE
        packet_pool_fixture::Observe(std::is_same<Socket, CGameSocket>::value, "recycle", this);
#endif
        InterlockedDecrement(&CServer::s_nPendingPacket);
    }

    static net::PacketJobPool<PacketJob> pool_;
    union {
        Socket* socket_;
        PacketJob* next_;
    };
    net::CIOBuffer* buffer_;
};

} // namespace

struct PacketJobs {
    using Billing = net::PeerPacketJob<protocol::BILLINGPACKET, &billing::CBillingSocket::ProcessPeerFrame>;
    using Command = PacketJob<CCmdSocket, char, &CCmdSocket::ProcessLine>;
    using Netmarble = net::PeerPacketJob<protocol::NMPACKET, &netmarble::CNMSocket::ProcessPeerFrame>;
    using Game = PacketJob<CGameSocket, const protocol::AUTHPACKET, &CGameSocket::DispatchGamePacket>;
};

} // namespace auth

// IDA CRT slots 0x43C054, 0x43C06C, 0x43C090 and 0x43C0C8 initialize the
// pools in this order. Keep their definitions in one translation unit.
namespace net {
template<>
PacketJobPool<auth::PacketJobs::Billing> auth::PacketJobs::Billing::pool_{};
}

namespace auth {
namespace {
template<>
net::PacketJobPool<PacketJobs::Command> PacketJobs::Command::pool_{};
}
}

namespace net {
template<>
PacketJobPool<auth::PacketJobs::Netmarble> auth::PacketJobs::Netmarble::pool_{};
}

namespace auth {
namespace {
template<>
net::PacketJobPool<PacketJobs::Game> PacketJobs::Game::pool_{};

} // namespace

void CGameSocket::OnClose()
{
    ClearRegisteredStatus();
    CSocket::OnClose();
    LogoutAll();
    const auto address = PeerAddress();
    char text[INET_ADDRSTRLEN]{};
    InetNtopA(AF_INET, &address, text, sizeof(text));
    system::LOG_NORMAL("close connection %s", text);
}

void CGameSocket::ProcessRelogin(const protocol::AUTHPACKET& packet)
{
    if (packet.size < sizeof(packet)) return;
    const auto* payload = reinterpret_cast<const char*>(&packet) + sizeof(packet);
    protocol::PacketReader reader(payload, packet.size - sizeof(packet));
    std::uint32_t id, uid, address, companyId, expiry;
    std::uint16_t port;
    std::uint8_t type;
    if (!reader.Dword(id) || !reader.Dword(uid) || !reader.Dword(address) ||
        !reader.Word(port) || !reader.Byte(type) || !reader.Dword(companyId) ||
        !reader.Dword(expiry)) return;

    in_addr peer{};
    peer.s_addr = address;
    if ((config::CAuthConfig::s_nSystem & 4U) != 0) {
        ReloginEx(static_cast<std::int32_t>(id), static_cast<std::int32_t>(uid), peer, port, type,
                  static_cast<std::int32_t>(companyId), static_cast<std::int32_t>(expiry));
    } else {
        Relogin(static_cast<std::int32_t>(id), static_cast<std::int32_t>(uid), peer, port, type);
    }
}

bool CGameSocket::LookupLogin(const char* account, CLogin& result)
{
    return result.Get(account);
}

void CGameSocket::WriteLoginLog(int uid, int serverId, int address, int port, int type)
{
    database::LogDatabase(8, 0, uid, 0, serverId, address, port, 0, type);
}

bool CGameSocket::LookupCompanyEntitlement(std::int32_t address, std::uint8_t& type, long& expiry, long& companyId,
                                           std::unique_ptr<database::CDB>& statement)
{
    statement = std::make_unique<database::CDB>();
    statement->Bind(&type);
    statement->Bind(&expiry);
    statement->Bind(&companyId);
    return statement->Execute(database::FindSqlStatement(0x42F4E8)->text, address) && statement->Fetch();
}

void CGameSocket::ClearExpiredLogin(const char* account, int uid, int type)
{
    database::CDB db;
    db.Execute(database::FindSqlStatement(0x42F5C4)->text, type, 0, uid);
    CLogin::Remove(account);
}

void CGameSocket::ProcessLogin(const protocol::AUTHPACKET& packet)
{
    const auto* payload = reinterpret_cast<const char*>(&packet) + sizeof(packet);
    protocol::PacketReader reader(payload, packet.size - sizeof(packet));
    std::uint32_t id, address;
    std::uint16_t port;
    const char* account;
    const char* password;
    if (!reader.Dword(id) || !reader.String(account) || !reader.String(password) ||
        !reader.Dword(address) || !reader.Word(port)) return;

    if ((config::CAuthConfig::s_nSystem & 8U) != 0) {
        protocol::NMPACKET request{};
        if (!protocol::NetmarbleLoginFrame(request, Id(), UserCount(), id, address, port, account, password) ||
            !netmarble::CNMSocket::RequestLogin(request)) {
            SendLoginReply(id, 0, 9, 0, 0, 0);
        }
        return;
    }

    CLogin login{};
    const bool extended = (config::CAuthConfig::s_nSystem & 4U) != 0;
    std::uint8_t result = 1;
    std::uint8_t type = 0;
    long expiry = 0;
    long companyId = 0;
    bool accepted = false;
    if (!LookupLogin(account, login)) {
        result = 2;
        login.m_nUID = 0;
    } else if (extended) {
        if (login.m_nAge < LoginAgeLimit()) result = 7;
        else if ((login.m_nType & 2) != 0) result = 5;
        else if (std::strcmp(login.m_szPWD, password) != 0) result = 3;
        else accepted = true;
    } else if ((login.m_nType & 1) != 0) {
        result = 2;
    } else if ((login.m_nType & 2) != 0) {
        result = 5;
    } else if ((login.m_nType & 4) != 0) {
        result = 8;
    } else {
        const auto ageLimit = LoginAgeLimit();
        if (login.m_nAge < ageLimit && ((login.m_nType & 8) == 0 || ageLimit == 18)) {
            result = 3;
        } else accepted = std::strcmp(login.m_szPWD, password) == 0;
    }

    if (result == 5) {
        system::LOG_NORMAL("'%s(%d)' is blocked", account, static_cast<int>(login.m_nUID));
    }

    in_addr peer{};
    peer.s_addr = address;
    const auto hostAddress = ntohl(address);
    std::unique_ptr<database::CDB> companyStatement;
    if (accepted && extended) {
        if (!SocketOpen()) return;
        const bool company = LookupCompanyEntitlement(static_cast<std::int32_t>(hostAddress), type, expiry,
                                                       companyId, companyStatement);
        const auto now = static_cast<std::int32_t>(std::time(nullptr));
        if (!company || !UseCompanyEntitlement(peer, type, expiry, now, companyId)) {
            companyId = 0;
            type = static_cast<std::uint8_t>(login.m_nType);
            expiry = login.m_nExpTime;
            if ((type & 0x40) != 0 && expiry <= now) {
                type &= 0xBF;
                expiry = 0;
                ClearExpiredLogin(account, login.m_nUID, type);
            }
            accepted = expiry > 0;
            if (!accepted) result = 6;
        }
    }

    if (accepted) {
        const int userType = extended ? type : login.m_nType;
        switch (InsertLogin(static_cast<std::int32_t>(id), login.m_nUID, peer, port, userType,
                            extended, companyId, expiry, account)) {
        case LoginInsert::Closed:
            return;
        case LoginInsert::Duplicate:
            result = 4;
            break;
        case LoginInsert::Inserted:
            if (extended) {
                system::LOG_INFO("[LOGIN] ID:%s, Type:%d, Server:%d", account, userType, static_cast<int>(ServerId()));
            } else if ((userType & 8) != 0) {
                system::LOG_NORMAL("[Login] ID:%s, UID:%d", account, static_cast<int>(login.m_nUID));
            } else {
                system::LOG_INFO("[Login] ID:%s, Type:%d, Server:%d", account, userType, static_cast<int>(ServerId()));
            }
            WriteLoginLog(login.m_nUID, ServerId(), static_cast<std::int32_t>(hostAddress), port,
                          extended ? 0 : login.m_nType);
            break;
        }
    }

    // IDA 0x417B48 releases the company statement after the audit and before the reply.
    companyStatement.reset();
    SendLoginReply(id, static_cast<std::uint32_t>(login.m_nUID), result, type,
                   static_cast<std::uint32_t>(expiry), static_cast<std::uint32_t>(companyId));
}

void CGameSocket::LoginNetmarbleAccount(std::uint32_t clientId, const char* account, const char* birth,
                                       in_addr address, std::uint32_t port)
{
    NetmarbleAccount record;
    database::CDB db;
    const auto lookup = ReadNetmarbleAccount(db, account, birth, false, record);
    CompleteNetmarbleLogin(clientId, account, address, port, lookup, record.uid, record.type);
}

void CGameSocket::LoginBillingAccount(billing::CBillingSocket& peer, std::uint32_t clientId,
                                      const char* account, const char* birth, in_addr address, std::uint32_t port)
{
    NetmarbleAccount record;
    database::CDB db;
    const auto lookup = ReadNetmarbleAccount(db, account, birth, true, record);
    CompleteBillingAccount(peer, clientId, account, address, port, lookup, record.uid, record.type);
}

CGameSocket::NetmarbleAccountResult CGameSocket::ReadNetmarbleAccount(
    database::CDB& db, const char* account, const char* birth, bool billing, NetmarbleAccount& result)
{
    const auto* ageQuery = database::FindSqlStatement(billing ? 0x42D770 : 0x42F68C)->text;
    const auto* findAccount = database::FindSqlStatement(billing ? 0x42D7A8 : 0x42F6B4)->text;
    const auto* insertAccount = database::FindSqlStatement(billing ? 0x42D7EC : 0x42F768)->text;
    db.Bind(&result.age);
    if (!db.Execute(ageQuery, birth) || !db.Fetch()) return NetmarbleAccountResult::Failed;
    if (result.age < LoginAgeLimit()) return NetmarbleAccountResult::Underage;

    for (;;) {
        db.Reset();
        db.Bind(&result.uid);
        db.Bind(&result.type);
        if (db.Execute(findAccount, account) && db.Fetch()) return NetmarbleAccountResult::Found;

        db.Reset();
        if (db.ExecuteInsertUnique(insertAccount, account) != 0) {
            return NetmarbleAccountResult::InsertFailed;
        }
    }
}

void CGameSocket::OnNetmarbleSuccess(std::uint32_t clientId, const char* account, const char* birth,
                                   in_addr address, std::uint32_t port, bool useBilling)
{
    if (!useBilling) {
        LoginNetmarbleAccount(clientId, account, birth, address, port);
        return;
    }
    const auto release = [](billing::CBillingSocket* socket) { socket->Release(); };
    std::unique_ptr<billing::CBillingSocket, decltype(release)> peer(billing::CBillingSocket::AcquirePeer(), release);
    if (peer == nullptr) {
        SendLoginReply(clientId, 0, 9, 0, 0, 0);
        return;
    }
    LoginBillingAccount(*peer, clientId, account, birth, address, port);
}

void CGameSocket::CompleteBillingAccount(billing::CBillingSocket& peer, std::uint32_t clientId,
                                         const char* account, in_addr address, std::uint32_t port,
                                         NetmarbleAccountResult lookup, long uid, long type)
{
    auto result = NetmarbleLookupReply(lookup, account);
    if (lookup == NetmarbleAccountResult::Found) {
        if ((type & 2) != 0) {
            result = 5;
        } else {
            if (peer.RequestLogin(account, {Id(), uid, clientId, address, port, type})) return;
            result = 0;
        }
    }
    SendLoginReply(clientId, 0, result, 0, 0, 0);
}

void CGameSocket::CompleteBillingLogin(std::uint32_t clientId, std::int32_t uid, in_addr address, std::uint32_t port,
                                       std::int32_t type, const protocol::BILLINGPACKET& frame)
{
    switch (InsertLogin(static_cast<std::int32_t>(clientId), uid, address, static_cast<std::int32_t>(port),
                        type, false, 0, 0, frame.userId, frame.session)) {
    case LoginInsert::Closed:
        return;
    case LoginInsert::Duplicate:
        SendLoginReply(clientId, static_cast<std::uint32_t>(uid), 4, 0, 0, 0);
        return;
    case LoginInsert::Inserted:
        SendLoginReply(clientId, static_cast<std::uint32_t>(uid), 1, 0, 0, 0);
        system::LOG_INFO("[Login] ID:%s, Type:%d, Server:%d", frame.userId, type, static_cast<int>(ServerId()));
        WriteLoginLog(uid, ServerId(), static_cast<std::int32_t>(ntohl(address.s_addr)),
                      static_cast<std::int32_t>(port), type);
        return;
    }
}

std::uint8_t CGameSocket::NetmarbleLookupReply(NetmarbleAccountResult lookup, const char* account)
{
    if (lookup == NetmarbleAccountResult::InsertFailed) {
        system::LOG_NORMAL("OnLoginNM() Can't insert for a duplicate ID. (%s)", account);
        return 0;
    }
    return static_cast<std::uint8_t>(lookup);
}

void CGameSocket::CompleteNetmarbleLogin(std::uint32_t clientId, const char* account, in_addr address, std::uint32_t port,
                                        NetmarbleAccountResult lookup, long uid, long type)
{
    auto result = NetmarbleLookupReply(lookup, account);
    if (lookup == NetmarbleAccountResult::Found) {
        if ((type & 2) != 0) {
            result = 5;
        } else {
            switch (InsertLogin(static_cast<std::int32_t>(clientId), uid, address,
                                static_cast<std::int32_t>(port), type, false, 0, 0, account)) {
            case LoginInsert::Closed:
                return;
            case LoginInsert::Duplicate:
                result = 4;
                break;
            case LoginInsert::Inserted:
                system::LOG_INFO("[Login] ID:%s, Type:%d, Server:%d", account, static_cast<int>(type),
                                 static_cast<int>(ServerId()));
                WriteLoginLog(uid, ServerId(), static_cast<std::int32_t>(ntohl(address.s_addr)),
                              static_cast<std::int32_t>(port), type);
                break;
            }
        }
    }
    SendLoginReply(clientId, static_cast<std::uint32_t>(uid), result, 0, 0, 0);
}

void CGameSocket::SendLoginReply(std::uint32_t id, std::uint32_t uid, std::uint8_t result,
                                 std::uint8_t type, std::uint32_t expiry, std::uint32_t companyId)
{
    char bytes[21];
    protocol::PacketWriter writer(bytes, sizeof(bytes));
    writer.Word(sizeof(bytes));
    writer.Byte(static_cast<std::uint8_t>(GameReply::Login));
    writer.Dword(id);
    writer.Dword(uid);
    writer.Byte(result);
    writer.Byte(type);
    writer.Dword(expiry);
    writer.Dword(companyId);
    Write(bytes, sizeof(bytes));
}

void CGameSocket::ProcessLogout(const protocol::AUTHPACKET& packet)
{
    if (packet.size < sizeof(packet)) return;
    const auto* payload = reinterpret_cast<const char*>(&packet) + sizeof(packet);
    protocol::PacketReader reader(payload, packet.size - sizeof(packet));
    std::uint32_t id, uid, address, companyId, loginTime, logoutTime;
    std::uint16_t port;
    std::uint8_t type, reason;
    if (!reader.Dword(id) || !reader.Dword(uid) || !reader.Dword(address) || !reader.Word(port) ||
        !reader.Byte(type) || !reader.Dword(companyId) || !reader.Dword(loginTime) ||
        !reader.Dword(logoutTime) || !reader.Byte(reason)) return;

    const bool extended = (config::CAuthConfig::s_nSystem & 4U) != 0;
    const auto elapsed = static_cast<std::int32_t>(logoutTime - loginTime);
    const auto userId = static_cast<std::int32_t>(uid);
    in_addr peer{};
    peer.s_addr = address;
    if (extended && (type & 0xF0) != 0) {
        ApplyLogoutExpiry(type, userId, static_cast<std::int32_t>(companyId),
                          static_cast<std::int32_t>(logoutTime), elapsed, peer);
    }
    WriteLogoutLog(userId, ServerId(), static_cast<std::int32_t>(ntohl(address)), port, elapsed, reason);
    // Native CLogin::Remove(uid) on the extended branch is a no-op.
    LogoutUser(static_cast<std::int32_t>(id), userId, extended, elapsed);
    if (!extended && (config::CAuthConfig::s_nEvent & 2U) != 0) AddPcRoomTime(peer, elapsed);
}

void CGameSocket::WriteLogoutLog(int uid, int serverId, int address, int port, int elapsed, int reason)
{
    database::LogDatabase(8, 1, uid, 0, serverId, address, port, elapsed, reason);
}

void CGameSocket::ApplyLogoutExpiry(int type, int uid, int companyId, int logoutTime, int elapsed, in_addr address)
{
    database::CDB db;
    int key;
    int limit;
    unsigned long select;
    unsigned long clear;
    unsigned long decrement = 0;
    switch (type) {
    case 0x10:
        key = companyId; limit = logoutTime; select = 0x42F8FC; clear = 0x42F92C;
        break;
    case 0x20:
        key = companyId; limit = elapsed; select = 0x42F96C; clear = 0x42F99C; decrement = 0x42F9DC;
        break;
    case 0x40:
        key = uid; limit = logoutTime; select = 0x42FA1C; clear = 0x42FA4C;
        break;
    case 0x80:
        key = uid; limit = elapsed; select = 0x42FA88; clear = 0x42FAB8; decrement = 0x42FAF4;
        break;
    default:
        return;
    }

    long expiry;
    db.Bind(&expiry);
    if (db.Execute(database::FindSqlStatement(select)->text, key) && db.Fetch()) {
        db.Reset();
        if (expiry <= limit) {
            db.Execute(database::FindSqlStatement(clear)->text, key);
        } else if (decrement != 0) {
            db.Execute(database::FindSqlStatement(decrement)->text, elapsed, key);
        }
    }
    // IDA 0x418679 erases the reservation before releasing the expiry statement.
    if (type == 0x10) RemoveIndexedAddress(address);
}

void CGameSocket::AddPcRoomTime(in_addr address, int elapsed)
{
    database::CDB db;
    long roomId;
    db.Bind(&roomId);
    char ip[INET_ADDRSTRLEN];
    if (InetNtopA(AF_INET, &address, ip, sizeof(ip)) == nullptr) return;
    if (db.Execute(database::FindSqlStatement(0x42F888)->text, ip) && db.Fetch()) {
        db.Reset();
        db.Execute(database::FindSqlStatement(0x42F8B8)->text, elapsed, static_cast<int>(roomId));
    }
}

LONG CGameSocket::GetAllAccount()
{
    database::CDB db;
    long uid;
    db.Bind(&uid);
    const auto address = (config::CAuthConfig::s_nSystem & 8U) != 0 ? 0x42F320 : 0x42F340;
    if (db.Execute(database::FindSqlStatement(address)->text)) db.Fetch();
    return uid;
}

void CGameSocket::SendUserSize(std::uint32_t requestId, std::uint8_t serverId, LONG users, LONG peak)
{
    char bytes[12];
    protocol::PacketWriter writer(bytes, sizeof(bytes));
    writer.Word(sizeof(bytes));
    writer.Byte(static_cast<std::uint8_t>(GameReply::User));
    writer.Dword(requestId);
    writer.Byte(serverId);
    writer.Word(static_cast<std::uint16_t>(users));
    writer.Word(static_cast<std::uint16_t>(peak));
    Write(bytes, sizeof(bytes));
}

void CGameSocket::SendAllUserSize(std::uint32_t requestId)
{
    for (int section = 0; section < 2; ++section) {
        for (int index = 0; index < 16; ++index) {
            LONG users;
            LONG peak;
            const int serverId = section * 100 + index + 1;
            if (!ReadServerCounts(serverId, users, peak) || users < 0) break;
            SendUserSize(requestId, static_cast<std::uint8_t>(serverId), users, peak);
        }
    }

    const auto maxUid = GetAllAccount();
    const auto peak = MaxUserCount();
    const auto users = UserCount();
    char bytes[15];
    protocol::PacketWriter writer(bytes, sizeof(bytes));
    writer.Word(sizeof(bytes));
    writer.Byte(static_cast<std::uint8_t>(GameReply::UserAll));
    writer.Dword(requestId);
    writer.Word(static_cast<std::uint16_t>(users));
    writer.Word(static_cast<std::uint16_t>(peak));
    writer.Dword(static_cast<std::uint32_t>(maxUid));
    Write(bytes, sizeof(bytes));
}

void CGameSocket::OnCreate()
{
    using config::CAuthConfig;
    BeginGameConnection(CAuthConfig::s_vSubNet, static_cast<std::uint32_t>(CAuthConfig::s_nTimeStamp),
                        CAuthConfig::s_nGameCountry);
}

void CGameSocket::BeginGameConnection(const std::vector<config::IPAddrMask>& subnets, std::uint32_t timestamp,
                                      int country)
{
    BeginConnection();
    const auto address = PeerAddress();
    char text[INET_ADDRSTRLEN]{};
    InetNtopA(AF_INET, &address, text, sizeof(text));
    system::LOG_NORMAL("new connection %s", text);
    if (!config::MatchesSubnet(address.s_addr, subnets)) {
        system::LOG_NORMAL("IP %s is restricted", text);
        Close();
    }
    std::uint8_t frame[9];
    const auto size = protocol::WriteGameStartupFrame(frame, timestamp, country);
    Write(reinterpret_cast<const char*>(frame), static_cast<DWORD>(size));
}

void CGameSocket::OnRead()
{
    auto& buffer = *ReadBuffer();
    const char* next = buffer.Data();
    std::size_t remaining = buffer.Size();

    for (;;) {
        std::uint16_t length;
        switch (protocol::InspectAuthFrame(next, remaining, length)) {
        case protocol::FrameState::NeedMore:
            Read(static_cast<DWORD>(remaining));
            return;
        case protocol::FrameState::Invalid:
            Close();
            return;
        case protocol::FrameState::Complete:
            break;
        }
        if (!PacketJobs::Game::Post(*this, buffer, reinterpret_cast<const protocol::AUTHPACKET*>(next))) {
            Close();
            return;
        }
        next += length;
        remaining -= length;
    }
}

void CGameSocket::DispatchGamePacket(const protocol::AUTHPACKET* packet)
{
    constexpr std::uint8_t kServerInfo = 8;
    constexpr std::uint8_t kUserRequest = 5;
    constexpr std::uint8_t kAllUsers = 6;
    constexpr std::uint8_t kRelogin = 3;
    constexpr std::uint8_t kClose = 4;
    constexpr std::uint8_t kClearLogin = 7;
    constexpr std::uint8_t kLogout = 2;
    constexpr std::uint8_t kLogin = 1;
    constexpr std::uint8_t kBlock = 9;
    constexpr std::uint8_t kFree = 10;
    constexpr std::uint8_t kEvent = 11;
    constexpr std::uint8_t kCopyRequest = 12;
    constexpr std::uint8_t kCopyAnswer = 13;
    const auto* payload = reinterpret_cast<const char*>(packet) + sizeof(*packet);
    protocol::PacketReader reader(payload, packet->size - sizeof(*packet));

    if (packet->type == kServerInfo) {
        std::uint16_t serverId;
        std::int32_t info;
        if (reader.Word(serverId) && reader.ByteAsInt(info)) RegisterServer(serverId, info);
    } else if (packet->type == kUserRequest) {
        std::uint32_t requestId;
        std::uint8_t serverId;
        LONG users;
        LONG secondary;
        if (!reader.Dword(requestId) || !reader.Byte(serverId) ||
            !ReadServerCounts(serverId, users, secondary)) return;

        SendUserSize(requestId, serverId, users, secondary);
    } else if (packet->type == kAllUsers) {
        std::uint32_t requestId;
        if (reader.Dword(requestId)) SendAllUserSize(requestId);
    } else if (packet->type == kRelogin) {
        ProcessRelogin(*packet);
    } else if (packet->type == kLogout) {
        ProcessLogout(*packet);
    } else if (packet->type == kLogin) {
        ProcessLogin(*packet);
    } else if (packet->type == kClose) {
        Close();
    } else if (packet->type == kClearLogin) {
        CLogin::Stop();
    } else if (packet->type == kBlock || packet->type == kFree) {
        std::uint32_t id, uid;
        if (reader.Dword(id) && reader.Dword(uid)) SetAccountBlocked(id, uid, packet->type == kBlock);
    } else if (packet->type == kEvent) {
        ProcessEvent(reader);
    } else if (packet->type == kCopyRequest) {
        ForwardCopyRequest(reader);
    } else if (packet->type == kCopyAnswer) {
        ForwardCopyAnswer(reader);
    } else {
        ProcessGamePacket(packet);
    }
}

void CGameSocket::ForwardCopyRequest(protocol::PacketReader& reader)
{
    std::uint32_t clientId, characterId;
    std::uint8_t serverId;
    const char* name;
    const char* newName;
    if (!reader.Dword(clientId) || !reader.Byte(serverId) || !reader.Dword(characterId) ||
        !reader.String(name) || !reader.String(newName)) return;

    SocketReference destination(CServer::ScanSocket(serverId), &ReleaseSocket);
    if (!destination) {
        char reply[8];
        protocol::PacketWriter writer(reply, sizeof(reply));
        writer.Word(sizeof(reply));
        writer.Byte(static_cast<std::uint8_t>(GameReply::AnswerRequestCopy));
        writer.Dword(clientId);
        writer.Byte(5);
        Write(reply, sizeof(reply));
        return;
    }

    constexpr std::size_t prefixSize = sizeof(protocol::AUTHPACKET) + 3 * sizeof(std::uint32_t);
    const auto length = prefixSize + std::strlen(name) + 1 + std::strlen(newName) + 1;
    if (length > net::CIOBuffer::kCapacity) return;

    auto* buffer = net::CIOBuffer::Alloc();
    protocol::PacketWriter writer(buffer->Data(), length);
    writer.Word(static_cast<std::uint16_t>(length));
    writer.Byte(static_cast<std::uint8_t>(GameReply::RequestCopy));
    writer.Dword(static_cast<std::uint32_t>(Id()));
    writer.Dword(clientId);
    writer.Dword(characterId);
    writer.String(name);
    writer.String(newName);
    buffer->SetSize(static_cast<DWORD>(length));
    destination->Write(buffer);
}

void CGameSocket::ForwardCopyAnswer(protocol::PacketReader& reader)
{
    std::uint32_t socketId;
    if (!reader.Dword(socketId)) return;

    SocketReference destination(CServer::FindSocket(static_cast<LONG>(socketId)), &ReleaseSocket);
    if (!destination) return;

    const auto payloadSize = reader.Remaining();
    const void* payload;
    reader.View(payload, payloadSize);
    const auto length = sizeof(protocol::AUTHPACKET) + payloadSize;
    auto* buffer = net::CIOBuffer::Alloc();
    protocol::PacketWriter writer(buffer->Data(), length);
    writer.Word(static_cast<std::uint16_t>(length));
    writer.Byte(static_cast<std::uint8_t>(GameReply::AnswerRequestCopy));
    writer.Bytes(payload, payloadSize);
    buffer->SetSize(static_cast<DWORD>(length));
    destination->Write(buffer);
}

void CGameSocket::ProcessEvent(protocol::PacketReader& reader)
{
    std::uint8_t event;
    std::uint32_t id, uid;
    if (!reader.Byte(event) || !reader.Dword(id) || !reader.Dword(uid)) return;

    switch (event) {
    case 1: {
        const char* cardId;
        if (reader.String(cardId)) RedeemEventCard(id, static_cast<std::int32_t>(uid), cardId);
        break;
    }
    case 3: {
        std::uint32_t sponsorUid;
        if (reader.Dword(sponsorUid)) {
            RegisterEventSponsor(id, static_cast<std::int32_t>(uid), static_cast<std::int32_t>(sponsorUid));
        }
        break;
    }
    }
}

void CGameSocket::RedeemEventCard(std::uint32_t id, std::int32_t uid, const char* cardId)
{
    const auto* selectCard = database::FindSqlStatement(0x42FDD0)->text;
    const auto* useCard = database::FindSqlStatement(0x42FE94)->text;
    const auto queryLength = std::max(std::strlen(selectCard), std::strlen(useCard)) - 2 + std::strlen(cardId);
    if (std::strchr(cardId, '\'') != nullptr || queryLength >= database::CDB::kQueryCapacity) {
        SendEventReply(id, 1, 0, 0);
        return;
    }

    std::uint8_t reward, used;
    long remarks;
    database::CDB db;
    db.Bind(&reward);
    db.Bind(&used);
    if (!db.Execute(selectCard, cardId) || !db.Fetch()) {
        SendEventReply(id, 1, 0, 0);
        return;
    }
    if (used == 1) {
        SendEventReply(id, 1, 1, 0);
        return;
    }

    db.Reset();
    db.Bind(&remarks);
    if (!db.Execute(database::FindSqlStatement(0x42FE20)->text, uid) || !db.Fetch() || remarks >= 5) {
        SendEventReply(id, 1, 2, 0);
        return;
    }

    db.Reset();
    db.Execute(database::FindSqlStatement(0x42FE58)->text, uid);
    db.Reset();
    db.Execute(useCard, cardId);
    SendEventReply(id, 1, 3, reward);
}

void CGameSocket::RegisterEventSponsor(std::uint32_t id, std::int32_t uid, std::int32_t sponsorUid)
{
    std::uint8_t info;
    long count;
    database::CDB db;
    db.Bind(&info);
    if (!db.Execute(database::FindSqlStatement(0x42FED8)->text, uid) || !db.Fetch()) return;
    if ((info & 1) != 0) {
        SendEventReply(id, 3, 1, 4);
        return;
    }

    db.Reset();
    db.Bind(&count);
    if (!db.Execute(database::FindSqlStatement(0x42FF0C)->text, sponsorUid) || !db.Fetch() || count == 0) {
        SendEventReply(id, 3, 1, 5);
        return;
    }

    db.Reset();
    db.Execute(database::FindSqlStatement(0x42FF44)->text, uid);
    db.Reset();
    db.Execute(database::FindSqlStatement(0x42FF7C)->text, sponsorUid);
    SendEventReply(id, 3, 1, 9);
}

void CGameSocket::SendEventReply(std::uint32_t id, std::uint8_t event, std::uint8_t result, std::uint8_t reward)
{
    char bytes[10];
    protocol::PacketWriter writer(bytes, sizeof(bytes));
    writer.Word(sizeof(bytes));
    writer.Byte(static_cast<std::uint8_t>(GameReply::Event));
    writer.Dword(id);
    writer.Byte(event);
    writer.Byte(result);
    writer.Byte(reward);
    Write(bytes, sizeof(bytes));
}

void CGameSocket::SetAccountBlocked(std::uint32_t id, std::uint32_t uid, bool blocked)
{
    const bool netmarble = (config::CAuthConfig::s_nSystem & 8U) != 0;
    const auto update = netmarble ? (blocked ? 0x42FC18 : 0x42FCF0) : (blocked ? 0x42FC88 : 0x42FD60);
    const auto query = netmarble ? (blocked ? 0x42FC54 : 0x42FD2C) : (blocked ? 0x42FCC0 : 0x42FD98);
    const auto accountUid = static_cast<std::int32_t>(uid);
    char account[17]{};
    database::CDB db;
    if (!db.ExecuteNoData(database::FindSqlStatement(update)->text, blocked ? 2 : -3, accountUid)) return;

    database::LogDatabase(8, blocked ? 0x13 : 0x14, accountUid, 0, 0, 0, 0, 0, 0);
    db.Reset();
    const int accountSize = netmarble ? 17 : 13;
    db.Bind(account, accountSize);
    const bool found = db.Execute(database::FindSqlStatement(query)->text, accountUid) && db.Fetch();
    if (found) {
        account[accountSize - 1] = '\0';
        CLogin::Remove(account);
    } else {
        account[0] = '\0';
    }

    constexpr std::size_t headerAndFields = sizeof(protocol::AUTHPACKET) + sizeof(id) + 1 + sizeof(uid);
    char bytes[headerAndFields + sizeof(account)];
    const auto length = static_cast<std::uint16_t>(headerAndFields + std::strlen(account) + 1);
    protocol::PacketWriter writer(bytes, sizeof(bytes));
    writer.Word(length);
    writer.Byte(static_cast<std::uint8_t>(blocked ? GameReply::Block : GameReply::Free));
    writer.Dword(id);
    writer.Byte(found ? 1 : 0);
    writer.Dword(uid);
    writer.String(account);
    Write(bytes, length);
}

void CGameSocket::ProcessGamePacket(const protocol::AUTHPACKET* packet)
{
    if (!system::CIOException::IsEnable()) return;

    const in_addr address = PeerAddress();
    char peer[INET_ADDRSTRLEN]{};
    InetNtopA(AF_INET, &address, peer, sizeof(peer));
    system::ELOG("Invalid packet Type at CSocket::Process %s\n", peer);
    system::ELOG("LogPacket nType(%d) nSize(%d)\n", static_cast<int>(packet->type), static_cast<int>(packet->size));

    // Use the validated frame's payload extent and format each byte as two hex digits.
    const auto* payload = reinterpret_cast<const std::uint8_t*>(packet) + sizeof(*packet);
    std::size_t remaining = std::min<std::size_t>(packet->size - sizeof(*packet), 64);
    constexpr char digits[] = "0123456789abcdef";
    while (remaining != 0) {
        char line[32 * 2 + 8 + 1];
        char* next = line;
        const auto count = std::min<std::size_t>(remaining, 32);
        for (std::size_t index = 0; index < count; ++index) {
            const auto byte = payload[index];
            *next++ = digits[byte >> 4];
            *next++ = digits[byte & 0x0F];
            if ((index & 3) == 3) *next++ = ' ';
        }
        *next = '\0';
        system::ELOG("%p: %s\n", static_cast<const void*>(payload), line);
        payload += count;
        remaining -= count;
    }
}

bool CCmdServer::Start()
{
    return CIOServer::Start(config::CAuthConfig::s_nCmdPort);
}

net::CIOSocket* CCmdServer::CreateSocket(SOCKET socket, const sockaddr_in& address)
{
    return new (std::nothrow) CCmdSocket(socket, address.sin_addr);
}

void CCmdSocket::OnCreate()
{
    BeginConnection();
    const auto address = PeerAddress();
    char text[INET_ADDRSTRLEN]{};
    InetNtopA(AF_INET, &address, text, sizeof(text));
    system::LOG_NORMAL("new command connection %s", text);
    if (!config::MatchesSubnet(address.s_addr, config::CAuthConfig::s_vCmdSubNet)) {
        system::LOG_NORMAL("IP %s is restricted", text);
        Close();
    }
}

void CCmdSocket::OnClose()
{
    CSocket::OnClose();
    const auto address = PeerAddress();
    char text[INET_ADDRSTRLEN]{};
    InetNtopA(AF_INET, &address, text, sizeof(text));
    system::LOG_NORMAL("close command connection %s", text);
}

bool CCmdSocket::LookupLogin(const char* account, CLogin& result)
{
    return result.Get(account);
}

const char* CCmdSocket::LoginReply(const char* account, const char* password)
{
    if (const auto* error = AdminAccountError(account)) return error;
    CLogin login{};
    if (!LookupLogin(account, login)) return "-None ID";
    return std::strcmp(login.m_szPWD, password) == 0 ? "+OK" : "-Wrong PWD";
}

const char* CCmdSocket::ChangePasswordReply(const char* account, const char* password)
{
    if (const auto* error = AdminAccountError(account)) return error;
    return CLogin::ChangePWD(account, password) ? "+OK" : "-None ID";
}

void CCmdSocket::InsertUser(std::uint32_t key, const char* account, const char* password, const char* birth)
{
    const auto accountLength = std::strlen(account);
    if (!IsValidName(account) || accountLength >= sizeof(CLogin::m_szID)) {
        WriteCommandReply(key, "-Wrong ID");
        return;
    }

    const auto passwordLength = std::strlen(password);
    if (passwordLength == 0) {
        WriteCommandReply(key, "-Null PWD");
        return;
    }

    constexpr auto kPasswordCapacity = CLogin::kPasswordCapacity;
    const auto* query = database::FindSqlStatement(0x42DB38)->text;
    const auto queryLength = std::strlen(query) - 4 + accountLength + std::strlen(birth);
    if (passwordLength > kPasswordCapacity || std::strchr(birth, '\'') != nullptr ||
        queryLength >= database::CDB::kQueryCapacity) {
        WriteCommandReply(key, "-Unexpected Err");
        return;
    }

    unsigned char encoded[kPasswordCapacity]{};
    std::memcpy(encoded, password, passwordLength);
    EncodePassword(encoded, passwordLength);
    SQLLEN indicator = static_cast<SQLLEN>(passwordLength);
    database::CDB db;
    db.BindParam(1, SQL_PARAM_INPUT, SQL_C_BINARY, SQL_VARBINARY, kPasswordCapacity, 0,
                 encoded, sizeof(encoded), &indicator);
    const auto result = db.ExecuteInsertUnique(query, account, birth);
    switch (result) {
    case 0: WriteCommandReply(key, "+OK"); break;
    case 1: WriteCommandReply(key, "-Duplicate ID"); break;
    default: WriteCommandReply(key, "-Unexpected Err"); break;
    }
}

void CCmdSocket::UpdateLoginType(std::uint32_t key, const char* account, std::uint32_t statement, int value)
{
    if (const auto* error = AdminAccountError(account)) {
        WriteCommandReply(key, error);
        return;
    }

    database::CDB db;
    const bool updated = db.ExecuteNoData(database::FindSqlStatement(statement)->text, value, account);
    WriteCommandReply(key, updated ? "+OK" : "-None ID");
}

void CCmdSocket::SetAccountFlag(std::uint32_t key, const char* account, int value, bool deletion)
{
    if (const auto* error = AdminAccountError(account)) {
        WriteCommandReply(key, error);
        return;
    }

    const bool enabled = value != 0;
    const std::uint32_t statement = enabled ? (deletion ? 0x42DC18 : 0x42DD18)
                                            : (deletion ? 0x42DC50 : 0x42DD50);
    const int bit = deletion ? 1 : 2;
    database::CDB db;
    if (!db.ExecuteNoData(database::FindSqlStatement(statement)->text, enabled ? bit : ~bit, account)) {
        WriteCommandReply(key, "-None ID");
        return;
    }

    CLogin login{};
    if (login.Get(account)) {
        if (deletion) {
            db.Reset();
            if (enabled) db.ExecuteInsertUnique(database::FindSqlStatement(0x42DC88)->text, login.m_nUID, account);
            else db.ExecuteNoData(database::FindSqlStatement(0x42DCC0)->text, login.m_nUID);
        }
        database::LogDatabase(8, deletion ? 4 : 13, login.m_nUID, 0, 0, value, 0, 0, 0);
    }
    CLogin::Remove(account);
    WriteCommandReply(key, "+OK");
}

const char* CCmdSocket::RegisterCompanyReply(const char* arguments)
{
    int companyId, type, expires;
    if (std::sscanf(arguments, "%d %d %d", &companyId, &type, &expires) != 3) return "-Wrong Data";

    database::CDB db;
    const auto result = db.ExecuteInsertUnique(database::FindSqlStatement(0x42DEA8)->text, companyId, type, expires);
    switch (result) {
    case 0: return "+OK";
    case 1: return "-Duplicate CID";
    default: return "-Unexpected Err";
    }
}

void CCmdSocket::DeleteCompany(std::uint32_t key, int companyId)
{
    database::CDB db;
    if (!db.ExecuteNoData(database::FindSqlStatement(0x42DF1C)->text, companyId)) {
        WriteCommandReply(key, "-Wrong CID");
        return;
    }

    db.Reset();
    db.ExecuteNoData(database::FindSqlStatement(0x42DF40)->text, companyId);
    WriteCommandReply(key, "+OK");
}

const char* CCmdSocket::CompanyIpReply(CompanyIpUpdate update, int companyId, const char* start, const char* end)
{
    // The native parser accepts the legacy Winsock numeric IPv4 forms.
#pragma warning(suppress: 4996)
    const auto startIp = inet_addr(start);
#pragma warning(suppress: 4996)
    const auto endIp = inet_addr(end);
    if (startIp == INADDR_NONE || endIp == INADDR_NONE) return "-Wrong Data";

    long count;
    database::CDB db;
    db.Bind(&count);
    const bool registering = update == CompanyIpUpdate::Register;
    const auto select = registering ? 0x42DF7C : 0x42E000;
    if (!db.Execute(database::FindSqlStatement(select)->text, companyId) || !db.Fetch() || count <= 0) {
        return "-Wrong CID";
    }
    if (update == CompanyIpUpdate::Replace) {
        db.Reset();
        db.ExecuteNoData(database::FindSqlStatement(0x42E030)->text, companyId);
    }

    db.Reset();
    const auto insert = registering ? 0x42DFAC : 0x42E050;
    db.Execute(database::FindSqlStatement(insert)->text, companyId,
               static_cast<std::int32_t>(ntohl(startIp)), static_cast<std::int32_t>(ntohl(endIp)));
    return "+OK";
}

void CCmdSocket::WriteCommandReply(std::uint32_t key, const char* body)
{
    const auto reply = protocol::CommandReply(key, body);
    Write(reply.data(), static_cast<DWORD>(reply.size()));
}

void CCmdSocket::ProcessLine(char* line)
{
    ProcessCommand(protocol::ParseCommand(line));
}

void CCmdSocket::ProcessCommand(const protocol::CommandRequest& request)
{
    std::string body;
    switch (request.command) {
    case protocol::Command::Login:
        body = LoginReply(request.arguments[0], request.arguments[1]);
        break;
    case protocol::Command::InsertUser:
        InsertUser(request.key, request.arguments[0], request.arguments[1], request.arguments[2]);
        return;
    case protocol::Command::ChangePassword:
        body = ChangePasswordReply(request.arguments[0], request.arguments[1]);
        break;
    case protocol::Command::SetDelete:
    case protocol::Command::SetBlock:
        SetAccountFlag(request.key, request.arguments[0], std::atoi(request.arguments[1]),
                       request.command == protocol::Command::SetDelete);
        return;
    case protocol::Command::SetPermit: {
        const bool permit = std::atoi(request.arguments[1]) != 0;
        UpdateLoginType(request.key, request.arguments[0], permit ? 0x42DDB4 : 0x42DDEC, permit ? -5 : 4);
        return;
    }
    case protocol::Command::SetType:
        UpdateLoginType(request.key, request.arguments[0], 0x42DE50, std::atoi(request.arguments[1]));
        return;
    case protocol::Command::RegisterCompany:
        body = RegisterCompanyReply(request.arguments[0]);
        break;
    case protocol::Command::DeleteCompany:
        DeleteCompany(request.key, std::atoi(request.arguments[0]));
        return;
    case protocol::Command::RegisterIp:
        body = CompanyIpReply(CompanyIpUpdate::Register, std::atoi(request.arguments[0]),
                              request.arguments[1], request.arguments[2]);
        break;
    case protocol::Command::ChangeIp: {
        const auto update = std::atoi(request.arguments[0]) != 0 ? CompanyIpUpdate::Append : CompanyIpUpdate::Replace;
        body = CompanyIpReply(update, std::atoi(request.arguments[1]), request.arguments[2], request.arguments[3]);
        break;
    }
    case protocol::Command::Unknown:
        body = "-Wrong Command";
        break;
    case protocol::Command::ResetServer:
        body = ResetServer(std::atoi(request.arguments[0])) ? "1" : "0";
        break;
    case protocol::Command::ServerStatus:
        for (int section = 0; section < 2; ++section) {
            if (section != 0) body += ';';
            for (int index = 0; index < 16; ++index) {
                body += std::to_string(GetUserSize(section, index));
                body += ' ';
            }
        }
        break;
    default:
        OutputDebugStringA("CCmdSocket::Process: unhandled command\n");
        return;
    }
    WriteCommandReply(request.key, body.c_str());
}

void CCmdSocket::OnRead()
{
    auto& buffer = *ReadBuffer();
    char* next = buffer.Data();
    std::size_t remaining = buffer.Size();

    for (;;) {
        char* line;
        switch (protocol::TakeCommandLine(next, remaining, line)) {
        case protocol::FrameState::NeedMore:
            Read(static_cast<DWORD>(remaining));
            return;
        case protocol::FrameState::Invalid:
            Close();
            return;
        case protocol::FrameState::Complete:
            break;
        }
        if (!PacketJobs::Command::Post(*this, buffer, line)) {
            Close();
            return;
        }
    }
}

} } // namespace authsvrt::auth

namespace authsvrt { namespace billing {

void CBillingSocket::OnRead()
{
    auto& buffer = *ReadBuffer();
    const auto* next = buffer.Data();
    DWORD remaining = buffer.Size();
    while (remaining >= sizeof(protocol::BILLINGPACKET)) {
        if (!auth::PacketJobs::Billing::Post(buffer, next)) {
            Close();
            return;
        }
        next += sizeof(protocol::BILLINGPACKET);
        remaining -= sizeof(protocol::BILLINGPACKET);
    }
    Read(remaining);
}

} } // namespace authsvrt::billing

namespace authsvrt { namespace netmarble {

void CNMSocket::OnRead()
{
    auto& buffer = *ReadBuffer();
    const auto* next = buffer.Data();
    DWORD remaining = buffer.Size();
    while (remaining >= sizeof(protocol::NMPACKET)) {
        if (!auth::PacketJobs::Netmarble::Post(buffer, next)) {
            Close();
            return;
        }
        next += sizeof(protocol::NMPACKET);
        remaining -= sizeof(protocol::NMPACKET);
    }
    Read(remaining);
}

} } // namespace authsvrt::netmarble
