#include "mainsvrt/net/StartupPeer.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/MailboxSend.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/GuildRegistry.h"

#include <array>
#include <thread>
#include <vector>

namespace {

struct Event {
    Event() : handle(CreateEventA(nullptr, TRUE, FALSE, nullptr)) {}
    ~Event() { if (handle) CloseHandle(handle); }
    Event(const Event&) = delete;
    Event& operator=(const Event&) = delete;

    const HANDLE handle;
};

struct Socket {
    explicit Socket(SOCKET socket) : handle(socket) {}
    ~Socket() { if (handle != INVALID_SOCKET) closesocket(handle); }
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    const SOCKET handle;
};

struct MessageWindow {
    MessageWindow() : handle(CreateWindowExA(0, "STATIC", nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr)) {}
    ~MessageWindow() { if (handle) DestroyWindow(handle); }
    MessageWindow(const MessageWindow&) = delete;
    MessageWindow& operator=(const MessageWindow&) = delete;

    const HWND handle;
};

class WorkerGate final : public mainsvrt::CIOCompletionTarget {
public:
    bool Enter(mainsvrt::CIOCompletionPort& port)
    {
        return entered_.handle && release_.handle && port.Post(*this, 0)
            && WaitForSingleObject(entered_.handle, 3000) == WAIT_OBJECT_0;
    }

    void Release() { SetEvent(release_.handle); }

