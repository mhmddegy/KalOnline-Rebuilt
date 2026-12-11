#include "authsvrt/net/IOServer.h"
#include "authsvrt/config/AuthConfig.h"
#include "authsvrt/auth/Server.h"
#include "authsvrt/auth/ProtocolSocket.h"
#include "authsvrt/protocol/ReceiveFraming.h"
#include "authsvrt/protocol/PacketCodec.h"
#include "authsvrt/netmarble/NMSocket.h"
#include "authsvrt/billing/BillingSocket.h"
#include "authsvrt/config/Config.h"
#include "authsvrt/gui/GuiApp.h"
#include "authsvrt/gui/ScreenBuffer.h"
#include "authsvrt/system/IOException.h"
#include "authsvrt/system/Log.h"
#include "authsvrt/compat/Des.h"
#include "authsvrt/database/SqlCatalog.h"
#include "authsvrt/database/Database.h"
#include "authsvrt/auth/PasswordCodec.h"
#include "authsvrt/auth/Login.h"
#include "authsvrt/net/IOObject.h"
#include "authsvrt/net/IOBuffer.h"
#include "authsvrt/system/RWLock.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <windows.h>

namespace {

int failures = 0;

struct LockThreadContext {
    authsvrt::system::CRWLock* lock;
    HANDLE acquired;
};

DWORD WINAPI AcquireWriter(void* parameter)
{
    LockThreadContext* context = static_cast<LockThreadContext*>(parameter);
    context->lock->WriteLock();
    SetEvent(context->acquired);
    context->lock->WriteUnlock();
    return 0;
}

DWORD WINAPI AcquireReader(void* parameter)
{
    LockThreadContext* context = static_cast<LockThreadContext*>(parameter);
    context->lock->ReadLock();
    SetEvent(context->acquired);
    context->lock->ReadUnlock();
    return 0;
}

void Check(bool condition, const char* message)
{
    if (condition) return;
    std::fprintf(stderr, "FAILED: %s\n", message);
    ++failures;
}

struct TimerObservation {
    HANDLE destroyed;
    volatile LONG calls = 0;
    volatile LONG id = -1;
};

void CheckBufferPool()
{
    using authsvrt::net::CIOBuffer;

    CIOBuffer* original[4];
    for (auto& buffer : original) buffer = CIOBuffer::Alloc();
    original[0]->AddRef();
    original[0]->SetSize(8000);
    original[0]->Data()[7999] = 'A';
    original[0]->Release();
    Check(original[0]->Size() == 8000 && original[0]->Data()[7999] == 'A',
          "a retained buffer stays live after one owner releases");

    for (auto* buffer : original) buffer->Release();
    CIOBuffer* reused[4];
    for (int i = 0; i < 4; ++i) {
        reused[i] = CIOBuffer::Alloc();
        Check(reused[i] == original[3 - i] && reused[i]->Size() == 0,
              "pool cursors select the native slot and allocation resets the size");
    }
    const bool retainedPayload = reused[3] == original[0] && reused[3]->Data()[7999] == 'A';
    Check(retainedPayload, "reusing a pooled block preserves its payload bytes");

    for (int i = 0; i < 3; ++i) reused[i]->Release();
    CIOBuffer::FreeAll();
    Check(reused[3]->Data()[7999] == 'A', "pool cleanup leaves checked-out buffers alive");
    reused[3]->Release();
    CIOBuffer::FreeAll();
}

void CheckPacketCodec()
{
    using authsvrt::protocol::PacketReader;
    using authsvrt::protocol::PacketWriter;
    const std::uint8_t expected[]{0x80, 0x34, 0xF2, 0x78, 0x56, 0x34, 0x12,
        8, 7, 6, 5, 4, 3, 2, 1, 'a', 0, 0, 0xFE, 0xFD};
    const std::uint8_t raw[]{0xFE, 0xFD};
    std::uint8_t packet[sizeof(expected)]{};
    PacketWriter writer(packet, sizeof(packet));
    Check(writer.Byte(0x80) && writer.Word(0xF234) && writer.Dword(0x12345678) &&
          writer.Qword(0x0102030405060708ULL) && writer.String("a") && writer.String(nullptr) &&
          writer.Bytes(raw, sizeof(raw)) && !writer.Byte(1) &&
          std::memcmp(packet, expected, sizeof(expected)) == 0,
          "codec writes the recovered little-endian fields, terminated strings and raw bytes");

    PacketReader reader(expected, sizeof(expected));
    std::int32_t signedByte = 0;
    std::uint32_t word = 0;
    std::uint32_t dword = 0;
    std::uint64_t qword = 0;
    const char* string = nullptr;
    char copied[1] = {'x'};
    const void* view = nullptr;
    Check(reader.ByteAsInt(signedByte) && signedByte == -128 &&
          reader.WordAsUInt(word) && word == 0xF234 &&
          reader.Dword(dword) && dword == 0x12345678 &&
          reader.Qword(qword) && qword == 0x0102030405060708ULL &&
          reader.String(string) && std::strcmp(string, "a") == 0 &&
          reader.CopyString(copied, sizeof(copied)) && copied[0] == '\0' &&
          reader.View(view, sizeof(raw)) && view == expected + sizeof(expected) - sizeof(raw) &&
          reader.Remaining() == 0,
          "codec reads widening, string copy, and borrowed raw data with the correct widths");

    const char truncated[]{'a', 'b', 'c'};
    PacketReader scan(truncated, sizeof(truncated));
    char shortString[2]{};
    Check(!scan.Dword(dword) && dword == 0x12345678 &&
          !scan.String(string) && scan.Remaining() == sizeof(truncated),
          "truncated numeric and strict-string fields leave cursor and output unchanged");
    Check(scan.ScanCopyString(shortString, sizeof(shortString)) &&
          std::strcmp(shortString, "a") == 0 && scan.Remaining() == 1 &&
          *scan.ScanString(1) == '\0' && scan.Remaining() == 0,
          "scanner truncates copied strings and returns the empty sentinel after consuming its bound");
}

void CheckCommandRequest()
{
    using namespace authsvrt::protocol;
    char spaces[] = "0x2A   REGISTERIP 7  192.0.2.2";
    const auto ip = ParseCommand(spaces);
    Check(ip.key == 42 && ip.command == Command::RegisterIp &&
          std::strcmp(ip.arguments[0], "7") == 0 && *ip.arguments[1] == '\0' &&
          std::strcmp(ip.arguments[2], "192.0.2.2") == 0,
          "command parser consumes one argument separator and preserves empty fields");
    char company[] = "0000000F registerco Test Company";
    const auto name = ParseCommand(company);
    Check(name.key == 15 && name.command == Command::RegisterCompany &&
          std::strcmp(name.arguments[0], "Test Company") == 0,
          "command parser preserves unsplit company name");
    char reset[] = "42 resetserver 7 ignored";
    const auto matched = ParseCommand(reset);
    char uppercase[] = "42 ResetServer 7";
    char missing[] = "2A settype";
    const auto noArgs = ParseCommand(missing);
    Check(matched.command == Command::ResetServer && std::strcmp(matched.arguments[0], "7") == 0 &&
          ParseCommand(uppercase).command == Command::Unknown && noArgs.command == Command::SetType &&
          *noArgs.arguments[0] == '\0' && *noArgs.arguments[1] == '\0',
          "case-sensitive reset truncates its token and missing arguments remain empty");
}

void CheckReceiveFraming()
{
    using namespace authsvrt::protocol;
    const char packets[] = {4, 0, 5, 9, 3, 0, 7};
    std::uint16_t size = 0;
    Check(InspectAuthFrame(packets, 1, size) == FrameState::NeedMore &&
          InspectAuthFrame(packets, 3, size) == FrameState::NeedMore,
          "game framing retains partial length and body");
    Check(InspectAuthFrame(packets, sizeof(packets), size) == FrameState::Complete && size == 4,
          "game frame length includes its header");
    Check(InspectAuthFrame(packets + size, sizeof(packets) - size, size) == FrameState::Complete && size == 3,
          "game framing starts the next coalesced packet at the correct offset");
    const char invalid[] = {0, 0, 0};
    const char oversized[] = {0x41, 0x1F, 0};
    Check(InspectAuthFrame(invalid, sizeof(invalid), size) == FrameState::Invalid &&
          InspectAuthFrame(oversized, sizeof(oversized), size) == FrameState::Invalid,
          "game framing rejects lengths outside the storage bounds");

    const std::uint8_t startup[] = {8, 0, 0, 1, 0x78, 0x56, 0x34, 0x12};
    const std::uint8_t countryStartup[] = {9, 0, 0, 2, 0x78, 0x56, 0x34, 0x12, 2};
    std::uint8_t greeting[9];
    Check(WriteGameStartupFrame(greeting, 0x12345678, -1) == sizeof(startup) &&
          std::memcmp(greeting, startup, sizeof(startup)) == 0, "game startup frame encodes original bd bytes");
    Check(WriteGameStartupFrame(greeting, 0x12345678, 2) == sizeof(countryStartup) &&
          std::memcmp(greeting, countryStartup, sizeof(countryStartup)) == 0,
          "game startup frame encodes packed reference bdb bytes");

    char stream[] = "\nfirst\r\nsecond\rtail";
    char* next = stream;
    char* line = nullptr;
    std::size_t available = sizeof(stream) - 1;
    Check(TakeCommandLine(next, available, line) == FrameState::Complete &&
          std::strcmp(line, "first") == 0 &&
          TakeCommandLine(next, available, line) == FrameState::Complete &&
          std::strcmp(line, "second") == 0 &&
          TakeCommandLine(next, available, line) == FrameState::NeedMore && available == 4 &&
          std::memcmp(next, "tail", 4) == 0,
          "command framing consumes CR and leading LF and retains its partial suffix");
    char full[authsvrt::net::CIOBuffer::kCapacity];
    std::memset(full, 'x', sizeof(full));
    next = full;
    available = sizeof(full);
    Check(TakeCommandLine(next, available, line) == FrameState::Invalid,
          "a full unterminated command triggers the native close decision");
}

class TimerProbe final : public authsvrt::net::CIOObject {
public:
    explicit TimerProbe(TimerObservation& observation) : observation_(observation) {}
    ~TimerProbe() override { SetEvent(observation_.destroyed); }

private:
    void OnTimer(int id) override
    {
        InterlockedExchange(&observation_.id, id);
        InterlockedIncrement(&observation_.calls);
        if (id == 42) AddTimer(0, 43);
    }

    TimerObservation& observation_;
};

DWORD WINAPI RunWaitThread(void*)
{
    authsvrt::net::CIOSocket::WaitThread();
    return 0;
}

struct ListenerObservation {
    HANDLE released;
    HANDLE received;
    volatile LONG factoryCalls = 0;
    volatile LONG payloadSeen = 0;
    volatile LONG id = 0;
};

sockaddr_in LoopbackEndpoint(SOCKET listener)
{
    sockaddr_in address{};
    int size = sizeof(address);
    if (getsockname(listener, reinterpret_cast<sockaddr*>(&address), &size) == 0) {
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    }
    return address;
}

class ListenerConnection final : public authsvrt::auth::CSocket {
public:
    ListenerConnection(SOCKET socket, in_addr address, ListenerObservation& observation, bool restricted)
        : CSocket(socket, address), observation_(observation), restricted_(restricted) {}

private:
    ~ListenerConnection() override { SetEvent(observation_.released); }

    void OnCreate() override
    {
        if (restricted_) {
            BeginConnection({{htonl(0x0A000000UL), htonl(0xFF000000UL)}});
        } else {
            BeginConnection({});
        }
    }

    void OnRead() override
    {
        if (ReadBuffer()->Size() == 1 && ReadBuffer()->Data()[0] == 'x') {
            InterlockedIncrement(&observation_.payloadSeen);
        }
        InterlockedExchange(&observation_.id, Id());
        SetEvent(observation_.received);
    }

    ListenerObservation& observation_;
    bool restricted_;
};

class ListenerProbe final : public authsvrt::net::CIOServer {
public:
    explicit ListenerProbe(ListenerObservation& observation) : observation_(observation) {}

    sockaddr_in Endpoint()
    {
        return LoopbackEndpoint(ListeningSocket());
    }

private:
    authsvrt::net::CIOSocket* CreateSocket(SOCKET socket, const sockaddr_in& address) override
    {
        const LONG attempt = InterlockedIncrement(&observation_.factoryCalls);
        if (attempt == 1) return nullptr;
        return new ListenerConnection(socket, address.sin_addr, observation_, attempt == 3);
    }

    ListenerObservation& observation_;
};

void CheckListener()
{
    using authsvrt::auth::CServer;
    using authsvrt::net::CIOSocket;
    using authsvrt::config::MatchesSubnet;
    const std::vector<authsvrt::config::IPAddrMask> masked{
        {htonl(0x0A000000UL), htonl(0xFF000000UL)},
        {htonl(0xC0A80100UL), htonl(0xFFFFFF00UL)}};
    Check(MatchesSubnet(htonl(0x01020304UL), {}) &&
          MatchesSubnet(htonl(0xC0A801A5UL), masked) &&
          !MatchesSubnet(htonl(0xC0A802A5UL), masked),
          "subnet predicate handles empty, matching and nonmatching masks in network order");

    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for listener test");
        return;
    }

    ListenerObservation observation{CreateEventA(nullptr, TRUE, FALSE, nullptr),
                                    CreateEventA(nullptr, TRUE, FALSE, nullptr)};
    {
        ListenerProbe listener(observation);
        if (CIOSocket::CreateIOThread(2)) {
            if (listener.Start(0)) {
                HANDLE thread = CreateThread(nullptr, 0, RunWaitThread, nullptr, 0, nullptr);
                if (thread != nullptr) {
                    const sockaddr_in endpoint = listener.Endpoint();
                    for (int attempt = 0; attempt < 3; ++attempt) {
                        const SOCKET peer = socket(AF_INET, SOCK_STREAM, 0);
                        if (peer == INVALID_SOCKET) {
                            Check(false, "listener test peer is created");
                            break;
                        }
                        const DWORD timeout = 3000;
                        setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
                        if (connect(peer, reinterpret_cast<const sockaddr*>(&endpoint), sizeof(endpoint)) == 0) {
                            char byte;
                            if (attempt != 1) {
                                const int received = recv(peer, &byte, 1, 0);
                                const bool closed = received == 0 ||
                                    (received == SOCKET_ERROR && WSAGetLastError() == WSAECONNRESET);
                                Check(closed && observation.factoryCalls == attempt + 1,
                                      "peer sees a close after factory or subnet rejection");
                                if (attempt == 2) {
                                    Check(WaitForSingleObject(observation.released, timeout) == WAIT_OBJECT_0 &&
                                          CServer::Size() == 0,
                                          "subnet rejection removes the socket and drains the posted receive");
                                }
                            } else {
                                const bool received = send(peer, "x", 1, 0) == 1 &&
                                    WaitForSingleObject(observation.received, timeout) == WAIT_OBJECT_0;
                                Check(received && observation.payloadSeen == 1,
                                      "listener associates the accepted socket before reading");
                                auto* found = CServer::FindSocket(observation.id);
                                auto* scanned = CServer::ScanSocket(0);
                                Check(found != nullptr && found == scanned && CServer::Size() == 1,
                                      "registry finds the accepted connection by id and server id");
                                CServer::Shutdown();
                                auto* afterClose = CServer::FindSocket(observation.id);
                                Check(CServer::Size() == 0 && afterClose == nullptr &&
                                      WaitForSingleObject(observation.released, 0) == WAIT_TIMEOUT,
                                      "shutdown removes the connection while lookup references retain it");
                                if (afterClose != nullptr) afterClose->Release();
                                if (scanned != nullptr) scanned->Release();
                                if (found != nullptr) found->Release();
                                Check(WaitForSingleObject(observation.released, timeout) == WAIT_OBJECT_0,
                                      "last reference destroys the closed connection");
                                ResetEvent(observation.released);
                            }
                        } else {
                            Check(false, "peer connects to the listener's loopback port");
                        }
                        closesocket(peer);
                    }
                    listener.Stop();
                    CIOSocket::CloseIOThread();
                    if (WaitForSingleObject(thread, 3000) != WAIT_OBJECT_0) {
                        std::fputs("FAILED: listener wait thread did not stop\n", stderr);
                        ExitProcess(1);
                    }
                    CloseHandle(thread);
                } else {
                    Check(false, "listener wait thread starts");
                    listener.Stop();
                    CIOSocket::CloseIOThread();
                    CIOSocket::WaitThread();
                }
            } else {
                Check(false, "listener starts on an ephemeral port");
                CIOSocket::CloseIOThread();
                CIOSocket::WaitThread();
            }
        } else {
            Check(false, "completion workers start for listener test");
        }
    }
    CloseHandle(observation.released);
    CloseHandle(observation.received);
    WSACleanup();
}

