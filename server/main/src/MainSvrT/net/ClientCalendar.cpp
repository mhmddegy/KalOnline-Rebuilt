#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/system/PopulationCensus.h"

#include <ctime>

namespace mainsvrt {

bool CClientListener::ScheduleCalendar(CIOWaitLoop& waitLoop, DWORD delay)
{
    return waitLoop.Schedule(delay, [this, &waitLoop] { OnCalendarTimer(waitLoop); });
}

void CClientListener::OnCalendarTimer(CIOWaitLoop& waitLoop)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (socket_ == INVALID_SOCKET || !calendar_.Running()) return;
    const auto sampledTick = calendar_.ReadTicks();
    calendar_.Advance(sampledTick, config_.systemFlags, config_.eventFlags, [this, sampledTick](CCalendar::Event event) {
        if (event == CCalendar::Event::Keepalive) SendKeepalives();
        if (event == CCalendar::Event::Census) SendPopulationCensus();
        if (event == CCalendar::Event::Minute) {
            // 40A820 -> 4117E0: every crossed minute uses this callback's sampled tick.
            guildRegistry_.Expire(sampledTick);
            const auto retired=guildRegistry_.ExpireAlliances(static_cast<std::uint32_t>(std::time(nullptr)));
            const auto packet=protocol::EncodeGuildAllianceExpired();
            for (const auto& alliance:retired) {
                database_.DeleteGuildAlliance(alliance.id);
                for (const auto recipient:alliance.recipients) {
                    const auto found=clients_.find(recipient);
                    if (found==clients_.end()) continue;
                    const auto owner=found->second;
                    if (!owner->finishAfterWrite && !QueueOutput(*owner,packet.data(),static_cast<DWORD>(packet.size()),true))
                        Retire(*owner);
                }
                log_.Add(CLog::Normal,"CAlliance::Expire() Alliance's expired. (AID:%d)",static_cast<int>(alliance.id));
            }
            DecayCombatRoles();
        }
        // The separate original second/minute/event services remain individually owned gaps.
    });
    ScheduleCalendar(waitLoop, calendar_.Delay(sampledTick));
}

void CClientListener::SendPopulationCensus()
{
    PopulationCensus census;
    playerRegistry_.Visit([&](const CharacterProfile& profile) {
        // Retained deleted owners contribute until the one-second registry sweep.
        // Quest FishTrap/shop bits live on the shared profile, independent of a connection lookup.
        census.Add(profile.properties.level, profile.characterClass, profile.GeneralState());
    });
    // Existing listener ownership is stronger than the original census lock: population
    // logs remain inside this lock. Currency mutations use an independent atomic counter.
    PublishPopulationCensus(census, log_, [this] { return CurrencyChange(); },
        [this](const PopulationCensus::Row& totals, std::int32_t currency) {
            database_.InsertStatistics(totals, currency);
        });
}

} // namespace mainsvrt