    void OnCompletion(bool, DWORD, OVERLAPPED*) noexcept override
    {
        SetEvent(entered_.handle);
        WaitForSingleObject(release_.handle, 5000);
    }

private:
    Event entered_;
    Event release_;
};

bool WaitForPending(const mainsvrt::CStartupPeer& peer, unsigned expected)
{
    const ULONGLONG start = GetTickCount64();
    while (peer.PendingOutput() != expected) {
        if (GetTickCount64() - start >= 3000) {
            return false;
        }
        Sleep(1);
    }
    return true;
}

bool ReadExactly(SOCKET socket, std::vector<std::uint8_t>& bytes)
{
    std::size_t received = 0;
    while (received < bytes.size()) {
        const int count = recv(socket, reinterpret_cast<char*>(bytes.data() + received),
                               static_cast<int>(bytes.size() - received), 0);
        if (count <= 0) {
            return false;
        }
        received += count;
    }
    return true;
}

bool ListenOnLoopback(SOCKET listener, sockaddr_in& address)
{
    address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    int addressSize = sizeof address;
    return listener != INVALID_SOCKET &&
        bind(listener, reinterpret_cast<const sockaddr*>(&address), addressSize) == 0 &&
        listen(listener, 1) == 0 &&
        getsockname(listener, reinterpret_cast<sockaddr*>(&address), &addressSize) == 0;
}

bool TestPeerOutput(bool cancel)
{
    const Socket listener(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    Event stop;
    sockaddr_in address = {};
    if (!stop.handle || !ListenOnLoopback(listener.handle, address)) {
        return false;
    }

    WorkerGate gate;
    mainsvrt::CIOCompletionPort port;
    mainsvrt::CStartupPeer peer;
    if (!port.Open(1) || peer.Connect("127.0.0.1", ntohs(address.sin_port), stop.handle)
        != mainsvrt::CStartupPeer::Result::Connected || !peer.UseCompletionPort(port)) {
        return false;
    }
    const Socket remote(accept(listener.handle, nullptr, nullptr));
    const DWORD timeout = 3000;
    if (remote.handle == INVALID_SOCKET ||
        setsockopt(remote.handle, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof timeout) != 0 ||
        !gate.Enter(port)) {
        gate.Release();
        return false;
    }

    const std::array<std::uint8_t, 3> first{{3, 0, 57}};
    const std::vector<std::uint8_t> second(6000, 0xA5);
    const std::vector<std::uint8_t> third(500, 0xB6);
    const auto total = static_cast<unsigned>(first.size() + second.size() + third.size());
    const bool queued = peer.Write(first.data(), static_cast<int>(first.size())) &&
        peer.Write(second.data(), static_cast<int>(second.size())) &&
        peer.Write(third.data(), static_cast<int>(third.size())) &&
        peer.PendingOutput() == total;
    if (!queued) {
        gate.Release();
        return false;
    }

    if (cancel) {
        Event closed;
        if (!closed.handle) {
            gate.Release();
            return false;
        }
        std::thread closer([&] {
            peer.Close(true);
            SetEvent(closed.handle);
        });
        const bool retainedHead = WaitForPending(peer, static_cast<unsigned>(first.size())) &&
            WaitForSingleObject(closed.handle, 0) == WAIT_TIMEOUT;
        gate.Release();
        closer.join();
        return retainedHead && peer.PendingOutput() == 0 && !peer.Write(first.data(), static_cast<int>(first.size()));
    }

    gate.Release();
    std::vector<std::uint8_t> expected(first.begin(), first.end());
    expected.insert(expected.end(), second.begin(), second.end());
    expected.insert(expected.end(), third.begin(), third.end());
    std::vector<std::uint8_t> received(expected.size());
    return ReadExactly(remote.handle, received) && received == expected && WaitForPending(peer, 0);
}

bool SendDatabaseVersion(SOCKET socket, std::uint8_t version, std::uint16_t itemId)
{
    const std::uint8_t frame[] = {
        21, 0, 1, version, 0, 0, 0, 0,
        static_cast<std::uint8_t>(itemId), static_cast<std::uint8_t>(itemId >> 8), 0, 0,
        1, 0, 0, 0, 0, 0, 0, 0, 0
    };
    const int size = static_cast<int>(sizeof frame);
    return send(socket, reinterpret_cast<const char*>(frame), size, 0) == size;
}

bool ReadBulletinRequest(SOCKET socket)
{
    std::vector<std::uint8_t> reply(3);
    return ReadExactly(socket, reply) && reply == std::vector<std::uint8_t>{3, 0, 56};
}

bool TestDatabaseGate(mainsvrt::CDatabasePeer& peer, SOCKET socket, HANDLE stop, bool castle, bool reject)
{
    const Event finished;
    if (!finished.handle) {
        return false;
    }
    bool advanced = false;
    const Event guildLoaded;
    bool guildMatches = false;
    std::thread startup([&] {
        advanced = castle ? peer.InitializeCastleState(stop, [&](const mainsvrt::GuildSnapshot& guild) {
            guildMatches = guild.id == 1 && guild.name == "G" && guild.members.size() == 2;
            SetEvent(guildLoaded.handle);
            return guildMatches;
        }) : peer.InitializeWarState(stop);
        SetEvent(finished.handle);
    });

    const std::uint8_t requestOpcode = castle ? 57 : 58;
    const char replyOpcode = castle ? 17 : 18;
    const char terminator[] = {4, 0, replyOpcode, 0};
    std::vector<std::uint8_t> request(3);
    bool exchanged = ReadExactly(socket, request) && request == std::vector<std::uint8_t>{3, 0, requestOpcode};
    if (reject) {
        exchanged = exchanged && SendDatabaseVersion(socket, 7, 0x1234);
    } else {
        const int size = static_cast<int>(sizeof terminator);
        exchanged = exchanged && SendDatabaseVersion(socket, 6, 0x1234) && ReadBulletinRequest(socket);
        if (castle && exchanged) {
            // Independent owned-Castle row: base fields followed by the guild body.
            std::vector<std::uint8_t> row{
                0,0,17,1,1,0,0,0,1,0,0,0,0,0,0,0,6,9,
                'G',0,123,0,0,0,0,0,0,0,'H','i',0,
                'L',0,'S',0,'C',0,'T',0,'R',0,'N',0,
                3,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,
                0,0,0,0,2,2,0,0,0,'B',0,7,0,6,0,5,0,0,0,
                1,0,0,0,'A',0,120,0,1,1,9,0,0,0,0
            };
            row[0] = static_cast<std::uint8_t>(row.size());
            row[1] = static_cast<std::uint8_t>(row.size() >> 8);
            exchanged = send(socket, reinterpret_cast<const char*>(row.data()), static_cast<int>(row.size()), 0) == static_cast<int>(row.size()) &&
                WaitForSingleObject(guildLoaded.handle, 3000) == WAIT_OBJECT_0 && guildMatches;
        }
        exchanged = exchanged && WaitForSingleObject(finished.handle, 0) == WAIT_TIMEOUT && send(socket, terminator, size, 0) == size;
    }
    const bool finishedInTime = exchanged && WaitForSingleObject(finished.handle, 3000) == WAIT_OBJECT_0;
    if (!finishedInTime) {
        SetEvent(stop);
    }
    startup.join();
    return finishedInTime && advanced == !reject;
}

bool WaitForDatabaseStop(HWND window, UINT stopCommand)
{
    const auto started = GetTickCount64();
    do {
        MSG message = {};
        if (PeekMessageA(&message, window, WM_COMMAND, WM_COMMAND, PM_REMOVE)) {
            return message.wParam == stopCommand && message.lParam == 0;
        }
        Sleep(1);
    } while (GetTickCount64() - started < 3000);
    return false;
}

bool TestStackConsumptionWrites(mainsvrt::CDatabasePeer& peer, SOCKET remote)
{
    constexpr std::uint32_t ownerId = 0x10203040;
    constexpr std::uint8_t reason = 9;
    mainsvrt::protocol::InventoryItem item{0x80001236u, 40001, 0, 0, 2, 0xc5, true};
    const std::vector<std::uint8_t> decrement{
        18, 0, 8, 0x36, 0x12, 0, 0x80, 0x40, 0x30, 0x20, 0x10,
        0x41, 0x9c, 0xff, 0xff, 0xff, 0xff, 9
    };
    std::vector<std::uint8_t> received(decrement.size());
    if (!peer.PersistStackConsumption(ownerId, item, reason) || !ReadExactly(remote, received) ||
        received != decrement || peer.PersistStackConsumption(ownerId, item, 50) ||
        peer.PersistStackConsumption(0, item, reason)) {
        return false;
    }

    item.quantity = 0;
    if (peer.PersistStackConsumption(ownerId, item, reason)) {
        return false;
    }
    item.quantity = 0x80000000u;
    if (peer.PersistStackConsumption(ownerId, item, reason)) {
        return false;
    }
    item.quantity = 1;
    item.stackable = false;
    if (peer.PersistStackConsumption(ownerId, item, reason)) {
        return false;
    }
    item.stackable = true;
    const std::vector<std::uint8_t> deletion{
        30, 0, 3, 0x36, 0x12, 0, 0x80, 0x40, 0x30, 0x20, 0x10,
        0x41, 0x9c, 1, 0, 0, 0, 9, 0, 0xc5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    received.resize(deletion.size());
    return peer.PersistStackConsumption(ownerId, item, reason) && ReadExactly(remote, received) && received == deletion;
}

bool TestMailPostageDepletion(mainsvrt::CDatabasePeer& peer, SOCKET remote)
{
    constexpr std::uint32_t senderId = 0x10203040;
    const mainsvrt::protocol::MailSendResult result{0x08776655, 0x44332211, 0, 0, "FixtureRecipient", 16, {}};
    mainsvrt::protocol::InventoryItem wallet{0x1236, 40005, 0, 0, 5, 0xc5, true, true};
    const std::vector<std::uint8_t> deletion{
        30, 0, 3, 0x36, 0x12, 0, 0, 0x40, 0x30, 0x20, 0x10, 0x45, 0x9c, 5, 0, 0, 0,
        49, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    const std::vector<std::uint8_t> finalization{
        36, 0, 30, 0x55, 0x66, 0x77, 8, 1, 0x40, 0x30, 0x20, 0x10, 0x55, 0x66, 0x77, 8,
        0, 0, 0x11, 0x22, 0x33, 0x44, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    std::vector<std::uint8_t> received(deletion.size());
    if (!peer.PublishMail(senderId, result, wallet) || !ReadExactly(remote, received) || received != deletion) {
        return false;
    }
    received.resize(finalization.size());
    wallet.quantity = 4;
    return ReadExactly(remote, received) && received == finalization && !peer.PublishMail(senderId, result, wallet);
}

enum class RejectionPhase { Castle, War, Running };

bool TestSavedDestinationCreateWrite(mainsvrt::CDatabasePeer& peer, SOCKET remote)
{
    constexpr std::uint32_t ownerId = 0x10203040;
    mainsvrt::SavedDestination destination{"#", 2, 0x01020304, 0x0a0b0c0d, 0xf1f2f3f4};
    if (peer.CreateSavedDestination(ownerId, destination)) {
        return false;
    }
    destination.name = "Point1";
    const std::vector<std::uint8_t> expected{
        28, 0, 71, 0x40, 0x30, 0x20, 0x10, 0, 'P', 'o', 'i', 'n', 't', '1', 0,
        2, 4, 3, 2, 1, 0x0d, 0x0c, 0x0b, 0x0a, 0xf4, 0xf3, 0xf2, 0xf1
    };
    std::vector<std::uint8_t> received(expected.size());
    return !peer.CreateSavedDestination(0, destination) && peer.CreateSavedDestination(ownerId, destination) &&
        ReadExactly(remote, received) && received == expected;
}

bool TestWholeStorageWrites(mainsvrt::CDatabasePeer& peer, SOCKET remote)
{
    constexpr std::uint32_t itemId = 0x80001236u;
    constexpr std::uint32_t characterId = 0x10203040;
    constexpr std::uint32_t accountId = 0x50607080;
    constexpr std::int32_t quantity = 0x01020304;
    const std::vector<std::uint8_t> deposit{
        20, 0, 11, 0x36, 0x12, 0, 0x80, 0x40, 0x30, 0x20, 0x10, 0x80, 0x70, 0x60, 0x50, 0, 4, 3, 2, 1
    };
    const std::vector<std::uint8_t> withdrawal{
        16, 0, 12, 0x36, 0x12, 0, 0x80, 0x40, 0x30, 0x20, 0x10, 0, 4, 3, 2, 1
    };
    std::vector<std::uint8_t> received(deposit.size());
    if (peer.DepositStorageItem(itemId, characterId, accountId, 0) ||
        peer.DepositStorageItem(itemId, characterId, 0, quantity) ||
        !peer.DepositStorageItem(itemId, characterId, accountId, quantity) ||
        !ReadExactly(remote, received) || received != deposit) {
        return false;
    }
    received.resize(withdrawal.size());
    return !peer.WithdrawStorageItem(itemId, 0, quantity) && !peer.WithdrawStorageItem(itemId, characterId, -1) &&
        peer.WithdrawStorageItem(itemId, characterId, quantity) && ReadExactly(remote, received) && received == withdrawal;
}

bool TestDatabaseVersion(RejectionPhase rejection)
{
    const Socket listener(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
    const Event stop;
    const Event started;
    const MessageWindow window;
    sockaddr_in address = {};
    mainsvrt::CMainConfig config;
    mainsvrt::CLog log;
    mainsvrt::CIOCompletionPort port;
    mainsvrt::CDatabasePeer peer;
    if (!stop.handle || !started.handle || !window.handle || !ListenOnLoopback(listener.handle, address) || !port.Open(1)) {
        return false;
    }
    config.dbServer = "127.0.0.1";
    config.dbPort = ntohs(address.sin_port);
    config.systemFlags = 1;

    bool bootstrapped = false;
    std::thread startup([&] {
        bootstrapped = peer.Start(port, config, log, stop.handle);
        SetEvent(started.handle);
    });
    fd_set ready;
    FD_ZERO(&ready);
    FD_SET(listener.handle, &ready);
    timeval acceptTimeout = {3, 0};
    const Socket remote(select(0, &ready, nullptr, nullptr, &acceptTimeout) > 0
        ? accept(listener.handle, nullptr, nullptr) : INVALID_SOCKET);
    if (remote.handle == INVALID_SOCKET || !SendDatabaseVersion(remote.handle, 6, 12) ||
        WaitForSingleObject(started.handle, 3000) != WAIT_OBJECT_0) {
        SetEvent(stop.handle);
        startup.join();
        return false;
    }
    startup.join();

    const DWORD timeout = 3000;
    if (!bootstrapped || setsockopt(remote.handle, SOL_SOCKET, SO_RCVTIMEO,
                                   reinterpret_cast<const char*>(&timeout), sizeof timeout) != 0 ||
        !ReadBulletinRequest(remote.handle)) {
        return false;
    }
    constexpr UINT stopCommand = 32777;
    peer.Monitor(window.handle, stopCommand);
    if (!TestDatabaseGate(peer, remote.handle, stop.handle, true, rejection == RejectionPhase::Castle)) {
        return false;
    }
    if (rejection != RejectionPhase::Castle &&
        !TestDatabaseGate(peer, remote.handle, stop.handle, false, rejection == RejectionPhase::War)) {
        return false;
    }
    if (rejection == RejectionPhase::Running) {
        peer.StartDispatch();
        if (!TestStackConsumptionWrites(peer, remote.handle) || !TestSavedDestinationCreateWrite(peer, remote.handle) ||
            !TestWholeStorageWrites(peer, remote.handle) || !TestMailPostageDepletion(peer, remote.handle) ||
            !SendDatabaseVersion(remote.handle, 6, 0x1234) || !ReadBulletinRequest(remote.handle) ||
            !SendDatabaseVersion(remote.handle, 7, 0x1234)) {
            return false;
        }
    }
    char discarded = 0;
    return recv(remote.handle, &discarded, 1, 0) == SOCKET_ERROR &&
        WSAGetLastError() == WSAECONNRESET && WaitForDatabaseStop(window.handle, stopCommand);
}

} // namespace

bool RunPeerOutputTests()
{
    WSADATA data = {};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        return false;
    }
    const bool passed = TestPeerOutput(false) && TestPeerOutput(true);
    WSACleanup();
    return passed;
}

bool RunDatabaseVersionTests()
{
    WSADATA data = {};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) {
        return false;
    }
    const bool passed = TestDatabaseVersion(RejectionPhase::Castle)
        && TestDatabaseVersion(RejectionPhase::War)
        && TestDatabaseVersion(RejectionPhase::Running);
    WSACleanup();
    return passed;
}