struct ReceiveObservation {
    HANDLE ready;
    HANDLE destroyed;
    volatile LONG verified = 0;
    volatile LONG closed = 0;
    volatile LONG pending = 0;
    bool exerciseWrite = false;
};

constexpr DWORD kWritePayloadSize = 8050;
constexpr char kWriteTail[] = "end";

class ReceiveProbe final : public authsvrt::net::CIOSocket {
public:
    ReceiveProbe(SOCKET socket, ReceiveObservation& observation)
        : CIOSocket(socket), observation_(observation) {}

private:
    ~ReceiveProbe() override
    {
        if (retained_ != nullptr) retained_->Release();
        SetEvent(observation_.destroyed);
    }

    void OnRead() override
    {
        auto* buffer = ReadBuffer();
        if (buffer->Size() < 3) {
            Read(buffer->Size());
            return;
        }

        if (stage_ == 0 && std::memcmp(buffer->Data(), "abc", 3) == 0) {
            retained_ = buffer;
            retained_->AddRef();
        } else if (stage_ == 1 && buffer != retained_ &&
                   std::memcmp(retained_->Data(), "abc", 3) == 0 &&
                   std::memcmp(buffer->Data(), "bcd", 3) == 0) {
            retained_->Release();
            retained_ = nullptr;
            exclusive_ = buffer;
        } else if (stage_ == 2 && buffer == exclusive_ &&
                   std::memcmp(buffer->Data(), "cde", 3) == 0) {
            // The exclusive buffer kept its address after the in-place move.
        } else {
            SetEvent(observation_.ready);
            Close();
            return;
        }

        ++stage_;
        if (stage_ == 3 && observation_.exerciseWrite) {
            char payload[kWritePayloadSize];
            for (DWORD i = 0; i < kWritePayloadSize; ++i) payload[i] = static_cast<char>('A' + i % 26);
            Write(payload, kWritePayloadSize);
            Write(kWriteTail, sizeof(kWriteTail) - 1);
            // A single IO worker cannot take a send completion until OnRead returns.
            InterlockedExchange(&observation_.pending, PendingWrite());
        }
        Read(2);
        InterlockedIncrement(&observation_.verified);
        SetEvent(observation_.ready);
    }

    void OnClose() override { InterlockedIncrement(&observation_.closed); }

    ReceiveObservation& observation_;
    authsvrt::net::CIOBuffer* retained_ = nullptr;
    authsvrt::net::CIOBuffer* exclusive_ = nullptr;
    int stage_ = 0;
};

SOCKET OpenLoopbackPair(SOCKET& peer)
{
    const SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    peer = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in endpoint{};
    endpoint.sin_family = AF_INET;
    endpoint.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int length = sizeof(endpoint);
    auto* address = reinterpret_cast<sockaddr*>(&endpoint);
    SOCKET accepted = INVALID_SOCKET;
    if (listener != INVALID_SOCKET && peer != INVALID_SOCKET &&
        bind(listener, address, sizeof(endpoint)) == 0 &&
        getsockname(listener, address, &length) == 0 &&
        listen(listener, 1) == 0 &&
        connect(peer, address, length) == 0) {
        accepted = accept(listener, nullptr, nullptr);
    }
    if (listener != INVALID_SOCKET) closesocket(listener);
    return accepted;
}

class FixtureCommandSocket final : public authsvrt::auth::CCmdSocket {
public:
    FixtureCommandSocket(SOCKET socket, in_addr address, HANDLE destroyed)
        : CCmdSocket(socket, address), destroyed_(destroyed) {}

private:
    ~FixtureCommandSocket() override { SetEvent(destroyed_); }

    HANDLE destroyed_;
};

class FixtureGameSocket final : public authsvrt::auth::CGameSocket {
public:
    FixtureGameSocket(SOCKET socket, HANDLE destroyed) : CGameSocket(socket, in_addr{}), destroyed_(destroyed) {}

private:
    ~FixtureGameSocket() override { SetEvent(destroyed_); }
    HANDLE destroyed_;
};

void CheckGameEvents(SOCKET peer)
{
    using authsvrt::database::CDB;
    using authsvrt::protocol::PacketWriter;
    const auto sendEvent = [peer](std::uint8_t subtype, std::uint32_t id, std::uint32_t uid,
                                  const void* tail, std::size_t tailSize) {
        char packet[64];
        const auto length = static_cast<std::uint16_t>(12 + tailSize);
        PacketWriter writer(packet, sizeof(packet));
        writer.Word(length);
        writer.Byte(11);
        writer.Byte(subtype);
        writer.Dword(id);
        writer.Dword(uid);
        if (tailSize != 0 && !writer.Bytes(tail, tailSize)) return false;
        return send(peer, packet, length, 0) == length;
    };
    const auto receive = [peer](const char* expected, int size) {
        char bytes[12];
        int offset = 0;
        while (offset < size) {
            const int count = recv(peer, bytes + offset, size - offset, 0);
            if (count <= 0) return false;
            offset += count;
        }
        return std::memcmp(bytes, expected, size) == 0;
    };
    const auto reply = [&receive](char id, char event, char result, char reward) {
        const char expected[] = {10, 0, 7, id, 0, 0, 0, event, result, reward};
        return receive(expected, sizeof(expected));
    };
    const auto redeem = [&sendEvent, &reply](char id, std::uint32_t uid, const char* card, char result, char reward) {
        return sendEvent(1, id, uid, card, std::strlen(card) + 1) && reply(id, 1, result, reward);
    };
    const auto scalar = [](const char* sql) {
        long result;
        CDB db;
        db.Bind(&result);
        return db.Execute(sql) && db.Fetch() ? result : -1L;
    };

    Check(redeem(1, 8100, "MissingCard", 0, 0) &&
          redeem(2, 8100, "UsedCard", 1, 0) &&
          redeem(3, 8102, "FreshCard", 2, 0) &&
          redeem(4, 8999, "FreshCard", 2, 0),
          "Event card replies distinguish missing card, used card and unavailable redemption allowance");
    Check(redeem(5, 8100, "FreshCard", 3, 12) &&
          redeem(6, 8100, "FreshCard", 1, 0) &&
          scalar("SELECT Remark FROM dbo.NMLogin WHERE UID = 8100") == 5 &&
          scalar("SELECT Used FROM dbo.EventCardId WHERE CardId = 'FreshCard'") == 1,
          "Event redemption increments Remark, marks the card used and returns the stored reward");
    Check(redeem(7, 8103, "WriteErrorCard", 3, 27) &&
          scalar("SELECT Remark FROM dbo.NMLogin WHERE UID = 8103") == 0 &&
          scalar("SELECT Used FROM dbo.EventCardId WHERE CardId = 'WriteErrorCard'") == 1,
          "Event redemption consumes the card and returns success after a failed Remark update");

    const char missingSponsor[] = {0x27, 0x23, 0, 0}; // UID 8999
    const std::uint8_t sponsor[] = {0xA5, 0x1F, 0, 0}; // UID 8101
    Check(sendEvent(3, 8, 8100, missingSponsor, sizeof(missingSponsor)) && reply(8, 3, 1, 5) &&
          sendEvent(3, 9, 8100, sponsor, sizeof(sponsor)) && reply(9, 3, 1, 9) &&
          sendEvent(3, 10, 8100, sponsor, sizeof(sponsor)) && reply(10, 3, 1, 4) &&
          scalar("SELECT Info FROM dbo.NMLogin WHERE UID = 8100") == 3 &&
          scalar("SELECT Temp FROM dbo.NMLogin WHERE UID = 8101") == 9,
          "Event sponsor replies cover missing sponsor, success and repeated registration");
    const char userQuery[] = {8, 0, 5, 1, 0, 0, 0, 116};
    const char userCount[] = {12, 0, 2, 1, 0, 0, 0, 116, 1, 0, 1, 0};
    const char incompleteCard[] = {'A'};
    Check(sendEvent(3, 11, 8999, sponsor, sizeof(sponsor)) &&
          sendEvent(2, 12, 8100, nullptr, 0) &&
          sendEvent(1, 13, 8100, incompleteCard, sizeof(incompleteCard)) &&
          send(peer, userQuery, sizeof(userQuery), 0) == sizeof(userQuery) &&
          receive(userCount, sizeof(userCount)),
          "missing Event recipient, unsupported subtype and incomplete card payload are silent");
}

void CheckGameBlockFree(bool netmarble)
{
    using authsvrt::auth::CLogin;
    using authsvrt::auth::CSocket;
    using authsvrt::database::CDB;
    using authsvrt::net::CIOSocket;
    using authsvrt::protocol::PacketWriter;
    auto& flags = authsvrt::config::CAuthConfig::s_nSystem;
    const auto savedFlags = flags;
    flags = netmarble ? 8U : 0U;

    SOCKET peer;
    const SOCKET accepted = OpenLoopbackPair(peer);
    if (accepted != INVALID_SOCKET && CIOSocket::CreateIOThread(1)) {
        const DWORD timeout = 3000;
        setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        const HANDLE destroyed = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        auto* game = new FixtureGameSocket(accepted, destroyed);
        game->Initialize();
        const auto readExact = [peer](char* bytes, int size) {
            while (size > 0) {
                const int count = recv(peer, bytes, size, 0);
                if (count <= 0) return false;
                bytes += count;
                size -= count;
            }
            return true;
        };
        const auto sendFlag = [peer](std::uint8_t opcode, std::uint32_t requestId, std::uint32_t uid) {
            char bytes[11];
            PacketWriter writer(bytes, sizeof(bytes));
            writer.Word(sizeof(bytes));
            writer.Byte(opcode);
            writer.Dword(requestId);
            writer.Dword(uid);
            return send(peer, bytes, sizeof(bytes), 0) == sizeof(bytes);
        };
        const auto reply = [&readExact](char opcode, char requestId, char found, char uidLo, const char* account) {
            char expected[29]{0, 0, opcode, requestId, 0, 0, 0, found, uidLo, 0x1F, 0, 0};
            const auto len = std::strlen(account) + 1;
            const auto size = static_cast<int>(12 + len);
            expected[0] = static_cast<char>(size);
            std::memcpy(expected + 12, account, len);
            char bytes[sizeof(expected)];
            return readExact(bytes, size) && std::memcmp(bytes, expected, size) == 0;
        };
        const auto readType = [](const char* sql) {
            long type;
            CDB db;
            db.Bind(&type);
            return db.Execute(sql) && db.Fetch() ? type : -1L;
        };
        const char* loginSql = "SELECT [Type] FROM dbo.Login WHERE UID = 8001";
        const char* nmSql = "SELECT [Type] FROM dbo.NMLogin WHERE UID = 8001";

        char startup[8];
        const char registerServer[] = {6, 0, 8, 116, 0, 1};
        const char relogin[] = {26, 0, 3, 9, 0, 0, 0, 0x41, 0x1F, 0, 0, 127, 0, 0, 1,
                                0x34, 0x12, 0, 0, 0, 0, 0, 0, 0, 0, 0};
        const char query[] = {8, 0, 5, 1, 0, 0, 0, 116};
        const char userCount[] = {12, 0, 2, 1, 0, 0, 0, 116, 1, 0, 1, 0};
        char counts[12];
        Check(readExact(startup, sizeof(startup)) && send(peer, registerServer, sizeof(registerServer), 0) ==
              sizeof(registerServer) && send(peer, relogin, sizeof(relogin), 0) == sizeof(relogin) &&
              send(peer, query, sizeof(query), 0) == sizeof(query) && readExact(counts, sizeof(counts)) &&
              std::memcmp(counts, userCount, sizeof(counts)) == 0 && CSocket::UserCount() == 1,
              "game fixture registers a server and restores an active session");

        CLogin cached{};
        Check(cached.Get("GameFlag") && cached.m_nType == 16, "game fixture warms the ordinary Login cache");
        const char* account = netmarble ? "NMGameFlag" : "GameFlag";
        Check(sendFlag(9, 1, 8001) && reply(5, 1, 1, 0x41, account) &&
              readType(loginSql) == (netmarble ? 16 : 18) && readType(nmSql) == (netmarble ? 34 : 32) &&
              CSocket::UserCount() == 1 && cached.Get("GameFlag") && cached.m_nType == (netmarble ? 16 : 18),
              "Block selects the configured account table, replies with the account and preserves the active user");
        Check(sendFlag(10, 2, 8001) && reply(6, 2, 1, 0x41, account) &&
              readType(loginSql) == 16 && readType(nmSql) == 32 &&
              CSocket::UserCount() == 1 && cached.Get("GameFlag") && cached.m_nType == 16,
              "Free clears only the block bit and refreshes the local cache");
        Check(sendFlag(9, 3, 8003) && send(peer, query, sizeof(query), 0) == sizeof(query) &&
              readExact(counts, sizeof(counts)) && std::memcmp(counts, userCount, sizeof(counts)) == 0,
              "a missing UID produces no Block reply");
        if (netmarble) {
            Check(sendFlag(9, 4, 8002) && reply(5, 4, 0, 0x42, ""),
                  "an update whose account lookup finds no row replies with flag zero and an empty ID");
        } else {
            CheckGameEvents(peer);
        }

        game->Close();
        game->Release();
        if (WaitForSingleObject(destroyed, timeout) != WAIT_OBJECT_0) {
            std::fputs("FAILED: Block and Free fixture did not release the game socket\n", stderr);
            ExitProcess(1);
        }
        CloseHandle(destroyed);
        CIOSocket::CloseIOThread();
        CIOSocket::WaitThread();
        Check(CSocket::UserCount() == 0, "closing the game fixture releases the active session");
    } else {
        Check(false, "loopback and IOCP start for the Block and Free fixture");
        if (accepted != INVALID_SOCKET) closesocket(accepted);
    }
    if (peer != INVALID_SOCKET) closesocket(peer);
    flags = savedFlags;
}

