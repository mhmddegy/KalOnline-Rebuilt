#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/net/CompletionTimer.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/ServiceActors.h"

#include <algorithm>
#include <cstring>
#include <ctime>
#include <new>
#include <utility>

namespace mainsvrt {

CClientListener::CClientListener(CIOCompletionPort& port, CLog& log, const CMainConfig& config,
                                 CAuthPeer& auth, CDatabasePeer& database, const CWorldMaps& maps,
                                 const CItemDefinitions& itemDefinitions, const CServiceActors& serviceActors,
                                 const CSkillDefinitions& skillDefinitions, const CMonsterDefinitions& monsterDefinitions,
                                 const CItemGroups& itemGroups, TickSource tickSource, const CQuestDefinitions* quests, CalendarSources calendarSources)
    : calendar_(calendarSources), port_(port), log_(log), config_(config), auth_(auth), database_(database), maps_(maps),
      itemDefinitions_(itemDefinitions), serviceActors_(serviceActors), skillDefinitions_(skillDefinitions),
      monsterDefinitions_(monsterDefinitions), itemGroups_(itemGroups),
      quests_(quests), tickSource_(tickSource), world_(maps)
{
}

CClientListener::~CClientListener()
{
    Close();
}

void CClientListener::SeedHandshake(std::uint32_t seconds)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    random_.Seed(seconds);
}

int CClientListener::ProtocolSeed() const noexcept
{
    return protocolSeed_.load();
}

void CClientListener::SetProtocolSeed(int seed) noexcept
{
    protocolSeed_.store(seed);
}

bool CClientListener::Open(int port, CIOWaitLoop& waitLoop)
{
    std::unique_lock<std::mutex> lock(mutex_);
    if (socket_ != INVALID_SOCKET || acceptEvent_ != WSA_INVALID_EVENT) {
        return false;
    }
    if (!world_.LoadServiceActors(serviceActors_)) {
        return false;
    }
    try {
        monsterGenerator_.Start(monsterDefinitions_, tickSource_());
    } catch (const std::bad_alloc&) {
        return false;
    }
    serverStarted_ = static_cast<std::uint32_t>(std::time(nullptr));
    calendar_.Start();
    socket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_ == INVALID_SOCKET) {
        log_.Add(CLog::Error, "socket error %d", WSAGetLastError());
        monsterGenerator_.Reset();
        return false;
    }

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<u_short>(port));
    if (bind(socket_, reinterpret_cast<const sockaddr*>(&address), sizeof address) != 0) {
        log_.Add(CLog::Error, "bind error %d", WSAGetLastError());
    } else if (listen(socket_, 5) != 0) {
        log_.Add(CLog::Error, "listen error %d", WSAGetLastError());
    } else {
        acceptEvent_ = WSACreateEvent();
        if (acceptEvent_ != WSA_INVALID_EVENT && WSAEventSelect(socket_, acceptEvent_, FD_ACCEPT) == 0
            && waitLoop.Register(acceptEvent_, [this] { OnAcceptEvent(); })) {
            waitLoop_ = &waitLoop;
            if (!ScheduleRecovery()) {
                log_.Add(CLog::Error, "Could not schedule player recovery.");
                lock.unlock();
                Stop();
                return false;
            }
            // Event-created monsters also need AI and recovery when the server has
            // no configured generation areas.
            if ((!monsterDefinitions_.Areas().empty() && !ScheduleMonsterGeneration()) ||
                !ScheduleMonsterAi(monsterAiInterval) || !ScheduleMonsterRecovery()) {
                log_.Add(CLog::Error, "Could not schedule monster services.");
                lock.unlock();
                Stop();
                return false;
            }
            if (!ScheduleCalendar(waitLoop, 1000)) {
                log_.Add(CLog::Error, "Could not schedule server calendar.");
                lock.unlock();
                Stop();
                return false;
            }
            return true;
        }
        log_.Add(CLog::Error, "RegisterWait error on port %d", port);
    }
    lock.unlock();
    Close();
    return false;
}

void CClientListener::OnAcceptEvent()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    WSAResetEvent(acceptEvent_);
    if (socket_ != INVALID_SOCKET) {
        port_.Post(*this, 0);
    }
}

CClientListener::ConnectionCounts CClientListener::Counts() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return {static_cast<unsigned>(admittedClients_), peakConnections_};
}

