#include "ClientConnection.h"
#include "mainsvrt/net/ClientClock.h"
#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/system/Log.h"

namespace mainsvrt {
namespace {


constexpr unsigned missedProbeLimit = 5;

} // namespace

void CClientListener::SendKeepalives()
{
    for (auto entry = clients_.begin(); entry != clients_.end();) {
        auto& client = *entry->second;
        ++entry;
        if (!client.admitted || client.finishAfterWrite) {
            continue;
        }
        const auto packet = CClientHandshake::MakeKeepalive(client.sendRow);
        if (!QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()))) {
            Retire(client);
        } else if (++client.missedProbes >= missedProbeLimit) {
            client.finishAfterWrite = true;
        }
    }
}

bool CClientListener::HandleKeepaliveReply(Connection& client, std::uint32_t tick)
{
    if (!client.missedProbes) {
        return true;
    }
    --client.missedProbes;
    const auto observation = CorrectClientClock(tick, GetTickCount(), client.clientTickOffset);
    if (observation.action != ClientClockAction::Continue) {
        log_.Add(CLog::Normal, "[SpeedHack] UID(%d) Diff(%d) SID(%x)",
                 static_cast<int>(client.accountId), static_cast<int>(observation.difference),
                 static_cast<unsigned>(client.sessionId));
    }
    if (observation.action == ClientClockAction::Retire) {
        return CloseSession(client, CClientHandshake::CloseReason::ClockDifference, protocol::logout_reason::clockDifference);
    }
    return true;
}

} // namespace mainsvrt