void CheckCommandSqlFixture(const char* database)
{
    using authsvrt::database::CDB;
    using authsvrt::net::CIOSocket;
    constexpr char prefix[] = "AuthSvrT_Parity_";
    constexpr std::size_t prefixSize = sizeof(prefix) - 1;
    if (std::strlen(database) != prefixSize + 32 || std::strncmp(database, prefix, prefixSize) != 0 ||
        std::strspn(database + prefixSize, "0123456789abcdef") != 32) {
        Check(false, "ODBC fixture uses a disposable database name");
        return;
    }

    std::string connection = "Driver={ODBC Driver 17 for SQL Server};Server=lpc:.\\SQLEXPRESS;"
                             "Trusted_Connection=Yes;Database=";
    connection += database;
    if (!CDB::OpenFixture(connection.c_str())) {
        Check(false, "32-bit ODBC opens the local disposable SQL Server database");
        return;
    }

    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for the ODBC command fixture");
        CDB::Close();
        return;
    }

    SOCKET peer;
    const SOCKET accepted = OpenLoopbackPair(peer);
    if (accepted != INVALID_SOCKET && CIOSocket::CreateIOThread(1)) {
        const DWORD timeout = 3000;
        setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        const HANDLE destroyed = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        in_addr address{};
        address.s_addr = htonl(INADDR_LOOPBACK);
        auto* command = new FixtureCommandSocket(accepted, address, destroyed);
        command->Initialize();
        const auto exchange = [peer](const char* request, const char* expected) {
            const int requestSize = static_cast<int>(std::strlen(request));
            if (send(peer, request, requestSize, 0) != requestSize) return false;
            std::string response(std::strlen(expected), '\0');
            int received = 0;
            while (received < static_cast<int>(response.size())) {
                const int count = recv(peer, &response[received], static_cast<int>(response.size()) - received, 0);
                if (count <= 0) return false;
                received += count;
            }
            return response == expected;
        };

        Check(exchange("1 insertuser bad-name secret 20000101\r", "00000001 -Wrong ID\r\n"),
              "insertuser rejects an invalid name");
        Check(exchange("2 insertuser FixtureUser  20000101\r", "00000002 -Null PWD\r\n"),
              "insertuser rejects an empty password");
        Check(exchange("3 insertuser FixtureUser secret 20000101\r", "00000003 +OK\r\n"),
              "insertuser inserts the binary password through ODBC");
        Check(exchange("4 insertuser FixtureUser other 20000101\r", "00000004 -Duplicate ID\r\n"),
              "insertuser maps SQL Server uniqueness failure to the native reply");
        Check(exchange("5 insertuser InvalidBirth secret invalid\r", "00000005 -Unexpected Err\r\n"),
              "insertuser maps an ODBC date error to the native reply");
        Check(exchange("6 login FixtureUser secret\r", "00000006 +OK\r\n") &&
              exchange("7 login FixtureUser Secret\r", "00000007 -Wrong PWD\r\n") &&
              exchange("8 login MissingUser secret\r", "00000008 -None ID\r\n"),
              "command login uses the real database and cached decoded password");
        Check(exchange("9 insertuser FullWidth 1234567890123456 20000101\r", "00000009 +OK\r\n") &&
              exchange("A login FullWidth 1234567890123456\r", "0000000A +OK\r\n") &&
              exchange("B insertuser TooLong 12345678901234567 20000101\r", "0000000B -Unexpected Err\r\n"),
              "insertuser round-trips a full binary field and rejects an oversized password");

        authsvrt::auth::CLogin::ExpireCacheTick();
        Check(exchange("C changepwd bad-name rotate42\r", "0000000C -Wrong ID\r\n") &&
              exchange("D changepwd MissingUser rotate42\r", "0000000D -None ID\r\n") &&
              exchange("E changepwd FullWidth rotate42\r", "0000000E +OK\r\n") &&
              exchange("F login FullWidth 1234567890123456\r", "0000000F -Wrong PWD\r\n") &&
              exchange("10 login FullWidth rotate42\r", "00000010 +OK\r\n"),
              "changepwd handles invalid and missing IDs and rotates a cached password");
        authsvrt::auth::CLogin cached{};
        Check(cached.Get("FullWidth") && cached.m_nLife == 9 && std::strcmp(cached.m_szPWD, "rotate42") == 0,
              "changing a password updates the existing cache entry without refreshing its lifetime");
        Check(exchange("11 changepwd FullWidth 12345678901234567\r", "00000011 -None ID\r\n") &&
              exchange("12 login FullWidth rotate42\r", "00000012 +OK\r\n") &&
              exchange("13 insertuser EmptyAfter secret 20000101\r", "00000013 +OK\r\n") &&
              exchange("14 changepwd EmptyAfter\r", "00000014 +OK\r\n") &&
              exchange("15 login EmptyAfter\r", "00000015 +OK\r\n"),
              "changepwd preserves the old password on rejection and supports an empty replacement");

        const auto storedType = [] {
            long type = -1;
            CDB db;
            db.Bind(&type);
            return db.Execute("SELECT [Type] FROM dbo.Login WHERE ID = 'FixtureUser'") && db.Fetch() ? type : -1L;
        };
        Check(exchange("20 settype FixtureUser 17\r", "00000020 +OK\r\n") && storedType() == 17 &&
              exchange("21 setpermit FixtureUser 0\r", "00000021 +OK\r\n") && storedType() == 21 &&
              exchange("22 setpermit FixtureUser -1\r", "00000022 +OK\r\n") && storedType() == 17,
              "settype assigns the type and setpermit changes only the permission bit");
        Check(cached.Get("FixtureUser") && cached.m_nType == 0,
              "command type and permit updates leave the existing Login cache entry untouched");
        Check(exchange("23 settype MissingUser 32\r", "00000023 -None ID\r\n") &&
              exchange("24 setpermit bad-name 0\r", "00000024 -Wrong ID\r\n") &&
              exchange("25 settype FixtureUser 256\r", "00000025 -None ID\r\n") && storedType() == 17,
              "command type and permit updates preserve the database reply for missing, invalid and failed updates");

        const auto deletionRows = [] {
            long rows = -1;
            CDB db;
            db.Bind(&rows);
            return db.Execute("SELECT COUNT(*) FROM dbo.LoginDeleted AS d JOIN dbo.Login AS l "
                              "ON l.UID = d.UID AND l.ID = d.ID WHERE l.ID = 'FixtureUser'") && db.Fetch()
                ? rows : -1L;
        };
        Check(exchange("2F settype FixtureUser 16\r", "0000002F +OK\r\n") && storedType() == 16 &&
              exchange("30 setdelete FixtureUser 7\r", "00000030 +OK\r\n") &&
              storedType() == 17 && deletionRows() == 1 &&
              cached.Get("FixtureUser") && cached.m_nType == 17,
              "setdelete inserts the deletion row and invalidates the stale Login cache");
        Check(exchange("31 setdelete FixtureUser -2\r", "00000031 +OK\r\n") &&
              storedType() == 17 && deletionRows() == 1,
              "setdelete retains success when a deletion row already exists");
        Check(exchange("32 setdelete FixtureUser 0\r", "00000032 +OK\r\n") &&
              storedType() == 16 && deletionRows() == 0 &&
              cached.Get("FixtureUser") && cached.m_nType == 16,
              "clearing deletion removes its row and refreshes the next Login lookup");
        Check(exchange("33 setblock FixtureUser 3\r", "00000033 +OK\r\n") &&
              storedType() == 18 && cached.Get("FixtureUser") && cached.m_nType == 18 &&
              exchange("34 setblock FixtureUser 0\r", "00000034 +OK\r\n") &&
              storedType() == 16 && cached.Get("FixtureUser") && cached.m_nType == 16,
              "setblock sets and clears only bit 0x02 and invalidates the cached type");
        Check(exchange("35 setdelete MissingUser 1\r", "00000035 -None ID\r\n") &&
              exchange("36 setblock MissingUser 1\r", "00000036 -None ID\r\n") &&
              exchange("37 setblock bad-name 1\r", "00000037 -Wrong ID\r\n"),
              "setdelete and setblock reject missing and invalid accounts");

        const auto companyRows = [](const char* query) {
            long rows;
            CDB db;
            db.Bind(&rows);
            return db.Execute(query) && db.Fetch() ? rows : -1L;
        };
        Check(exchange("40 registerco 410 16\r", "00000040 -Wrong Data\r\n") &&
              exchange("41 registerco 410 16 123456 trailing\r", "00000041 +OK\r\n") &&
              exchange("42 registerco 410 32 456\r", "00000042 -Duplicate CID\r\n") &&
              exchange("43 registerco 411 256 123456\r", "00000043 -Unexpected Err\r\n") &&
              companyRows("SELECT COUNT(*) FROM dbo.CLogin WHERE CID = 410 AND Type = 16 AND ExpTime = 123456") == 1,
              "registerco preserves argument order, expiry and duplicate error behavior");
        Check(exchange("44 registerip 900 127.0.0.1 127.0.0.5\r", "00000044 -Wrong CID\r\n") &&
              exchange("45 registerip 410 255.255.255.255 127.0.0.5\r", "00000045 -Wrong Data\r\n") &&
              exchange("46 registerip 410 127.1 127.0.0.5\r", "00000046 +OK\r\n") &&
              exchange("47 registerip 410 127.0.0.1 127.0.0.5\r", "00000047 +OK\r\n") &&
              companyRows("SELECT COUNT(*) FROM dbo.IP WHERE CID = 410 "
                          "AND StartIP = 2130706433 AND EndIP = 2130706437") == 1,
              "registerip preserves native address forms and ignores a duplicate range write failure");
        Check(exchange("48 changeip -1 410 192.0.2.10 192.0.2.11\r", "00000048 +OK\r\n") &&
              companyRows("SELECT COUNT(*) FROM dbo.IP WHERE CID = 410") == 2 &&
              companyRows("SELECT COUNT(*) FROM dbo.IP WHERE CID = 410 "
                          "AND StartIP = -1073741302 AND EndIP = -1073741301") == 1 &&
              exchange("49 changeip 0 410 127.0.0.9 127.0.0.8\r", "00000049 +OK\r\n") &&
              companyRows("SELECT COUNT(*) FROM dbo.IP WHERE CID = 410") == 1 &&
              companyRows("SELECT COUNT(*) FROM dbo.IP WHERE CID = 410 "
                          "AND StartIP = 2130706441 AND EndIP = 2130706440") == 1,
              "changeip appends or replaces ranges, preserving signed endpoint values and supplied order");
        Check(exchange("4A registerco 420 32 456\r", "0000004A +OK\r\n") &&
              exchange("4B registerip 420 127.0.0.1 127.0.0.5\r", "0000004B +OK\r\n") &&
              exchange("4C deleteco 410\r", "0000004C +OK\r\n") &&
              exchange("4D deleteco 900\r", "0000004D -Wrong CID\r\n") &&
              companyRows("SELECT COUNT(*) FROM dbo.CLogin WHERE CID = 410") == 0 &&
              companyRows("SELECT COUNT(*) FROM dbo.IP WHERE CID = 410") == 0 &&
              companyRows("SELECT COUNT(*) FROM dbo.IP WHERE CID IN (420, 900)") == 2,
              "deleteco removes only the selected company and its ranges after a successful primary delete");
        Check(exchange("4E changeip 0 900 127.0.0.1 127.0.0.5\r", "0000004E -Wrong CID\r\n") &&
              exchange("4F changeip 0 420 invalid 127.0.0.5\r", "0000004F -Wrong Data\r\n") &&
              companyRows("SELECT COUNT(*) FROM dbo.IP WHERE CID IN (420, 900)") == 2,
              "changeip validates the CID and addresses before deleting existing ranges");
        Check(exchange("50 registerco 421 32 456\r", "00000050 +OK\r\n") &&
              exchange("51 registerip 421 127.0.0.1 127.0.0.5\r", "00000051 +OK\r\n") &&
              exchange("52 deleteco 421\r", "00000052 +OK\r\n") &&
              companyRows("SELECT COUNT(*) FROM dbo.CLogin WHERE CID = 421") == 0 &&
              companyRows("SELECT COUNT(*) FROM dbo.IP WHERE CID = 421") == 1,
              "deleteco retains success and the primary deletion when IP cleanup fails");

        command->Close();
        command->Release();
        if (WaitForSingleObject(destroyed, timeout) != WAIT_OBJECT_0) {
            std::fputs("FAILED: command fixture did not release the socket\n", stderr);
            ExitProcess(1);
        }
        CloseHandle(destroyed);
        CIOSocket::CloseIOThread();
        CIOSocket::WaitThread();

        long rows = 0;
        CDB db;
        db.Bind(&rows);
        Check(db.Execute("SELECT COUNT(*) FROM dbo.Login WHERE ID = 'FixtureUser' AND DATALENGTH(PWD) = 6 "
                         "AND PWD = 0xFE1FFCB01F79 "
                         "AND Birth = '20000101'") && db.Fetch() && rows == 1,
              "SQL Server retains the exact encoded password and original birth after duplicate rejection");
        db.Reset();
        db.Bind(&rows);
        Check(db.Execute("SELECT COUNT(*) FROM dbo.Login WHERE "
                         "(ID = 'FullWidth' AND DATALENGTH(PWD) = 8 AND PWD = 0xB07D7948791F5D4A) OR "
                         "(ID = 'EmptyAfter' AND DATALENGTH(PWD) = 0)") && db.Fetch() && rows == 2,
              "SQL Server stores the exact encoded replacement and a zero-length binary password");
        db.Reset();
        db.Bind(&rows);
        Check(db.Execute("SELECT COUNT(*) FROM (SELECT DISTINCT LogType, Val1 FROM dbo.Log AS g "
                         "JOIN dbo.Login AS l ON l.UID = g.ID1 "
                         "WHERE l.ID = 'FixtureUser' AND MainType = 8 AND ID2 = 0 AND IID = 0 "
                         "AND Val2 = 0 AND Val3 = 0 AND Val4 = 0 "
                         "AND ((LogType = 4 AND Val1 IN (7, -2, 0)) OR (LogType = 13 AND Val1 IN (3, 0)))) AS matches")
              && db.Fetch() && rows == 5,
              "setdelete and setblock log the original integer arguments and recovered subtype");
        db.Reset();
        db.Bind(&rows);
        Check(db.Execute("SELECT COUNT(*) FROM dbo.Log") && db.Fetch() && rows == 5,
              "only successful primary updates create log rows");
    } else {
        Check(false, "loopback and IOCP start for the ODBC command fixture");
        if (accepted != INVALID_SOCKET) closesocket(accepted);
    }
    if (peer != INVALID_SOCKET) closesocket(peer);
    CheckGameBlockFree(false);
    CheckGameBlockFree(true);
    {
        long rows;
        CDB db;
        db.Bind(&rows);
        Check(db.Execute("SELECT COUNT(*) FROM dbo.Log WHERE MainType = 8 AND ID2 = 0 AND IID = 0 "
                         "AND Val1 = 0 AND Val2 = 0 AND Val3 = 0 AND Val4 = 0 "
                         "AND ((ID1 = 8001 AND LogType IN (19, 20)) OR (ID1 = 8002 AND LogType = 19))") &&
              db.Fetch() && rows == 5, "Block and Free log distinct subtypes after each successful primary update");
    }
    WSACleanup();
    authsvrt::auth::CLogin::Stop();
    CDB::Close();
}

template<class Listener>
class ApplicationListenerProbe final : public Listener {
public:
    sockaddr_in Endpoint() const { return LoopbackEndpoint(this->ListeningSocket()); }
};