std::size_t CClientListener::WorldPopulation() const
{
    const std::lock_guard<std::mutex> lock(mutex_);
    return world_.Count();
}

void CClientListener::OnCompletion(bool success, DWORD, OVERLAPPED*) noexcept
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!success || socket_ == INVALID_SOCKET) {
        return;
    }
    sockaddr_in address = {};
    int length = sizeof address;
    const SOCKET socket = accept(socket_, reinterpret_cast<sockaddr*>(&address), &length);
    if (socket == INVALID_SOCKET) {
        const int error = WSAGetLastError();
        if (error != WSAEWOULDBLOCK) {
            log_.Add(CLog::Error, "accept error: %d", error);
        }
        return;
    }

    std::shared_ptr<Connection> client;
    do {
        ++nextSessionId_;
    } while (!nextSessionId_ || clients_.find(nextSessionId_) != clients_.end());
    const ClientEndpoint endpoint{address.sin_addr.s_addr, address.sin_port};
    try {
        client = std::make_shared<Connection>(*this, socket, nextSessionId_, endpoint, ++nextAcceptanceOrder_);
        clients_.emplace(client->sessionId, client);
    } catch (const std::bad_alloc&) {
        if (!client) {
            closesocket(socket);
        }
        return;
    }

    const int zero = 0;
    const auto* option = reinterpret_cast<const char*>(&zero);
    setsockopt(socket, SOL_SOCKET, SO_SNDBUF, option, sizeof zero);
    setsockopt(socket, SOL_SOCKET, SO_RCVBUF, option, sizeof zero);
    if (port_.Associate(reinterpret_cast<HANDLE>(socket), *client)) {
        log_.Add(CLog::Info, "new connection in_addr(%s) port(%d) socket(%p)", inet_ntoa(address.sin_addr),
                 static_cast<int>(address.sin_port), static_cast<void*>(client.get()));
        peakConnections_ = (std::max)(peakConnections_, static_cast<unsigned>(admittedClients_) + 1);
        if (Receive(*client)) {
            if (admittedClients_ >= config_.maxUser) {
                const auto reply = CClientHandshake::MakeCloseReply(0, CClientHandshake::CloseReason::Capacity);
                QueueOutput(*client, reply.data(), static_cast<DWORD>(reply.size()));
                Retire(*client, false);
            } else {
                client->admitted = true;
                ++admittedClients_;
            }
            return;
        }
    }
    Retire(*client);
}

bool CClientListener::Receive(Connection& client)
{
    client.read = {};
    WSABUF buffer = {};
    buffer.buf = reinterpret_cast<char*>(client.buffer.data() + client.used);
    buffer.len = static_cast<ULONG>(client.buffer.size()) - client.used;
    DWORD flags = 0;
    client.readPending = WSARecv(client.socket, &buffer, 1, nullptr, &flags, &client.read, nullptr) == 0
        || WSAGetLastError() == WSA_IO_PENDING;
    return client.readPending;
}

bool CClientListener::ConsumeFrames(Connection& client)
{
    DWORD consumed = 0;
    while (client.used - consumed >= 3) {
        const auto* frame = client.buffer.data() + consumed;
        const DWORD size = protocol::ReadU16(frame);
        if (size < 3 || size > client.buffer.size()) {
            return false;
        }
        if (size > client.used - consumed) {
            break;
        }
        const auto row = static_cast<std::uint8_t>(client.receiveRow++ & 63);
        if (!DispatchClientPacket(client, row, frame, size)) {
            return false;
        }
        client.initialFrame = false;
        consumed += size;
    }
    if (consumed) {
        client.used -= consumed;
        std::memmove(client.buffer.data(), client.buffer.data() + consumed, client.used);
    }
    return true;
}

bool CClientListener::QueueOutput(Connection& client, const std::uint8_t* bytes, DWORD size, bool encode)
{
    try {
        client.output.emplace_back(bytes, bytes + size);
    } catch (const std::bad_alloc&) {
        return false;
    }
    client.pendingOutput += size;
    if (encode) {
        auto& output = client.output.back();
        for (std::size_t offset = 2; offset < output.size(); ++offset) {
            output[offset] = CClientHandshake::EncodeByte(client.sendRow, output[offset]);
        }
    }
    return client.writePending || Send(client);
}