void CheckApplicationListeners(bool allowGame)
{
    using authsvrt::auth::CCmdServer;
    using authsvrt::auth::CServer;
    using authsvrt::config::CAuthConfig;
    using authsvrt::config::IPAddrMask;
    using authsvrt::net::CIOSocket;

    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for application listeners");
        return;
    }

    const auto savedGamePort = CAuthConfig::s_nPort;
    const auto savedCommandPort = CAuthConfig::s_nCmdPort;
    const auto savedTimestamp = CAuthConfig::s_nTimeStamp;
    const auto savedGameSubnets = CAuthConfig::s_vSubNet;
    const auto savedCommandSubnets = CAuthConfig::s_vCmdSubNet;
    const std::vector<IPAddrMask> denied{{htonl(0x0A000000UL), htonl(0xFF000000UL)}};
    const std::vector<IPAddrMask> allowed{{htonl(0x7F000000UL), htonl(0xFF000000UL)}};
    CAuthConfig::s_nPort = CAuthConfig::s_nCmdPort = 0;
    CAuthConfig::s_nTimeStamp = 0x12345678;
    CAuthConfig::s_vSubNet = allowGame ? allowed : denied;
    CAuthConfig::s_vCmdSubNet = allowGame ? denied : allowed;

    const auto connectPeer = [](sockaddr_in endpoint) {
        const SOCKET peer = socket(AF_INET, SOCK_STREAM, 0);
        if (peer == INVALID_SOCKET) return INVALID_SOCKET;
        const DWORD timeout = 3000;
        setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        if (connect(peer, reinterpret_cast<const sockaddr*>(&endpoint), sizeof(endpoint)) == 0) return peer;
        closesocket(peer);
        return INVALID_SOCKET;
    };
    const auto receive = [](SOCKET peer, const char* expected, int size) {
        char bytes[32];
        int offset = 0;
        while (offset < size) {
            const int count = recv(peer, bytes + offset, size - offset, 0);
            if (count <= 0) return false;
            offset += count;
        }
        return std::memcmp(bytes, expected, size) == 0;
    };
    const auto seesClose = [](SOCKET peer) {
        char byte;
        const int count = recv(peer, &byte, 1, 0);
        return count == 0 || (count == SOCKET_ERROR && WSAGetLastError() == WSAECONNRESET);
    };

    {
        ApplicationListenerProbe<CServer> game;
        ApplicationListenerProbe<CCmdServer> command;
        if (CIOSocket::CreateIOThread(2)) {
            const bool started = game.Start() && command.Start();
            Check(started, "concrete game and command listeners bind their configured ports");
            HANDLE waitThread = started ? CreateThread(nullptr, 0, RunWaitThread, nullptr, 0, nullptr) : nullptr;
            if (started && waitThread != nullptr) {
                SOCKET gamePeer = connectPeer(game.Endpoint());
                const SOCKET commandPeer = connectPeer(command.Endpoint());
                Check(gamePeer != INVALID_SOCKET && commandPeer != INVALID_SOCKET,
                      "loopback clients reach both configured listeners");
                if (gamePeer != INVALID_SOCKET && commandPeer != INVALID_SOCKET) {
                    const char greeting[] = {8, 0, 0, 1, 0x78, 0x56, 0x34, 0x12};
                    if (allowGame) {
                        Check(seesClose(commandPeer) && receive(gamePeer, greeting, sizeof(greeting)),
                              "CmdSubNet rejects the command client while SubNet allows the game greeting");
                        const char closeFrame[] = {3, 0, 4};
                        Check(send(gamePeer, closeFrame, sizeof(closeFrame), 0) == sizeof(closeFrame) &&
                              seesClose(gamePeer), "game opcode 4 closes an accepted connection");
                        closesocket(gamePeer);
                        gamePeer = connectPeer(game.Endpoint());
                        Check(gamePeer != INVALID_SOCKET && receive(gamePeer, greeting, sizeof(greeting)),
                              "game listener accepts another connection after opcode 4");
                    } else {
                        const char request[] = "0000002A bogus\r";
                        const char reply[] = "0000002A -Wrong Command\r\n";
                        Check(seesClose(gamePeer) &&
                              send(commandPeer, request, sizeof(request) - 1, 0) == sizeof(request) - 1 &&
                              receive(commandPeer, reply, sizeof(reply) - 1),
                              "SubNet rejects the game client while CmdSubNet allows command dispatch");
                    }
                    Check(CServer::Size() == 1, "the common registry retains only the allowed connection");
                }
                const sockaddr_in gameEndpoint = game.Endpoint();
                const sockaddr_in commandEndpoint = command.Endpoint();
                command.Stop();
                game.Stop();
                CServer::Shutdown();
                const SOCKET rejectedGame = connectPeer(gameEndpoint);
                const SOCKET rejectedCommand = connectPeer(commandEndpoint);
                Check(rejectedGame == INVALID_SOCKET && rejectedCommand == INVALID_SOCKET && CServer::Size() == 0,
                      "listener stop refuses new clients and shutdown empties the shared registry");
                if (rejectedGame != INVALID_SOCKET) closesocket(rejectedGame);
                if (rejectedCommand != INVALID_SOCKET) closesocket(rejectedCommand);
                const SOCKET allowedPeer = allowGame ? gamePeer : commandPeer;
                if (allowedPeer != INVALID_SOCKET) Check(seesClose(allowedPeer), "shutdown closes the allowed client");
                if (gamePeer != INVALID_SOCKET) closesocket(gamePeer);
                if (commandPeer != INVALID_SOCKET) closesocket(commandPeer);
            } else {
                Check(false, "wait thread starts for the application listeners");
                command.Stop();
                game.Stop();
            }

            CIOSocket::CloseIOThread();
            if (waitThread == nullptr) {
                CIOSocket::WaitThread();
            } else {
                if (WaitForSingleObject(waitThread, 3000) != WAIT_OBJECT_0) {
                    std::fputs("FAILED: application listener wait thread did not stop\n", stderr);
                    ExitProcess(1);
                }
                CloseHandle(waitThread);
            }
        } else {
            Check(false, "IOCP starts for the application listeners");
        }
    }
    CAuthConfig::s_nPort = savedGamePort;
    CAuthConfig::s_nCmdPort = savedCommandPort;
    CAuthConfig::s_nTimeStamp = savedTimestamp;
    CAuthConfig::s_vSubNet = savedGameSubnets;
    CAuthConfig::s_vCmdSubNet = savedCommandSubnets;
    WSACleanup();
}

class NetmarbleProbe final : public authsvrt::netmarble::CNMSocket {
public:
    NetmarbleProbe(SOCKET socket, HANDLE destroyed)
        : CNMSocket(socket, 0x01020304, 0x05060708), destroyed_(destroyed) {}

private:
    ~NetmarbleProbe() override { SetEvent(destroyed_); }
    HANDLE destroyed_;
};

void CheckNetmarbleTransport()
{
    using namespace authsvrt::protocol;
    using authsvrt::net::CIOSocket;
    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for Netmarble test");
        return;
    }
    SOCKET peer;
    const SOCKET accepted = OpenLoopbackPair(peer);
    if (accepted != INVALID_SOCKET && CIOSocket::CreateIOThread(1)) {
        const DWORD timeout = 3000;
        setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        HANDLE destroyed = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        auto* socket = new NetmarbleProbe(accepted, destroyed);
        const auto readFrame = [peer](NMPACKET& packet) {
            auto* next = reinterpret_cast<char*>(&packet);
            int remaining = sizeof(packet);
            while (remaining != 0) {
                const int count = recv(peer, next, remaining, 0);
                if (count <= 0) return false;
                next += count;
                remaining -= count;
            }
            return true;
        };
        socket->Initialize();
        NMPACKET packet{};
        const std::uint8_t handshake[] = {4, 3, 2, 1, 8, 7, 6, 5};
        Check(readFrame(packet) && packet.opcode == 1001 && packet.payloadSize == 8 &&
              std::memcmp(packet.data, handshake, sizeof(handshake)) == 0,
              "Netmarble handshake uses a fixed frame and the recovered code order");

        const std::uint8_t correlation[] = {9, 0, 0, 0, 127, 0, 0, 1, 0x34, 0x12, 0, 0};
        Check(NetmarbleLoginFrame(packet, 17, 23, 9, 0x0100007F, 0x1234, "fixture", "mock") &&
              socket->SendFrame(packet) && readFrame(packet) && packet.opcode == 1053 && packet.payloadSize == 192 &&
              packet.data[0] == 17 && packet.data[0x54] == 23 &&
              std::memcmp(packet.data + 4, "fixture", sizeof("fixture")) == 0 &&
              std::memcmp(packet.data + 0x14, "mock", sizeof("mock")) == 0 &&
              std::memcmp(packet.data + 0x96, correlation, sizeof(correlation)) == 0,
              "Netmarble login frame carries the recovered USERINFO fields and correlation bytes");

        socket->Close();
        socket->Release();
        Check(WaitForSingleObject(destroyed, 0) == WAIT_TIMEOUT,
              "Netmarble retains the closed socket for Status until a replacement is published");

        SOCKET replacementPeer;
        const SOCKET replacementHandle = OpenLoopbackPair(replacementPeer);
        if (replacementHandle == INVALID_SOCKET) {
            std::fputs("FAILED: Netmarble replacement loopback did not connect\n", stderr);
            ExitProcess(1);
        }
        auto* replacement = new authsvrt::netmarble::CNMSocket(replacementHandle, 1, 2);
        replacement->Initialize();
        if (WaitForSingleObject(destroyed, timeout) != WAIT_OBJECT_0) {
            std::fputs("FAILED: Netmarble transport did not release the previous socket after replacement\n", stderr);
            ExitProcess(1);
        }
        replacement->Close();
        replacement->Release();
        closesocket(replacementPeer);
        CIOSocket::CloseIOThread();
        CIOSocket::WaitThread();
        CloseHandle(destroyed);
    } else {
        Check(false, "Netmarble loopback and completion port initialize");
        if (accepted != INVALID_SOCKET) closesocket(accepted);
    }
    if (peer != INVALID_SOCKET) closesocket(peer);
    WSACleanup();
}

class BillingProbe final : public authsvrt::billing::CBillingSocket {
public:
    BillingProbe(SOCKET socket, HANDLE destroyed)
        : CBillingSocket(socket, "inix-extra", 0x01020304), destroyed_(destroyed) {}

private:
    ~BillingProbe() override { SetEvent(destroyed_); }
    HANDLE destroyed_;
};

bool WaitForBillingConsumption(const char* account, DWORD timeout)
{
    using authsvrt::billing::CBillingLogin;
    CBillingLogin::Pending pending{};
    char session[33];
    const DWORD start = GetTickCount();
    do {
        const auto queued = CBillingLogin::Queue(account, pending, session);
        if (queued == CBillingLogin::QueueResult::Queued) return CBillingLogin::Take(account, pending);
        if (queued != CBillingLogin::QueueResult::Duplicate) return false;
        Sleep(1);
    } while (GetTickCount() - start < timeout);
    return false;
}

void CheckBillingTransport()
{
    using authsvrt::billing::CBillingLogin;
    using authsvrt::net::CIOSocket;
    using authsvrt::protocol::BILLINGPACKET;
    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for Billing test");
        return;
    }
    SOCKET peer;
    const SOCKET accepted = OpenLoopbackPair(peer);
    if (accepted != INVALID_SOCKET && CIOSocket::CreateIOThread(1)) {
        const DWORD timeout = 3000;
        setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        HANDLE destroyed = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        auto* socket = new BillingProbe(accepted, destroyed);
        const auto matchesFrame = [peer](const char (&expected)[196]) {
            char received[sizeof(expected)];
            int offset = 0;
            while (offset < sizeof(received)) {
                const int count = recv(peer, received + offset, sizeof(received) - offset, 0);
                if (count <= 0) return false;
                offset += count;
            }
            return std::memcmp(received, expected, sizeof(received)) == 0;
        };

        socket->Initialize();
        char startup[196]{};
        startup[3] = 12;
        std::memcpy(startup + 8, "kal", sizeof("kal"));
        const char gameNo[] = {1, 2, 3, 4};
        std::memcpy(startup + 0xAC, gameNo, sizeof(gameNo));
        Check(matchesFrame(startup), "Billing starts with the fixed 196-byte opcode 12 frame");
        startup[3] = 4;
        Check(matchesFrame(startup), "Billing sends opcode 4 as the second startup frame");

        const char session[] = "0123456789ABCDEF0123456789ABCDEF";
        in_addr address{};
        address.s_addr = htonl(0x7F000001);
        char login[196]{};
        login[3] = 8;
        std::memcpy(login + 0x28, session, sizeof(session) - 1);
        std::memcpy(login + 0x48, "inix", 4);
        std::memcpy(login + 0x4C, "-77", sizeof("-77"));
        std::memcpy(login + 0x60, "fixture", sizeof("fixture"));
        std::memcpy(login + 0x88, "127.0.0.1", sizeof("127.0.0.1"));
        std::memcpy(login + 0xAC, gameNo, sizeof(gameNo));
        Check(socket->SendLogin(session, -77, "fixture", address) && matchesFrame(login),
              "Billing opcode 8 matches the fixed request bytes and network byte order");

        BILLINGPACKET replies[3]{};
        replies[0].opcode = replies[2].opcode = htonl(8);
        replies[0].result = htonl(static_cast<std::uint32_t>(-3));
        replies[0].userId[0] = 'a';
        replies[1].opcode = htonl(5);
        replies[1].userId[0] = 'c';
        replies[2].userId[0] = 'b';
        CBillingLogin::Pending pending{};
        char pendingSession[33];
        using QueueResult = CBillingLogin::QueueResult;
        Check(CBillingLogin::Queue("a", pending, pendingSession) == QueueResult::Queued &&
              CBillingLogin::Queue("b", pending, pendingSession) == QueueResult::Queued &&
              CBillingLogin::Queue("c", pending, pendingSession) == QueueResult::Queued,
              "Billing transport seeds the reply correlation records");
        const auto* stream = reinterpret_cast<const char*>(replies);
        const int first = 100;
        const int rest = sizeof(replies) - first;
        Check(send(peer, stream, first, 0) == first, "Billing sends first part of the reply");
        Sleep(25);
        Check(CBillingLogin::Queue("a", pending, pendingSession) == QueueResult::Duplicate &&
              send(peer, stream + first, rest, 0) == rest && WaitForBillingConsumption("b", timeout) &&
              WaitForBillingConsumption("a", timeout) && CBillingLogin::Take("c", pending),
              "Billing accepts fragmented and coalesced frames and dispatches only login replies");
        CBillingLogin::Take("a", pending);
        CBillingLogin::Take("b", pending);
        CBillingLogin::Take("c", pending);
        socket->Close();
        Check(!socket->SendLogin(session, -77, "fixture", address), "Billing refuses sends after close");
        socket->Release();
        if (WaitForSingleObject(destroyed, timeout) != WAIT_OBJECT_0) {
            std::fputs("FAILED: Billing transport did not release its socket\n", stderr);
            ExitProcess(1);
        }
        CIOSocket::CloseIOThread();
        CIOSocket::WaitThread();
        CloseHandle(destroyed);
    } else {
        Check(false, "Billing loopback and completion port initialize");
        if (accepted != INVALID_SOCKET) closesocket(accepted);
    }
    if (peer != INVALID_SOCKET) closesocket(peer);
    WSACleanup();
}

void CheckSocketReceive(bool exerciseWrite)
{
    using authsvrt::net::CIOSocket;
    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for loopback");
        return;
    }

    SOCKET peer;
    const SOCKET accepted = OpenLoopbackPair(peer);

    if (accepted != INVALID_SOCKET && CIOSocket::CreateIOThread(1)) {
        ReceiveObservation observation{CreateEventA(nullptr, FALSE, FALSE, nullptr),
                                       CreateEventA(nullptr, TRUE, FALSE, nullptr)};
        observation.exerciseWrite = exerciseWrite;
        auto* probe = new ReceiveProbe(accepted, observation);
        probe->Initialize();
        const char* chunks[] = {"abc", "d", "e"};
        bool received = true;
        for (LONG stage = 0; stage < 3; ++stage) {
            const int size = stage == 0 ? 3 : 1;
            if (send(peer, chunks[stage], size, 0) != size ||
                WaitForSingleObject(observation.ready, 3000) != WAIT_OBJECT_0 ||
                observation.verified != stage + 1) {
                received = false;
                break;
            }
        }
        Check(received, "loopback verifies shared-buffer rollover and in-place compaction");
        if (!received) {
            probe->Close();
        } else if (exerciseWrite) {
            constexpr DWORD total = kWritePayloadSize + sizeof(kWriteTail) - 1;
            Check(observation.pending == total, "write queue counts posted and coalesced bytes");
            const DWORD timeout = 3000;
            setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
            char reply[total];
            DWORD used = 0;
            while (used < total) {
                const int count = recv(peer, reply + used, total - used, 0);
                if (count <= 0) break;
                used += count;
            }
            bool ordered = used == total;
            for (DWORD i = 0; ordered && i < kWritePayloadSize; ++i) {
                ordered = reply[i] == static_cast<char>('A' + i % 26);
            }
            Check(ordered && std::memcmp(reply + kWritePayloadSize, kWriteTail, sizeof(kWriteTail) - 1) == 0,
                  "loopback receives split writes and coalesced tail bytes in order");
            const DWORD start = GetTickCount();
            while (probe->PendingWrite() != 0 && GetTickCount() - start < timeout) Sleep(1);
            Check(probe->PendingWrite() == 0, "write completions drain pending bytes");
            probe->GracefulClose();
            char byte;
            Check(recv(peer, &byte, 1, 0) == 0, "graceful close delivers peer EOF");
        } else {
            Check(shutdown(peer, SD_SEND) == 0, "loopback peer sends EOF");
        }
        probe->Release();
        if (WaitForSingleObject(observation.destroyed, 3000) != WAIT_OBJECT_0) {
            std::fputs("FAILED: loopback EOF did not release the socket\n", stderr);
            ExitProcess(1);
        }
        Check(observation.closed == 1, "loopback socket invokes OnClose once");
        CloseHandle(observation.ready);
        CloseHandle(observation.destroyed);
        CIOSocket::CloseIOThread();
        CIOSocket::WaitThread();
    } else {
        Check(false, "loopback connection and completion port initialize");
        if (accepted != INVALID_SOCKET) closesocket(accepted);
    }
    if (peer != INVALID_SOCKET) closesocket(peer);
    WSACleanup();
}

struct DispatchObservation {
    HANDLE running;
    HANDLE resume;
    HANDLE destroyed;
    volatile LONG calls = 0;
    volatile LONG matches = 0;
    volatile LONG logoutLogs = 0;
    volatile LONG loginLogs = 0;
    volatile LONG commandLoginLookups = 0;
    volatile LONG expiredLoginUpdates = 0;
    volatile LONG expiryCalls = 0;
    volatile LONG pcRoomCalls = 0;

    void Record(bool matchesExpected)
    {
        if (matchesExpected) InterlockedIncrement(&matches);
        if (InterlockedIncrement(&calls) == 2) {
            SetEvent(running);
            WaitForSingleObject(resume, 3000);
        }
    }
};

class GameDispatchProbe final : public authsvrt::auth::CGameSocket {
public:
    GameDispatchProbe(SOCKET socket, DispatchObservation& result)
        : CGameSocket(socket, in_addr{}), result_(result) {}

private:
    ~GameDispatchProbe() override { SetEvent(result_.destroyed); }
    void OnCreate() override { BeginGameConnection({}, 0x12345678); }
    LONG GetAllAccount() override { return 0x04030201; }
    void LoginBillingAccount(authsvrt::billing::CBillingSocket& peer, std::uint32_t id,
                             const char* account, const char* birth, in_addr address, std::uint32_t port) override
    {
        if (std::strcmp(birth, "000101") != 0) {
            CompleteBillingAccount(peer, id, account, address, port, NetmarbleAccountResult::Underage, 0, 0);
        } else if (std::strcmp(account, "missing") == 0) {
            CompleteBillingAccount(peer, id, account, address, port, NetmarbleAccountResult::Failed, 0, 0);
        } else {
            const long type = std::strcmp(account, "blocked") == 0 ? 2 : 0;
            CompleteBillingAccount(peer, id, account, address, port, NetmarbleAccountResult::Found, 77, type);
        }
    }
    void LoginNetmarbleAccount(std::uint32_t id, const char* account, const char* birth,
                               in_addr address, std::uint32_t port) override
    {
        if (std::strcmp(birth, "000101") != 0) {
            CompleteNetmarbleLogin(id, account, address, port, NetmarbleAccountResult::Underage, 0, 0);
        } else if (std::strcmp(account, "missing") == 0) {
            CompleteNetmarbleLogin(id, account, address, port, NetmarbleAccountResult::Failed, 0, 0);
        } else {
            const long type = std::strcmp(account, "blocked") == 0 ? 2 : 0;
            CompleteNetmarbleLogin(id, account, address, port, NetmarbleAccountResult::Found, 77, type);
        }
    }
    bool LookupLogin(const char* account, authsvrt::auth::CLogin& result) override
    {
        if (std::strcmp(account, "missing") == 0) return false;
        result.m_nUID = 77;
        result.m_nAge = std::strcmp(account, "young") == 0 ? 0 : 20;
        result.m_nType = std::strcmp(account, "blocked") == 0 ? 2 : 0;
        if (std::strcmp(account, "credit") == 0) {
            result.m_nType = 0x80;
            result.m_nExpTime = 100;
        } else if (std::strcmp(account, "expired") == 0) {
            result.m_nType = 0x40;
            result.m_nExpTime = 1;
        }
        std::strcpy(result.m_szPWD, "fixture");
        return true;
    }
    bool LookupCompanyEntitlement(std::int32_t address, std::uint8_t& type, long& expiry, long& companyId,
                                  std::unique_ptr<authsvrt::database::CDB>&) override
    {
        if (address != 0x7F000009) return false;
        type = 0x10;
        expiry = 0x7FFFFFFF;
        companyId = 11;
        return true;
    }
    void ClearExpiredLogin(const char* account, int uid, int type) override
    {
        if (std::strcmp(account, "expired") == 0 && uid == 77 && type == 0) {
            InterlockedIncrement(&result_.expiredLoginUpdates);
        }
    }
    void WriteLoginLog(int uid, int serverId, int address, int port, int type) override
    {
        if (uid == 77 && serverId == 116 && (address == 0x7F000001 || address == 0x7F000009) &&
            port == 0x1234 && type == 0) {
            InterlockedIncrement(&result_.loginLogs);
        }
    }
    void WriteLogoutLog(int uid, int serverId, int address, int port, int elapsed, int reason) override
    {
        if (uid == 42 && serverId == 116 && address == 0x7F000001 &&
            port == 0x1234 && elapsed == 15 && reason == 1) {
            InterlockedIncrement(&result_.logoutLogs);
        }
    }
    void ApplyLogoutExpiry(int type, int uid, int companyId, int logoutTime, int elapsed, in_addr address) override
    {
        if (type == 0x10 && uid == 42 && companyId == 11 && logoutTime == 115 && elapsed == 15) {
            InterlockedIncrement(&result_.expiryCalls);
        }
        if (type == 0x10) RemoveIndexedAddress(address);
    }
    void AddPcRoomTime(in_addr address, int elapsed) override
    {
        if (ntohl(address.s_addr) == 0x7F000001 && elapsed == 15) InterlockedIncrement(&result_.pcRoomCalls);
    }
    void ProcessGamePacket(const authsvrt::protocol::AUTHPACKET* packet) override
    {
        const auto* bytes = reinterpret_cast<const unsigned char*>(packet);
        result_.Record(packet->size == 4 && packet->type == (result_.calls == 0 ? 14 : 15) &&
                       bytes[3] == static_cast<unsigned char>('a' + result_.calls));
    }
    DispatchObservation& result_;
};

class CommandDispatchProbe final : public authsvrt::auth::CCmdSocket {
public:
    CommandDispatchProbe(SOCKET socket, DispatchObservation& result)
        : CCmdSocket(socket, in_addr{}), result_(result) {}

private:
    ~CommandDispatchProbe() override { SetEvent(result_.destroyed); }
    void OnCreate() override { BeginConnection({}); }
    bool LookupLogin(const char* account, authsvrt::auth::CLogin& result) override
    {
        InterlockedIncrement(&result_.commandLoginLookups);
        if (std::strcmp(account, "<Fixture>") != 0) return false;

        result.m_nType = 7;
        std::strcpy(result.m_szPWD, "Fixture Value");
        return true;
    }
    void ProcessCommand(const authsvrt::protocol::CommandRequest& request) override
    {
        if (request.command == authsvrt::protocol::Command::RegisterCompany) {
            result_.Record(request.key == static_cast<std::uint32_t>(result_.calls + 1));
        } else {
            CCmdSocket::ProcessCommand(request);
        }
    }
    DispatchObservation& result_;
};