bool CClientListener::Send(Connection& client)
{
    client.write = {};
    auto& output = client.output.front();
    WSABUF buffer = {};
    buffer.buf = reinterpret_cast<char*>(output.data() + client.sent);
    buffer.len = static_cast<ULONG>(output.size()) - client.sent;
    client.writePending = WSASend(client.socket, &buffer, 1, nullptr, 0, &client.write, nullptr) == 0
        || WSAGetLastError() == WSA_IO_PENDING;
    return client.writePending;
}

void CClientListener::OnClientCompletion(Connection& client, bool success, DWORD transferred, OVERLAPPED* operation)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const bool active = client.socket != INVALID_SOCKET && success && transferred;
    if (operation == &client.read) {
        client.readPending = false;
        if (active) {
            if (client.pendingOutput > Connection::maxPendingOutput) {
                in_addr address{};
                address.s_addr = client.endpoint.address;
                log_.Add(CLog::Normal, "close pending socket (addr %s) (bytes %d) (id %x)", inet_ntoa(address),
                         static_cast<int>(client.pendingOutput), static_cast<unsigned>(client.sessionId));
                Retire(client);
                return;
            }
            client.used += transferred;
            if (ConsumeFrames(client) && Receive(client)) {
                return;
            }
        }
    } else {
        client.writePending = false;
        if (active && !client.output.empty() && transferred <= client.output.front().size() - client.sent) {
            client.sent += transferred;
            if (client.sent == client.output.front().size()) {
                client.pendingOutput -= client.output.front().size();
                client.output.pop_front();
                client.sent = 0;
            }
            if (client.output.empty()) {
                if (client.finishAfterWrite) {
                    shutdown(client.socket, SD_BOTH);
                    Retire(client, false);
                }
                return;
            }
            if (Send(client)) {
                return;
            }
        }
    }
    Retire(client);
}

void CClientListener::CloseClient(Connection& client, bool abortive)
{
    // Original424260 invalidates the stored descriptor before virtual OnClose,
    // retaining the saved handle until player cleanup and peer writes finish.
    const auto handle = client.InvalidateSocket();
    LogoutClient(client, protocol::logout_reason::connectionClosed, false);
    if (client.admitted) {
        --admittedClients_;
        client.admitted = false;
    }
    Connection::CloseSocket(handle, abortive);
}

void CClientListener::Retire(Connection& client, bool abortive)
{
    CloseClient(client, abortive);
    if (!client.readPending && !client.writePending) {
        clients_.erase(client.sessionId);
        drained_.notify_all();
    }
}

void CClientListener::Stop()
{
    std::unique_ptr<CIOCompletionTimer> recovery;
    std::unique_lock<std::mutex> lock(mutex_);
    sessionsEnabled_ = false;
    calendar_.Stop();
    waitLoop_ = nullptr;
    ++monsterGeneration_;
    ++groundGeneration_;
    ++recoveryGeneration_;
    recovery = std::move(recoveryTimer_);
    if (recovery) recovery->Cancel();
    monsterGenerator_.Reset();
    world_.ClearMonsters();
    world_.ClearGroundItems();
    npcScenarioDeadlines_.clear();
    npcSealMask_ = 0;
    for (auto& event : sealEvents_) event.Reset();
    sealActorStates_.clear();
    retiredSealBoss_.reset();
    if (socket_ != INVALID_SOCKET) {
        closesocket(socket_);
        socket_ = INVALID_SOCKET;
    }
    for (auto entry = clients_.begin(); entry != clients_.end();) {
        auto& client = *entry->second;
        CloseClient(client, true);
        if (client.readPending || client.writePending) {
            ++entry;
        } else {
            entry = clients_.erase(entry);
        }
    }
    // A claimed worker callback can be waiting for mutex_. Let it observe the
    // invalidated generation before releasing registry or listener ownership.
    lock.unlock();
    if (recovery) {
        recovery->WaitForCallbacks();
        recovery.reset();
    }
    lock.lock();
    drained_.wait(lock, [this] { return clients_.empty(); });
    playerRegistry_.Clear();
    guildRegistry_.Clear();
    guildTrials_.clear();
}

void CClientListener::Close()
{
    Stop();
    if (acceptEvent_ != WSA_INVALID_EVENT) {
        WSACloseEvent(acceptEvent_);
        acceptEvent_ = WSA_INVALID_EVENT;
    }
}

} // namespace mainsvrt