void CheckNetmarbleRouting(bool billing, bool extended = false)
{
    using authsvrt::net::CIOSocket;
    using authsvrt::protocol::NMPACKET;
    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for Netmarble routing");
        return;
    }
    auto& flags = authsvrt::config::CAuthConfig::s_nSystem;
    const auto savedFlags = flags;
    flags = 0x08U | (billing ? 0x80U : 0U) | (extended ? 0x04U : 0U);
    SOCKET gamePeer, nmPeer, billingPeer = INVALID_SOCKET;
    const SOCKET gameHandle = OpenLoopbackPair(gamePeer);
    const SOCKET nmHandle = OpenLoopbackPair(nmPeer);
    const SOCKET billingHandle = billing ? OpenLoopbackPair(billingPeer) : INVALID_SOCKET;
    if (gameHandle != INVALID_SOCKET && nmHandle != INVALID_SOCKET &&
        (!billing || billingHandle != INVALID_SOCKET) && CIOSocket::CreateIOThread(1)) {
        const DWORD timeout = 3000;
        setsockopt(gamePeer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        setsockopt(nmPeer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        DispatchObservation result{CreateEventA(nullptr, TRUE, FALSE, nullptr),
                                   CreateEventA(nullptr, TRUE, FALSE, nullptr),
                                   CreateEventA(nullptr, TRUE, FALSE, nullptr)};
        auto* game = new GameDispatchProbe(gameHandle, result);
        auto* nm = new authsvrt::netmarble::CNMSocket(nmHandle, 1, 2);
        const auto readExact = [](SOCKET peer, void* buffer, int size) {
            auto* next = static_cast<char*>(buffer);
            while (size != 0) {
                const int count = recv(peer, next, size, 0);
                if (count <= 0) return false;
                next += count;
                size -= count;
            }
            return true;
        };
        const auto sendLogin = [gamePeer]() {
            const char request[] = {26, 0, 1, 9, 0, 0, 0, 'f', 'i', 'x', 't', 'u', 'r', 'e', 0,
                                    'm', 'o', 'c', 'k', 0, 127, 0, 0, 1, 0x34, 0x12};
            return send(gamePeer, request, sizeof(request), 0) == sizeof(request);
        };
        const auto readResult = [gamePeer, &readExact](char flag, char uid = 0) {
            char bytes[21];
            const char expected[21]{21, 0, 1, 9, 0, 0, 0, uid, 0, 0, 0, flag};
            return readExact(gamePeer, bytes, sizeof(bytes)) && std::memcmp(bytes, expected, sizeof(bytes)) == 0;
        };

        game->Initialize();
        char startup[8];
        const char registerServer[] = {6, 0, 8, 116, 0, 1};
        Check(readExact(gamePeer, startup, sizeof(startup)) &&
              send(gamePeer, registerServer, sizeof(registerServer), 0) == sizeof(registerServer) &&
              sendLogin() && readResult(9),
              "game Netmarble login reports peer unavailable");
        nm->Initialize();
        NMPACKET handshake{};
        NMPACKET request{};
        Check(readExact(nmPeer, &handshake, sizeof(handshake)) && handshake.opcode == 1001 &&
              sendLogin() && readExact(nmPeer, &request, sizeof(request)) && request.opcode == 1053 &&
              std::memcmp(request.data + 4, "fixture", sizeof("fixture")) == 0,
              "game login reaches the registered Netmarble connection");

        const auto sendReply = [nmPeer, &request](std::uint32_t opcode) {
            request.opcode = opcode;
            return send(nmPeer, reinterpret_cast<const char*>(&request), sizeof(request), 0) == sizeof(request);
        };
        NMPACKET rejections[] = {request, request};
        rejections[0].opcode = 1601;
        rejections[1].opcode = 1603;
        const auto* rejectionBytes = reinterpret_cast<const char*>(rejections);
        constexpr int fragment = 120;
        constexpr int remaining = sizeof(rejections) - fragment;
        fd_set gameRead{};
        FD_SET(gamePeer, &gameRead);
        timeval shortWait{0, 25000};
        Check(send(nmPeer, rejectionBytes, fragment, 0) == fragment &&
              select(0, &gameRead, nullptr, nullptr, &shortWait) == 0 &&
              send(nmPeer, rejectionBytes + fragment, remaining, 0) == remaining &&
              readResult(2) && readResult(9) && sendReply(1604) && readResult(3),
              "Netmarble fragmented and coalesced rejection replies preserve order and result codes");
        std::memcpy(request.data + 0xB7, "000101", sizeof("000101"));
        if (billing) {
            using authsvrt::billing::CBillingLogin;
            using authsvrt::protocol::BILLINGPACKET;
            const auto readable = [](SOCKET peer) {
                fd_set sockets;
                FD_ZERO(&sockets);
                FD_SET(peer, &sockets);
                timeval wait{};
                return select(0, &sockets, nullptr, nullptr, &wait);
            };
            Check(sendReply(1054) && readResult(9), "Netmarble success reports unavailable Billing before lookup");
            setsockopt(billingPeer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
            auto* billingSocket = new authsvrt::billing::CBillingSocket(billingHandle, "inix", 1);
            billingSocket->Initialize();
            BILLINGPACKET packet{};
            Check(readExact(billingPeer, &packet, sizeof(packet)) && ntohl(packet.opcode) == 12 &&
                  readExact(billingPeer, &packet, sizeof(packet)) && ntohl(packet.opcode) == 4,
                  "Billing peer sends both startup records");
            const auto readBillingLogin = [billingPeer, &readExact, &packet]() {
                return readExact(billingPeer, &packet, sizeof(packet)) && ntohl(packet.opcode) == 8 &&
                    std::memcmp(packet.userId, "fixture", sizeof("fixture")) == 0 &&
                    std::memcmp(packet.userNumber, "77", sizeof("77")) == 0 &&
                    std::memcmp(packet.userIp, "127.0.0.1", sizeof("127.0.0.1")) == 0 &&
                    std::strspn(std::string(packet.session, sizeof(packet.session)).c_str(), "0123456789ABCDEFabcdef") ==
                        sizeof(packet.session);
            };
            Check(sendReply(1054) && readBillingLogin() && readable(gamePeer) == 0 && game->UserCount() == 0,
                  "Netmarble Billing handoff sends the correlated request and waits for the peer reply");
            Check(sendReply(1054), "mock submits a duplicate pending account");
            std::memcpy(request.data + 4, "blocked", sizeof("blocked"));
            Check(sendReply(1054) && readResult(5) && readable(billingPeer) == 0,
                  "duplicate pending account is silent and blocked account returns zero UID");
            std::memcpy(request.data + 4, "missing", sizeof("missing"));
            Check(sendReply(1054) && readResult(0), "Billing preflight database failure returns zero UID and result");
            std::memcpy(request.data + 0xB7, "991231", sizeof("991231"));
            Check(sendReply(1054) && readResult(7), "Billing preflight underage result returns zero UID");
            std::memcpy(request.data + 4, "fixture", sizeof("fixture"));
            std::memcpy(request.data + 0xB7, "000101", sizeof("000101"));

            BILLINGPACKET wrongAccount = packet;
            std::memcpy(wrongAccount.userId, "unknown", sizeof("unknown"));
            packet.result = htonl(2);
            const auto sendBillingReply = [billingPeer](const BILLINGPACKET& frame) {
                return send(billingPeer, reinterpret_cast<const char*>(&frame), sizeof(frame), 0) == sizeof(frame);
            };
            BILLINGPACKET marker = packet;
            std::memcpy(marker.userId, "billing-marker", sizeof("billing-marker"));
            CBillingLogin::Pending pending{};
            char markerSession[33];
            Check(CBillingLogin::Queue(marker.userId, pending, markerSession) == CBillingLogin::QueueResult::Queued &&
                  sendBillingReply(wrongAccount) && sendBillingReply(packet) && sendBillingReply(marker) &&
                  WaitForBillingConsumption(marker.userId, timeout) && readable(gamePeer) == 0 &&
                  game->UserCount() == 0,
                  "unmatched replies are ignored and a rejection consumes the pending account silently");
            CBillingLogin::Take(marker.userId, pending);
            Check(sendReply(1054) && readBillingLogin() && sendBillingReply(packet) &&
                  readResult(1, 77) && game->UserCount() == 1,
                  "accepted Billing login admits the correlated game client");
            char kick[7];
            const char expectedKick[] = {7, 0, 4, 9, 0, 0, 0};
            Check(sendReply(1054) && readBillingLogin() && sendBillingReply(packet) &&
                  readExact(gamePeer, kick, sizeof(kick)) && std::memcmp(kick, expectedKick, sizeof(kick)) == 0 &&
                  readResult(4, 77) && game->UserCount() == 0 && result.loginLogs == 1 &&
                  readable(billingPeer) == 0,
                  "duplicate active Billing UID evicts the old client and reports result 4");

            const char returnedSession[] = "ABCDEF00000000000000000000000042";
            Check(sendReply(1054) && readBillingLogin(), "Billing starts a new session after duplicate eviction");
            std::memcpy(packet.session, returnedSession, sizeof(packet.session));
            Check(sendBillingReply(packet) && readResult(1, 77), "game socket admits the returned Billing session");
            char logout[] = {31, 0, 2, 8, 0, 0, 0, 77, 0, 0, 0, 127, 0, 0, 2,
                             0x34, 0x12, 0, 0, 0, 0, 0, 100, 0, 0, 0, 115, 0, 0, 0, 1};
            const char query[] = {8, 0, 5, 1, 0, 0, 0, 116};
            char counts[12];
            Check(send(gamePeer, logout, sizeof(logout), 0) == sizeof(logout) &&
                  send(gamePeer, query, sizeof(query), 0) == sizeof(query) &&
                  readExact(gamePeer, counts, sizeof(counts)) && game->UserCount() == 1 && readable(billingPeer) == 0,
                  "unmatched client ID leaves the Billing session active");

            logout[3] = 9;
            char gameEnd[196]{};
            gameEnd[3] = 2;
            std::memcpy(gameEnd + 0x28, returnedSession, sizeof(packet.session));
            std::memcpy(gameEnd + 0x48, "inix", 4);
            std::memcpy(gameEnd + 0x60, "fixture", sizeof("fixture"));
            std::memcpy(gameEnd + 0x88, "127.0.0.1", sizeof("127.0.0.1"));
            gameEnd[0xAF] = 1;
            Check(send(gamePeer, logout, sizeof(logout), 0) == sizeof(logout) &&
                  send(gamePeer, query, sizeof(query), 0) == sizeof(query) &&
                  readExact(gamePeer, counts, sizeof(counts)) && game->UserCount() == 0,
                  "matched logout removes the Billing user");
            if (extended) {
                Check(readable(billingPeer) == 0, "extended logout leaves the Billing peer untouched");
            } else {
                Check(readExact(billingPeer, &packet, sizeof(packet)) &&
                      std::memcmp(&packet, gameEnd, sizeof(gameEnd)) == 0,
                      "ordinary logout sends byte-exact GAMEEND using the stored Billing session and IPv4");
            }
            billingSocket->Close();
            billingSocket->Release();
            Check(sendReply(1054) && readResult(9), "closing Billing clears the active peer");
        } else {
            Check(sendReply(1054) && readResult(1, 77) && game->UserCount() == 1 && result.loginLogs == 1,
                  "local Netmarble completion admits the account and writes the database login record");
            char kick[7];
            const char expectedKick[] = {7, 0, 4, 9, 0, 0, 0};
            Check(sendReply(1054) && readExact(gamePeer, kick, sizeof(kick)) &&
                  std::memcmp(kick, expectedKick, sizeof(kick)) == 0 && readResult(4, 77) &&
                  game->UserCount() == 0 && result.loginLogs == 1,
                  "duplicate local Netmarble login kicks the old client before replying with result 4");
            std::memcpy(request.data + 4, "blocked", sizeof("blocked"));
            Check(sendReply(1054) && readResult(5, 77), "blocked Netmarble account retains its UID in result 5");
            std::memcpy(request.data + 4, "missing", sizeof("missing"));
            Check(sendReply(1054) && readResult(0), "Netmarble database failure returns result 0");
            std::memcpy(request.data + 0xB7, "991231", sizeof("991231"));
            Check(sendReply(1054) && readResult(7), "underage Netmarble account returns result 7");
        }
        nm->Close();
        nm->Release();
        Check(sendLogin() && readResult(9), "closing Netmarble clears the active peer");
        game->Close();
        game->Release();
        if (WaitForSingleObject(result.destroyed, timeout) != WAIT_OBJECT_0) {
            std::fputs("FAILED: Netmarble routing did not release the game socket\n", stderr);
            ExitProcess(1);
        }
        CIOSocket::CloseIOThread();
        CIOSocket::WaitThread();
        CloseHandle(result.running);
        CloseHandle(result.resume);
        CloseHandle(result.destroyed);
    } else {
        Check(false, "Netmarble routing loopback and runtime initialize");
        if (gameHandle != INVALID_SOCKET) closesocket(gameHandle);
        if (nmHandle != INVALID_SOCKET) closesocket(nmHandle);
        if (billingHandle != INVALID_SOCKET) closesocket(billingHandle);
    }
    if (gamePeer != INVALID_SOCKET) closesocket(gamePeer);
    if (nmPeer != INVALID_SOCKET) closesocket(nmPeer);
    if (billingPeer != INVALID_SOCKET) closesocket(billingPeer);
    flags = savedFlags;
    WSACleanup();
}

void CheckProtocolDispatch(bool game, bool extended = false)
{
    using authsvrt::auth::CServer;
    using authsvrt::net::CIOSocket;
    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for protocol dispatch test");
        return;
    }

    auto& systemFlags = authsvrt::config::CAuthConfig::s_nSystem;
    const auto previousFlags = systemFlags;
    if (extended) systemFlags |= 4U;
    auto& eventFlags = authsvrt::config::CAuthConfig::s_nEvent;
    const auto previousEvents = eventFlags;
    if (game) eventFlags |= 2U;
    SOCKET peer;
    const SOCKET accepted = OpenLoopbackPair(peer);
    if (accepted != INVALID_SOCKET && CIOSocket::CreateIOThread(1)) {
        const DWORD timeout = 3000;
        DispatchObservation result{CreateEventA(nullptr, TRUE, FALSE, nullptr),
                                   CreateEventA(nullptr, TRUE, FALSE, nullptr),
                                   CreateEventA(nullptr, TRUE, FALSE, nullptr)};
        CIOSocket* socket = game ? static_cast<CIOSocket*>(new GameDispatchProbe(accepted, result))
                                : static_cast<CIOSocket*>(new CommandDispatchProbe(accepted, result));
        socket->Initialize();
        setsockopt(peer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        const auto receive = [peer](const char* expected, std::size_t size) {
            std::vector<char> reply(size);
            std::size_t used = 0;
            while (used < size) {
                const int count = recv(peer, reply.data() + used, static_cast<int>(size - used), 0);
                if (count <= 0) break;
                used += count;
            }
            return used == size && std::memcmp(reply.data(), expected, size) == 0;
        };
        if (game) {
            const char expected[] = {8, 0, 0, 1, 0x78, 0x56, 0x34, 0x12};
            Check(receive(expected, sizeof(expected)),
                  "game startup bytes arrive through the overlapped send queue");
            const char query[] = {8, 0, 5, 0x78, 0x56, 0x34, 0x12, 116};
            const unsigned char initial[] = {12, 0, 2, 0x78, 0x56, 0x34, 0x12, 116, 0xFF, 0xFF, 0xFF, 0xFF};
            if (!extended) {
                Check(send(peer, query, sizeof(query), 0) == sizeof(query) &&
                      receive(reinterpret_cast<const char*>(initial), sizeof(initial)),
                      "game user query exposes the initial negative counts as words");
            }
            const char registerAndQuery[] = {6, 0, 8, 116, 0, 1, 8, 0, 5, 0x78, 0x56, 0x34, 0x12, 116};
            const char registered[] = {12, 0, 2, 0x78, 0x56, 0x34, 0x12, 116, 0, 0, 0, 0};
            Check(send(peer, registerAndQuery, sizeof(registerAndQuery), 0) == sizeof(registerAndQuery) &&
                  receive(registered, sizeof(registered)),
                  "registering a game server clears both counts before a user query");
            if (extended) {
                const auto relogin = [peer](std::uint32_t uid, std::uint8_t address, std::uint8_t type) {
                    char frame[26];
                    authsvrt::protocol::PacketWriter writer(frame, sizeof(frame));
                    writer.Word(sizeof(frame));
                    writer.Byte(3);
                    writer.Dword(9);
                    writer.Dword(uid);
                    writer.Dword(0x0000007FU | (std::uint32_t{address} << 24));
                    writer.Word(0x1234);
                    writer.Byte(type);
                    writer.Dword(11);
                    writer.Dword(123456);
                    return send(peer, frame, sizeof(frame), 0) == sizeof(frame);
                };
                const char active[] = {12, 0, 2, 0x78, 0x56, 0x34, 0x12, 116, 3, 0, 3, 0};
                Check(relogin(42, 1, 0x10) && relogin(42, 2, 0x10) &&
                      relogin(43, 1, 0x20) && relogin(44, 3, 0) &&
                      send(peer, query, sizeof(query), 0) == sizeof(query) &&
                      receive(active, sizeof(active)) &&
                      authsvrt::auth::CSocket::PaidUserCount() == 2 &&
                      authsvrt::auth::CSocket::MaxPaidUserCount() == 2 &&
                      authsvrt::auth::CSocket::IndexedAddressCount() == 2,
                      "extended relogin counts paid UIDs and indexes duplicate-UID IPs with the native masks");
            } else {
                const char relogin[] = {26, 0, 3, 9, 0, 0, 0, 42, 0, 0, 0, 127, 0, 0, 1,
                                        0x34, 0x12, 1, 0, 0, 0, 0, 0, 0, 0, 0};
                const char active[] = {12, 0, 2, 0x78, 0x56, 0x34, 0x12, 116, 1, 0, 1, 0};
                Check(send(peer, relogin, sizeof(relogin), 0) == sizeof(relogin) &&
                      send(peer, relogin, sizeof(relogin), 0) == sizeof(relogin) &&
                      send(peer, query, sizeof(query), 0) == sizeof(query) &&
                      receive(active, sizeof(active)) && authsvrt::auth::CSocket::UserCount() == 1,
                      "ordinary relogin retains one UID and updates current and peak counts once");
                authsvrt::auth::CSocket::ResetServer(1);
                const char allUsers[] = {7, 0, 6, 0x78, 0x56, 0x34, 0x12};
                const char allReplies[] = {
                    12, 0, 2, 0x78, 0x56, 0x34, 0x12, 1, 0, 0, 0, 0,
                    12, 0, 2, 0x78, 0x56, 0x34, 0x12, 101, 0, 0, 0, 0,
                    15, 0, 3, 0x78, 0x56, 0x34, 0x12, 1, 0, 1, 0, 1, 2, 3, 4
                };
                Check(send(peer, allUsers, sizeof(allUsers), 0) == sizeof(allUsers) &&
                      receive(allReplies, sizeof(allReplies)),
                      "all-user response stops at each group's first negative slot and sends the account summary");
            }
            const auto logout = [peer](std::uint32_t clientId, std::uint8_t type) {
                char frame[31];
                authsvrt::protocol::PacketWriter writer(frame, sizeof(frame));
                writer.Word(sizeof(frame));
                writer.Byte(2);
                writer.Dword(clientId);
                writer.Dword(42);
                writer.Dword(0x0100007F);
                writer.Word(0x1234);
                writer.Byte(type);
                writer.Dword(11);
                writer.Dword(100);
                writer.Dword(115);
                return writer.Byte(1) && writer.Remaining() == 0 &&
                    send(peer, frame, sizeof(frame), 0) == sizeof(frame);
            };
            const char unmatched[] = {12, 0, 2, 0x78, 0x56, 0x34, 0x12, 116,
                                      static_cast<char>(extended ? 3 : 1), 0, static_cast<char>(extended ? 3 : 1), 0};
            Check(logout(99, extended ? 0x10 : 0) && send(peer, query, sizeof(query), 0) == sizeof(query) &&
                  receive(unmatched, sizeof(unmatched)) && result.logoutLogs == 1 &&
                  result.expiryCalls == (extended ? 1 : 0) && result.pcRoomCalls == (extended ? 0 : 1) &&
                  (!extended || authsvrt::auth::CSocket::IndexedAddressCount() == 1),
                  "logout accounts independently of client ID ownership");
            const char removed[] = {12, 0, 2, 0x78, 0x56, 0x34, 0x12, 116,
                                    static_cast<char>(extended ? 2 : 0), 0, static_cast<char>(extended ? 3 : 1), 0};
            Check(logout(9, 0) && send(peer, query, sizeof(query), 0) == sizeof(query) &&
                  receive(removed, sizeof(removed)) && result.logoutLogs == 2 &&
                  result.pcRoomCalls == (extended ? 0 : 2) &&
                  authsvrt::auth::CSocket::UserCount() == (extended ? 2 : 0) &&
                  (!extended || authsvrt::auth::CSocket::PaidUserCount() == 1),
                  "matching logout decrements the current counts based on the stored user");
            const auto sendLogin = [peer](std::uint8_t id, const char* account, const char* password,
                                          std::uint32_t address = 0x0100007F) {
                    const auto size = 15 + std::strlen(account) + std::strlen(password);
                    char frame[64];
                    authsvrt::protocol::PacketWriter writer(frame, size);
                    writer.Word(static_cast<std::uint16_t>(size));
                    writer.Byte(1);
                    writer.Dword(id);
                    writer.String(account);
                    writer.String(password);
                    writer.Dword(address);
                    return writer.Word(0x1234) && writer.Remaining() == 0 &&
                        send(peer, frame, static_cast<int>(size), 0) == static_cast<int>(size);
                };
            const auto receiveLogin = [&receive](char id, char uid, char resultCode, std::uint8_t type = 0,
                                                  std::uint32_t expiry = 0, std::uint8_t companyId = 0) {
                    const char response[21]{21, 0, 1, id, 0, 0, 0, uid, 0, 0, 0, resultCode,
                        static_cast<char>(type), static_cast<char>(expiry), static_cast<char>(expiry >> 8),
                        static_cast<char>(expiry >> 16), static_cast<char>(expiry >> 24),
                        static_cast<char>(companyId)};
                    return receive(response, sizeof(response));
                };
            if (!extended) {
                Check(sendLogin(9, "missing", "fixture") && receiveLogin(9, 0, 2) &&
                      sendLogin(9, "blocked", "fixture") && receiveLogin(9, 77, 5) &&
                      sendLogin(9, "young", "fixture") && receiveLogin(9, 77, 3) &&
                      sendLogin(9, "tester", "wrong") && receiveLogin(9, 77, 1) &&
                      authsvrt::auth::CSocket::UserCount() == 0 && result.loginLogs == 0,
                      "ordinary login preserves result codes and leaves rejected UIDs inactive");
                Check(sendLogin(9, "tester", "fixture") && receiveLogin(9, 77, 1) &&
                      authsvrt::auth::CSocket::UserCount() == 1 && result.loginLogs == 1,
                      "ordinary login registers an accepted UID and logs once");
                const char displaced[] = {7, 0, 4, 9, 0, 0, 0};
                Check(sendLogin(10, "tester", "fixture") && receive(displaced, sizeof(displaced)) &&
                      receiveLogin(10, 77, 4) && authsvrt::auth::CSocket::UserCount() == 0 &&
                      result.loginLogs == 1,
                      "duplicate login displaces the old client without registering its replacement");
            } else {
                Check(sendLogin(9, "young", "fixture") && receiveLogin(9, 77, 7) &&
                      sendLogin(9, "tester", "wrong") && receiveLogin(9, 77, 3) &&
                      sendLogin(9, "expired", "fixture") && receiveLogin(9, 77, 6) &&
                      result.expiredLoginUpdates == 1,
                      "extended login checks age, password and expired account entitlement");
                Check(sendLogin(9, "credit", "fixture", 0x0900007F) &&
                      receiveLogin(9, 77, 1, 0x10, 0x7FFFFFFF, 11) &&
                      authsvrt::auth::CSocket::UserCount() == 3 &&
                      authsvrt::auth::CSocket::PaidUserCount() == 2 && result.loginLogs == 1,
                      "extended login reserves a company IP and returns company entitlement");
                const char displaced[] = {7, 0, 4, 9, 0, 0, 0};
                Check(sendLogin(10, "credit", "fixture", 0x0900007F) &&
                      receive(displaced, sizeof(displaced)) && receiveLogin(10, 77, 4, 0x80, 100, 0) &&
                      authsvrt::auth::CSocket::UserCount() == 2 &&
                      authsvrt::auth::CSocket::PaidUserCount() == 1 && result.loginLogs == 1,
                      "occupied IP falls back to account credit and duplicate displacement debits paid count");
            }
        } else {
            const auto exchange = [peer, &receive](const char* request, const char* expected) {
                const auto size = static_cast<int>(std::strlen(request));
                return send(peer, request, size, 0) == size && receive(expected, std::strlen(expected));
            };
            Check(exchange("0000002A bogus\r", "0000002A -Wrong Command\r\n"),
                  "unknown command returns the native uppercase key and CRLF response");
            Check(exchange("30 login\r", "00000030 -Wrong ID\r\n") &&
                  exchange("31 login bad-name Fixture Value\r", "00000031 -Wrong ID\r\n") &&
                  exchange("32 login invalidLength Fixture Value\r", "00000032 -None ID\r\n") &&
                  result.commandLoginLookups == 0,
                  "command login rejects malformed or out-of-range IDs before lookup");
            Check(exchange("33 login missing Fixture Value\r", "00000033 -None ID\r\n") &&
                  exchange("34 login <Fixture> fixture Value\r", "00000034 -Wrong PWD\r\n") &&
                  exchange("35 LOGIN <Fixture> Fixture Value\r", "00000035 +OK\r\n") &&
                  result.commandLoginLookups == 3,
                  "command login preserves missing-ID and case-sensitive password replies");
            Check(exchange("36 login \x80" "x Fixture Value\r", "00000036 -None ID\r\n") &&
                  exchange("37 login \x80 Fixture Value\r", "00000037 -Wrong ID\r\n") &&
                  result.commandLoginLookups == 4,
                  "command login accepts a paired high byte and rejects an incomplete pair");
            Check(exchange("2B resetserver 100\r", "0000002B 0\r\n") &&
                  exchange("2C resetserver 101\r", "0000002C 1\r\n"),
                  "reset rejects an invalid slot and accepts a valid slot");
            Check(exchange("2D serverstatus\r",
                           "0000002D -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 ;"
                           "0 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 -1 \r\n"),
                  "server status formats two groups with native separators and trailing spaces");
        }
        const char gameFrames[] = {4, 0, 14, 'a', 4, 0, 15, 'b'};
        const char commandFrames[] = "\n1 registerco one\r\n2 REGISTERCO two\r";
        const int size = game ? sizeof(gameFrames) : sizeof(commandFrames) - 1;
        const bool posted = send(peer, game ? gameFrames : commandFrames, size, 0) == size &&
            WaitForSingleObject(result.running, timeout) == WAIT_OBJECT_0;
        Check(posted && result.matches == 2 && CServer::PendingPacket() == 1,
              "deferred callbacks receive both original frames and count the in-progress job");
        socket->Close();
        socket->Release();
        Check(WaitForSingleObject(result.destroyed, 0) == WAIT_TIMEOUT,
              "socket stays alive while the deferred callback owns a reference");
        SetEvent(result.resume);
        if (WaitForSingleObject(result.destroyed, timeout) != WAIT_OBJECT_0) {
            std::fputs("FAILED: protocol dispatch did not release its socket\n", stderr);
            ExitProcess(1);
        }
        CIOSocket::CloseIOThread();
        CIOSocket::WaitThread();
        Check(CServer::PendingPacket() == 0, "protocol dispatch drains the pending count");
        if (game) {
            Check(authsvrt::auth::CSocket::UserCount() == 0 &&
                  authsvrt::auth::CSocket::MaxUserCount() == (extended ? 3 : 1) &&
                  authsvrt::auth::CSocket::GetUserSize(1, 15) == 0,
                  "game close drops owned users and clears slot counts while retaining the process peak");
            if (extended) {
                Check(authsvrt::auth::CSocket::PaidUserCount() == 1 &&
                      authsvrt::auth::CSocket::IndexedAddressCount() == 2,
                      "native game close leaves paid totals and IP membership intact");
            }
        }
        CloseHandle(result.running);
        CloseHandle(result.resume);
        CloseHandle(result.destroyed);
    } else {
        Check(false, "protocol dispatch loopback and completion port initialize");
        if (accepted != INVALID_SOCKET) closesocket(accepted);
    }
    if (peer != INVALID_SOCKET) closesocket(peer);
    systemFlags = previousFlags;
    eventFlags = previousEvents;
    WSACleanup();
}

void CheckGameCopyRouting()
{
    using authsvrt::net::CIOSocket;
    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for character-copy routing");
        return;
    }

    SOCKET sourcePeer, destinationPeer, survivingPeer;
    const SOCKET sourceSocket = OpenLoopbackPair(sourcePeer);
    const SOCKET destinationSocket = OpenLoopbackPair(destinationPeer);
    const SOCKET survivingSocket = OpenLoopbackPair(survivingPeer);
    if (sourceSocket != INVALID_SOCKET && destinationSocket != INVALID_SOCKET &&
        survivingSocket != INVALID_SOCKET && CIOSocket::CreateIOThread(1)) {
        const DWORD timeout = 3000;
        setsockopt(sourcePeer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        setsockopt(destinationPeer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        setsockopt(survivingPeer, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        const HANDLE sourceDestroyed = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        const HANDLE destinationDestroyed = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        const HANDLE survivingDestroyed = CreateEventA(nullptr, TRUE, FALSE, nullptr);
        auto* source = new FixtureGameSocket(sourceSocket, sourceDestroyed);
        auto* destination = new FixtureGameSocket(destinationSocket, destinationDestroyed);
        auto* surviving = new FixtureGameSocket(survivingSocket, survivingDestroyed);
        const auto sourceId = static_cast<std::uint32_t>(source->Id());
        Check(destination->Id() < surviving->Id(), "copy destination has the first socket ID in the registry map");
        source->Initialize();
        surviving->Initialize();
        destination->Initialize();

        const auto readExact = [](SOCKET peer, char* output, int length) {
            while (length > 0) {
                const int received = recv(peer, output, length, 0);
                if (received <= 0) return false;
                output += received;
                length -= received;
            }
            return true;
        };
        const auto receive = [&readExact](SOCKET peer, const char* expected, int length) {
            char bytes[32];
            return readExact(peer, bytes, length) && std::memcmp(bytes, expected, length) == 0;
        };
        const auto sendExact = [](SOCKET peer, const char* bytes, int length) {
            return send(peer, bytes, length, 0) == length;
        };
        const auto closeFixture = [timeout](FixtureGameSocket* socket, HANDLE destroyed, const char* role) {
            socket->Close();
            socket->Release();
            if (WaitForSingleObject(destroyed, timeout) != WAIT_OBJECT_0) {
                std::fprintf(stderr, "FAILED: character-copy %s did not release its socket\n", role);
                ExitProcess(1);
            }
            CloseHandle(destroyed);
        };
        char greeting[8];
        const char destinationRegistration[] = {6, 0, 8, 116, 0, 1};
        const char query[] = {8, 0, 5, 1, 0, 0, 0, 116};
        const char counts[] = {12, 0, 2, 1, 0, 0, 0, 116, 0, 0, 0, 0};
        Check(readExact(sourcePeer, greeting, sizeof(greeting)) &&
              readExact(survivingPeer, greeting, sizeof(greeting)) &&
              readExact(destinationPeer, greeting, sizeof(greeting)) &&
              sendExact(survivingPeer, destinationRegistration, sizeof(destinationRegistration)) &&
              sendExact(survivingPeer, query, sizeof(query)) &&
              receive(survivingPeer, counts, sizeof(counts)) &&
              sendExact(destinationPeer, destinationRegistration, sizeof(destinationRegistration)) &&
              sendExact(destinationPeer, query, sizeof(query)) &&
              receive(destinationPeer, counts, sizeof(counts)),
              "both copy destinations register the same server ID in reverse socket-ID order");

        char request[] = {21, 0, 12, 9, 0, 0, 0, 116, 4, 3, 2, 1, 'O', 'l', 'd', 0, 'N', 'e', 'w', 0, 'x'};
        char forwarded[] = {23, 0, 8, 0, 0, 0, 0, 9, 0, 0, 0, 4, 3, 2, 1, 'O', 'l', 'd', 0, 'N', 'e', 'w', 0};
        std::memcpy(forwarded + 3, &sourceId, sizeof(sourceId));
        Check(sendExact(sourcePeer, request, sizeof(request)) &&
              receive(destinationPeer, forwarded, sizeof(forwarded)) &&
              sendExact(survivingPeer, query, sizeof(query)) && receive(survivingPeer, counts, sizeof(counts)),
              "copy request goes only to the first socket in ID-map order with the rewritten source ID");
        char answer[] = {11, 0, 13, 0, 0, 0, 0, 9, 0, 2, 0};
        std::memcpy(answer + 3, &sourceId, sizeof(sourceId));
        const char answerPayload[] = {7, 0, 9, 9, 0, 2, 0};
        Check(sendExact(destinationPeer, answer, sizeof(answer)) &&
              receive(sourcePeer, answerPayload, sizeof(answerPayload)),
              "copy answer routes by socket ID and forwards the opaque payload byte-for-byte");
        answer[0] = 7;
        const char emptyAnswer[] = {3, 0, 9};
        Check(sendExact(destinationPeer, answer, 7) && receive(sourcePeer, emptyAnswer, sizeof(emptyAnswer)),
              "copy answer accepts an empty payload after the socket ID");
        answer[0] = sizeof(answer);

        closeFixture(destination, destinationDestroyed, "first destination");
        request[3] = 10;
        forwarded[7] = 10;
        Check(sendExact(sourcePeer, request, sizeof(request)) && receive(survivingPeer, forwarded, sizeof(forwarded)),
              "copy request routes to the surviving match after the first destination closes");
        answer[7] = 10;
        const char survivingAnswer[] = {7, 0, 9, 10, 0, 2, 0};
        Check(sendExact(survivingPeer, answer, sizeof(answer)) &&
              receive(sourcePeer, survivingAnswer, sizeof(survivingAnswer)),
              "the surviving destination can route a copy answer back to the source");

        request[3] = 9;
        request[7] = 117;
        const char missingReply[] = {8, 0, 9, 9, 0, 0, 0, 5};
        Check(sendExact(sourcePeer, request, sizeof(request)) &&
              receive(sourcePeer, missingReply, sizeof(missingReply)),
              "missing copy destination replies to the requester with result 5");

        closeFixture(source, sourceDestroyed, "source");
        Check(sendExact(survivingPeer, answer, sizeof(answer)) &&
              sendExact(survivingPeer, query, sizeof(query)) && receive(survivingPeer, counts, sizeof(counts)),
              "copy answer drops silently when the source socket ID has disconnected");
        closeFixture(surviving, survivingDestroyed, "surviving destination");
        CIOSocket::CloseIOThread();
        CIOSocket::WaitThread();
    } else {
        Check(false, "three loopback game sockets and IOCP initialize for character-copy routing");
        if (sourceSocket != INVALID_SOCKET) closesocket(sourceSocket);
        if (destinationSocket != INVALID_SOCKET) closesocket(destinationSocket);
        if (survivingSocket != INVALID_SOCKET) closesocket(survivingSocket);
    }
    if (sourcePeer != INVALID_SOCKET) closesocket(sourcePeer);
    if (destinationPeer != INVALID_SOCKET) closesocket(destinationPeer);
    if (survivingPeer != INVALID_SOCKET) closesocket(survivingPeer);
    WSACleanup();
}

void CheckPeerReconnect()
{
    using authsvrt::billing::CBillingSocket;
    using authsvrt::config::CAuthConfig;
    using authsvrt::net::CIOSocket;
    using authsvrt::netmarble::CNMSocket;

    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        Check(false, "Winsock starts for peer lifecycle");
        return;
    }
    const auto savedFlags = CAuthConfig::s_nSystem;
    const auto savedBillingHost = CAuthConfig::s_strBillingSvr;
    const auto savedNMHost = CAuthConfig::s_strNMAuthSvr;
    const auto savedBillingPort = CAuthConfig::s_nBillingPort;
    const auto savedNMPort = CAuthConfig::s_nNMAuthPort;
    const auto bindLoopback = [](int& port) {
        const SOCKET socket = ::socket(AF_INET, SOCK_STREAM, 0);
        if (socket == INVALID_SOCKET) return socket;
        sockaddr_in endpoint{};
        endpoint.sin_family = AF_INET;
        endpoint.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        auto* address = reinterpret_cast<sockaddr*>(&endpoint);
        int length = sizeof(endpoint);
        if (bind(socket, address, length) == 0 && getsockname(socket, address, &length) == 0) {
            port = ntohs(endpoint.sin_port);
            return socket;
        }
        closesocket(socket);
        return INVALID_SOCKET;
    };
    const auto acceptWithin = [](SOCKET listener, long seconds, long microseconds = 0) {
        fd_set readers;
        FD_ZERO(&readers);
        FD_SET(listener, &readers);
        timeval timeout{seconds, microseconds};
        return select(0, &readers, nullptr, nullptr, &timeout) == 1 ?
            accept(listener, nullptr, nullptr) : INVALID_SOCKET;
    };
    const auto closeIfOpen = [](SOCKET socket) {
        if (socket != INVALID_SOCKET) closesocket(socket);
    };

    CAuthConfig::s_strBillingSvr = CAuthConfig::s_strNMAuthSvr = "127.0.0.1";
    const SOCKET billing = bindLoopback(CAuthConfig::s_nBillingPort);
    const SOCKET netmarble = bindLoopback(CAuthConfig::s_nNMAuthPort);
    if (billing != INVALID_SOCKET && netmarble != INVALID_SOCKET && CIOSocket::CreateIOThread(1)) {
        CAuthConfig::s_nSystem = 0x80;
        Check(CBillingSocket::Start() && CNMSocket::Start(), "peer starts skip disabled System masks");
        CAuthConfig::s_nSystem = 0x88;
        Check(!CBillingSocket::Start(), "enabled Billing propagates initial connection refusal");
        Check(listen(billing, 1) == 0 && listen(netmarble, 1) == 0 &&
              CBillingSocket::Start() && CNMSocket::Start(), "enabled peers connect to their configured listeners");

        HANDLE waitThread = CreateThread(nullptr, 0, RunWaitThread, nullptr, 0, nullptr);
        Check(waitThread != nullptr, "wait thread drives the peer reconnect timers");
        const SOCKET firstBilling = acceptWithin(billing, 1);
        const SOCKET firstNM = acceptWithin(netmarble, 1);
        Check(firstBilling != INVALID_SOCKET && firstNM != INVALID_SOCKET, "both initial peer connections arrive");
        const DWORD disconnected = GetTickCount();
        closeIfOpen(firstBilling);
        closeIfOpen(firstNM);

        const SOCKET nextBilling = acceptWithin(billing, 8);
        const DWORD billingElapsed = GetTickCount() - disconnected;
        Check(nextBilling != INVALID_SOCKET && billingElapsed >= 4900 && billingElapsed <= 8000,
              "Billing reconnects after its five-second close delay");
        closeIfOpen(nextBilling);
        CBillingSocket::Stop();

        const SOCKET nextNM = acceptWithin(netmarble, 8);
        const DWORD nmElapsed = GetTickCount() - disconnected;
        Check(nextNM != INVALID_SOCKET && nmElapsed >= 9900 && nmElapsed <= 14000,
              "Netmarble reconnects after its ten-second close delay");
        CNMSocket::Stop();
        closeIfOpen(nextNM);
        const SOCKET afterStop = acceptWithin(billing, 0, 500000);
        Check(afterStop == INVALID_SOCKET, "Billing stop suppresses a subsequent reconnect");
        closeIfOpen(afterStop);

        CIOSocket::CloseIOThread();
        if (waitThread == nullptr) {
            CIOSocket::WaitThread();
        } else {
            if (WaitForSingleObject(waitThread, 3000) != WAIT_OBJECT_0) {
                std::fputs("FAILED: peer lifecycle did not retire IOCP workers\n", stderr);
                ExitProcess(1);
            }
            CloseHandle(waitThread);
        }
    } else {
        Check(false, "loopback listeners and IOCP initialize for peer lifecycle");
    }
    closeIfOpen(billing);
    closeIfOpen(netmarble);
    CAuthConfig::s_nSystem = savedFlags;
    CAuthConfig::s_strBillingSvr = savedBillingHost;
    CAuthConfig::s_strNMAuthSvr = savedNMHost;
    CAuthConfig::s_nBillingPort = savedBillingPort;
    CAuthConfig::s_nNMAuthPort = savedNMPort;
    WSACleanup();
}

void CheckTimerOwnership()
{
    using authsvrt::net::CIOSocket;
    if (!CIOSocket::CreateIOThread(2)) {
        Check(false, "IOCP starts two workers");
        return;
    }

    TimerObservation due{CreateEventA(nullptr, TRUE, FALSE, nullptr)};
    TimerObservation pending{CreateEventA(nullptr, TRUE, FALSE, nullptr)};
    auto* delayed = new TimerProbe(pending);
    delayed->AddTimer(60000, 7);
    delayed->Release();
    auto* immediate = new TimerProbe(due);
    immediate->AddTimer(0, 42);
    immediate->Release();

    Check(WaitForSingleObject(due.destroyed, 0) == WAIT_TIMEOUT &&
          WaitForSingleObject(pending.destroyed, 0) == WAIT_TIMEOUT,
          "queued timers retain their objects after the general reference is released");
    HANDLE waitThread = CreateThread(nullptr, 0, RunWaitThread, nullptr, 0, nullptr);
    if (waitThread != nullptr) {
        Check(WaitForSingleObject(due.destroyed, 3000) == WAIT_OBJECT_0,
              "timer completion releases the last reference after callback");
    } else {
        Check(false, "wait thread starts");
    }

    Check(CIOSocket::CloseIOThread(), "shutdown signals the wait thread");
    if (waitThread != nullptr) {
        if (WaitForSingleObject(waitThread, 3000) != WAIT_OBJECT_0) {
            std::fputs("FAILED: IOCP shutdown did not retire workers\n", stderr);
            ExitProcess(1);
        }
        CloseHandle(waitThread);
    } else {
        CIOSocket::WaitThread();
    }

    Check(due.calls == 2 && due.id == 43,
          "a callback can rearm its timer before releasing the current timer reference");
    Check(WaitForSingleObject(pending.destroyed, 0) == WAIT_OBJECT_0 && pending.calls == 0,
          "shutdown releases a pending timer without calling OnTimer");
    CloseHandle(due.destroyed);
    CloseHandle(pending.destroyed);
}

std::string WriteFixture()
{
    char directory[MAX_PATH] = {};
    char path[MAX_PATH] = {};
    GetTempPathA(MAX_PATH, directory);
    GetTempFileNameA(directory, "acg", 0, path);
    std::FILE* file = std::fopen(path, "wb");
    const char data[] =
        "; comment\r\n"
        "Name = Value ignored trailing tokens\n"
        "Quoted = \"hello\"\"world\"\n"
        "Single = 'it''s'\n"
        "Enabled = YeS\n"
        "Empty = ''\n"
        "Number = -17\n"
        "Duplicate = first\n"
        "Duplicate = second\n"
        "SubNet = ((\"10.0.0.0\" \"255.0.0.0\") (\"127.0.0.1\" \"255.255.255.255\"))\n"
        "BadList = (one,two)\n";
    std::fwrite(data, 1, sizeof(data) - 1, file);
    std::fclose(file);
    return path;
}

} // namespace

int RunGameCopyCaptureFixture(const char* portText, const char* dsn)
{
    using authsvrt::auth::CLogin;
    using authsvrt::auth::CServer;
    using authsvrt::config::CAuthConfig;
    using authsvrt::database::CDB;
    using authsvrt::net::CIOSocket;

    char* end;
    const long port = std::strtol(portText, &end, 10);
    if (*end != '\0' || port <= 0 || port > 65535) return 1;

    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) return 1;
    if (!CAuthConfig::OpenFixture()) {
        WSACleanup();
        return 1;
    }
    CAuthConfig::s_nPort = static_cast<int>(port);
    CAuthConfig::s_vSubNet = {{htonl(INADDR_LOOPBACK), htonl(INADDR_NONE)}};

    const bool useDatabase = dsn && *dsn;
    if (useDatabase) {
        const std::string connection = std::string("DSN=") + dsn + ";Trusted_Connection=Yes;";
        if (!CDB::OpenFixture(connection.c_str())) {
            WSACleanup();
            return 1;
        }
    }

    CServer listener;
    bool listening = false;
    if (CIOSocket::CreateIOThread(1)) {
        if (useDatabase) CLogin::Start();
        listening = listener.Start();
        if (!listening) CIOSocket::CloseIOThread();
        CIOSocket::WaitThread();
        listener.Stop();
        CServer::Shutdown();
        if (useDatabase) CLogin::Stop();
    }
    if (useDatabase) CDB::Close();
    WSACleanup();
    return listening ? 0 : 1;
}

int RunCommandLoginCaptureFixture(const char* portText, const char* dsn)
{
    using authsvrt::auth::CCmdServer;
    using authsvrt::auth::CLogin;
    using authsvrt::config::CAuthConfig;
    using authsvrt::database::CDB;
    using authsvrt::net::CIOSocket;

    char* end;
    const long port = std::strtol(portText, &end, 10);
    if (*end != '\0' || port <= 0 || port > 65535 || !dsn) return 1;

    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) return 1;
    CAuthConfig::s_nCmdPort = static_cast<int>(port);
    CAuthConfig::s_vCmdSubNet = {{htonl(INADDR_LOOPBACK), htonl(INADDR_NONE)}};

    bool listening = false;
    CCmdServer listener;
    const std::string connection = std::string("DSN=") + dsn + ";Trusted_Connection=Yes;";
    if (CDB::OpenFixture(connection.c_str())) {
        if (CIOSocket::CreateIOThread(1)) {
            CLogin::Start();
            listening = listener.Start();
            if (!listening) CIOSocket::CloseIOThread();
            CIOSocket::WaitThread();
            listener.Stop();
            CLogin::Stop();
        }
        CDB::Close();
    }
    WSACleanup();
    return listening ? 0 : 1;
}

int RunScreenBoundaryCapture()
{
    using authsvrt::gui::ScreenBuffer;
    using authsvrt::system::CLog;
    using authsvrt::system::LOG_ERR;
    using authsvrt::system::LOG_INFO;
    using authsvrt::system::LOG_NORMAL;

    HWND window = CreateWindowExA(0, "STATIC", "", WS_POPUP, 0, 0, 2200, 1200,
                                  nullptr, nullptr, GetModuleHandleA(nullptr), nullptr);
    if (!window) return 1;

    ScreenBuffer status;
    status.Open(80, 20);
    status.Add(0, "%s", std::string(79, 'A').c_str());
    status.Add(0, "%s", std::string(80, 'B').c_str());
    status.Add(0, "%s", std::string(81, 'C').c_str());
    bool captured = status.CaptureFixture(window, "formatted.emf");
    status.Empty();
    status.Add(0, "%s", "After clear");
    captured = status.CaptureFixture(window, "after-clear.emf") && captured;

    auto& log = CLog::Screen();
    log.Open(200, 50);
    for (int i = 0; i <= 50; ++i) LOG_NORMAL("rollover %02d", i);
    LOG_INFO("%s", std::string(199, 'I').c_str());
    LOG_NORMAL("%s", std::string(200, 'N').c_str());
    LOG_ERR("%s", std::string(201, 'E').c_str());
    CLog::Flush();
    captured = log.CaptureFixture(window, "log-rollover.emf") && captured;

    HDC dc = GetDC(window);
    TEXTMETRICA metric{};
    const bool measured = dc && GetTextMetricsA(dc, &metric) && metric.tmHeight > 0;
    if (dc) ReleaseDC(window, dc);
    const bool resized = measured && SetWindowPos(window, nullptr, 0, 0, 2200,
                                                   3 * metric.tmHeight + metric.tmHeight / 2,
                                                   SWP_NOMOVE | SWP_NOZORDER);
    captured = resized && log.CaptureFixture(window, "log-viewport.emf") && captured;
    DestroyWindow(window);
    return captured ? 0 : 1;
}

class RetainedIOObject final : public authsvrt::net::CIOObject {
    void OnFree() override {}
};

int RunExceptionLogCapture()
{
    using authsvrt::system::CIOException;
    using authsvrt::system::ELOG;

    if (!CIOException::IsEnable() || CIOException::Enable() || !CIOException::Disable()) return 1;
    if (CIOException::IsEnable() || CIOException::Disable()) return 1;
    ELOG("disabled diagnostic\n");
    RetainedIOObject disabled;
    disabled.Release();
    disabled.Release();

    if (!CIOException::Enable() || !CIOException::IsEnable()) return 1;
    ELOG("fixture %d\nsecond line\n", 42);
    return 0;
}

int RunEBreakCapture()
{
    using authsvrt::system::CIOException;
    using authsvrt::system::EBREAK;
    if (!CIOException::Disable()) return 1;
    EBREAK();
    if (!CIOException::Enable()) return 1;
    RetainedIOObject enabled;
    enabled.Release();
    enabled.Release();
    Sleep(1100);
    EBREAK();
    return 0;
}

LONG WINAPI ContinueFixtureException(EXCEPTION_POINTERS*)
{
    FILE* marker = nullptr;
    if (fopen_s(&marker, "previous-filter.txt", "ab") == 0) {
        std::fputs("chained\n", marker);
        std::fclose(marker);
    }
    return EXCEPTION_CONTINUE_EXECUTION;
}

int RunExceptionFilterCapture(const char* test)
{
    using authsvrt::system::CIOException;
    const bool reserved = std::strstr(test, "Reserved") != nullptr;
    const bool disabled = std::strstr(test, "Disabled") != nullptr;
    const DWORD code = reserved ? 0xE0000001 : 0xE0000042;
    if (disabled) CIOException::Disable();
    if (std::strncmp(test, "Structured", 10) == 0) {
        __try {
            RaiseException(code, 0, 0, nullptr);
        } __except (CIOException::Filter(GetExceptionInformation())) {
            return 0;
        }
        return 2;
    }

    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(ContinueFixtureException);
    CIOException::InstallUnhandledFilter();
    RaiseException(code, 0, 0, nullptr);
    // The previous filter resumes the first eligible exception. The second
    // must skip reporting and chaining and reach the Windows default handler.
    RaiseException(code, 0, 0, nullptr);
    return 2;
}

int main()
{
    if (const char* filter = std::getenv("AUTHSVRT_EXCEPTION_FILTER_CASE")) return RunExceptionFilterCapture(filter);
    if (std::getenv("AUTHSVRT_EBREAK_CAPTURE")) return RunEBreakCapture();
    if (std::getenv("AUTHSVRT_EXCEPTION_LOG_CAPTURE")) return RunExceptionLogCapture();
    if (std::getenv("AUTHSVRT_SCREEN_BOUNDARY_CAPTURE")) return RunScreenBoundaryCapture();
    if (std::getenv("AUTHSVRT_SHUTDOWN_CAPTURE_ODBC")) {
        return authsvrt::gui::Run(GetModuleHandleA(nullptr), SW_HIDE);
    }
    if (const char* port = std::getenv("AUTHSVRT_GAME_COPY_CAPTURE_PORT")) {
        return RunGameCopyCaptureFixture(port, std::getenv("AUTHSVRT_GAME_COPY_CAPTURE_DSN"));
    }
    if (const char* port = std::getenv("AUTHSVRT_COMMAND_LOGIN_CAPTURE_PORT")) {
        return RunCommandLoginCaptureFixture(port, std::getenv("AUTHSVRT_COMMAND_LOGIN_CAPTURE_DSN"));
    }
    if (const char* fixture = std::getenv("AUTHSVRT_ODBC_FIXTURE_DATABASE")) {
        CheckCommandSqlFixture(fixture);
        if (failures == 0) std::puts("AuthSvrT disposable ODBC command fixture passed");
        return failures == 0 ? 0 : 1;
    }

    const std::string path = WriteFixture();
    authsvrt::config::CConfig config;
    Check(config.Open(path.c_str()), "fixture opens");
    Check(std::strcmp(config.Get("name"), "Value") == 0, "lookup is case-insensitive and trailing tokens are ignored");
    Check(std::strcmp(config.Get("Quoted"), "hello\"world") == 0, "doubled double quote is unescaped");
    Check(std::strcmp(config.Get("Single"), "it's") == 0, "doubled single quote is unescaped");
    Check(config.GetBool("Enabled"), "yes is true case-insensitively");
    Check(config.GetBool("Empty", true), "empty bool returns caller default");
    Check(config.GetInt("Number") == -17, "negative integer parses");
    Check(std::strcmp(config.Get("Duplicate"), "first") == 0, "first duplicate wins");
    Check(std::strcmp(config.Get("Missing", "fallback"), "fallback") == 0, "missing value returns default");
    Check(config.GetTimeStamp() != 0, "running PE timestamp is available");

    std::vector<std::vector<std::string> > rows;
    Check(config.GetListValues("SubNet", rows), "nested list is available");
    Check(rows.size() == 2, "nested list has two rows");
    Check(rows.size() > 1 && rows[0].size() == 2 && rows[1].size() == 2, "subnet rows have address and mask");
    Check(!config.GetListValues("BadList", rows), "comma inside list is invalid");

    config.Close();
    Check(std::strcmp(config.Get("Name", "cleared"), "cleared") == 0, "Close clears parsed values");
    DeleteFileA(path.c_str());

    unsigned char password[80] = "secret";
    char desKey[] = "rkakrnl";
    authsvrt::compat::DesKeyInit(desKey);
    const int encryptedLength = authsvrt::compat::DesWriteBlockEx(password, 6);
    const unsigned char expected[] = {0x49, 0xC6, 0xD8, 0xC2, 0x78, 0x52, 0x33, 0x11};
    Check(encryptedLength == 8, "DES adds PKCS-style block padding");
    Check(std::memcmp(password, expected, sizeof(expected)) == 0, "DES credential ciphertext matches the recovered algorithm");
    authsvrt::compat::DesKeyInit(desKey);
    const int decryptedLength = authsvrt::compat::DesReadBlockEx(password, encryptedLength);
    password[decryptedLength] = 0;
    Check(decryptedLength == 6 && std::strcmp(reinterpret_cast<char*>(password), "secret") == 0, "DES credential round trip matches");

    using namespace authsvrt::database;
    Check(kSqlStatementCount == 60, "all 60 native SQL call-site literals are cataloged");
    Check(FindSqlStatement(0x42D770) == &kSqlStatements[0], "SQL lookup resolves the first original address");
    Check(FindSqlStatement(0x42FF7C) == &kSqlStatements[59], "SQL lookup resolves the last original address");
    Check(FindSqlStatement(0xDEADBEEF) == nullptr, "SQL lookup rejects an unknown address");
    for (std::size_t index = 1; index < kSqlStatementCount; ++index) {
        Check(kSqlStatements[index - 1].originalAddress < kSqlStatements[index].originalAddress,
              "SQL catalog addresses remain strictly ordered and unique");
    }
    Check(std::strcmp(FindSqlStatement(0x42DB38)->text,
        "INSERT INTO Login ( ID, PWD, Birth) VALUES ( '%s', ?, '%s')") == 0,
        "bound password insert retains exact native SQL spelling and spacing");
    Check(FindSqlStatement(0x42DB38)->execution == SqlExecution::ExecuteInsertUnique,
        "bound password insert retains duplicate-sensitive execution");
    Check(FindSqlStatement(0x42F2B0)->execution == SqlExecution::ExecuteNoData,
        "password change retains no-data execution semantics");

    unsigned char loginPassword[] = {'s', 'e', 'c', 'r', 'e', 't'};
    const unsigned char encodedLoginPassword[] = {0xFE, 0x1F, 0xFC, 0xB0, 0x1F, 0x79};
    authsvrt::auth::EncodePassword(loginPassword, sizeof(loginPassword));
    Check(std::memcmp(loginPassword, encodedLoginPassword, sizeof(loginPassword)) == 0,
        "Login password row-36 encoding matches the original lookup table");
    authsvrt::auth::DecodePassword(loginPassword, sizeof(loginPassword));
    Check(std::memcmp(loginPassword, "secret", sizeof(loginPassword)) == 0,
        "Login password row-36 decoding restores the original bytes");
    Check(sizeof(authsvrt::auth::CLogin) == 52, "CLogin retains its native 52-byte layout");
    Check(offsetof(authsvrt::auth::CLogin, m_nLife) == 0x30, "CLogin cache lifetime retains its native offset");

    Check(sizeof(authsvrt::system::CRWLock) == 24, "CRWLock retains its native 24-byte layout");
    authsvrt::system::CRWLock lock;
    lock.ReadLock();
    Check(!lock.WriteTryLock(), "CRWLock rejects a writer while a reader owns the lock");
    lock.ReadUnlock();
    Check(lock.WriteTryLock(), "CRWLock accepts an uncontended writer");
    lock.WriteUnlock();

    HANDLE acquired = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    LockThreadContext lockContext = {&lock, acquired};
    lock.ReadLock();
    HANDLE thread = CreateThread(nullptr, 0, AcquireWriter, &lockContext, 0, nullptr);
    Check(WaitForSingleObject(acquired, 25) == WAIT_TIMEOUT,
        "CRWLock blocks a writer behind an active reader");
    lock.ReadUnlock();
    Check(WaitForSingleObject(acquired, 2000) == WAIT_OBJECT_0,
        "CRWLock wakes a queued writer after the final reader leaves");
    WaitForSingleObject(thread, 2000);
    CloseHandle(thread);

    ResetEvent(acquired);
    lock.WriteLock();
    thread = CreateThread(nullptr, 0, AcquireReader, &lockContext, 0, nullptr);
    Check(WaitForSingleObject(acquired, 25) == WAIT_TIMEOUT,
        "CRWLock blocks a reader behind an active writer");
    lock.WriteUnlock();
    Check(WaitForSingleObject(acquired, 2000) == WAIT_OBJECT_0,
        "CRWLock wakes a queued reader after the writer leaves");
    WaitForSingleObject(thread, 2000);
    CloseHandle(thread);
    CloseHandle(acquired);

    CheckBufferPool();
    CheckPacketCodec();
    CheckCommandRequest();
    CheckReceiveFraming();
    CheckTimerOwnership();
    CheckSocketReceive(false);
    CheckSocketReceive(true);
    CheckListener();
    CheckApplicationListeners(true);
    CheckApplicationListeners(false);
    CheckProtocolDispatch(false);
    CheckProtocolDispatch(true);
    CheckProtocolDispatch(true, true);
    CheckNetmarbleTransport();
    CheckNetmarbleRouting(true);
    CheckNetmarbleRouting(true, true);
    CheckNetmarbleRouting(false);
    CheckBillingTransport();
    CheckPeerReconnect();
    CheckGameCopyRouting();
    if (failures == 0) std::puts("AuthSvrT local tests passed");
    return failures == 0 ? 0 : 1;
}
