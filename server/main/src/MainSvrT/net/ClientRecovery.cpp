#include "ClientConnection.h"

#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/world/GeneratedItems.h"
#include "mainsvrt/net/CompletionTimer.h"
#include "mainsvrt/net/PlayerPropertySave.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/CocoonForm.h"

#include <algorithm>
#include <new>

namespace mainsvrt {
namespace {

constexpr DWORD recoveryTimerInterval = 1000;
constexpr DWORD playerRecoveryTimerKind = 1;
constexpr std::uint32_t hpRecoveryInterval = 6000;
constexpr std::uint32_t mpRecoveryInterval = 12000;
constexpr std::uint32_t hpRecoveryLimit = 40;
constexpr std::uint32_t mpRecoveryLimit = 20;
constexpr std::int32_t mentorMoneyMinimum = 100;

} // namespace

bool CClientListener::ScheduleRecovery()
{
    try {
        if (!waitLoop_) return false;
        if (!recoveryTimer_) {
            const auto generation = recoveryGeneration_;
            recoveryTimer_ = std::make_unique<CIOCompletionTimer>(port_, *waitLoop_, [this, generation](DWORD kind) {
                if (kind == playerRecoveryTimerKind) OnRecoveryTimer(generation);
            });
        }
        return recoveryTimer_->Schedule(recoveryTimerInterval, playerRecoveryTimerKind);
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void CClientListener::OnRecoveryTimer(std::uint64_t generation)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!waitLoop_ || generation != recoveryGeneration_) {
        return;
    }

    // Reachable original kind1 (452620): unlink deleted residents before per-player work.
    playerRegistry_.RemoveDeleted();
    VisitNpcScenarios();

    for (auto entry = loadedCharacterSessions_.begin(); entry != loadedCharacterSessions_.end();) {
        const auto client = FindLoadedCharacter(entry->first);
        ++entry;
        if (client && !client->finishAfterWrite) {
            const auto character = client->loadedCharacter;
            const bool recovered = RecoverVitals(*client);
            // Output callbacks may retire/release a client during recovery.
            if (client->loadedCharacter != character || character->deleting) continue;
            auto& pendingMentorMoney = character->pendingMentorMoney;
            if (static_cast<std::int32_t>(pendingMentorMoney) >= mentorMoneyMinimum) {
                const auto pending = pendingMentorMoney;
                pendingMentorMoney = 0;
                std::uint32_t recipients[2]{};
                // The original walks only the leading consecutive type1/2 rows.
                for (const auto& relation : character->mentoring) {
                    if (relation.type != 1 && relation.type != 2) break;
                    recipients[relation.type - 1] = relation.characterId;
                }
                static constexpr std::int32_t rates[4][3] = {{11,50,5},{9,36,10},{7,22,15},{5,8,20}};
                const auto levelBand = (std::min)((static_cast<int>(character->properties.level) - 1) / 10, 3);
                for (unsigned i = 0; i < 2; ++i) {
                    if (!recipients[i]) continue;
                    const auto recipient = FindLoadedCharacter(recipients[i]);
                    if (!recipient || !recipient->loadedCharacter || recipient->loadedCharacter->mentorRewardLimit) continue;
                    const auto product = static_cast<std::int32_t>(pending * static_cast<std::uint32_t>(rates[levelBand][i]));
                    const auto amount = (std::min)(product / 100, rates[levelBand][2]);
                    protocol::InventoryItem reward;
                    if (CreateGeneratedItem(itemDefinitions_, config_.country, config_.itemVersion,
                        GeneratedItemRequest{31, 0, amount, -1}, reward) != GeneratedItemStatus::Created) continue;
                    bool queued = true;
                    if (InsertOwnedItem(*recipient, reward, protocol::mentoring_wire::insertReason, queued, false) == 1)
                        recipient->loadedCharacter->pendingMentorReward += reward.quantity;
                }
            }
            if (!recovered) {
                Retire(*client);
            }
        }
    }

    if (!ScheduleRecovery()) {
        log_.Add(CLog::Error, "Could not schedule player recovery.");
    }
}

bool CClientListener::RecoverVitals(Connection& client)
{
    const auto character = client.loadedCharacter;
    auto& profile = *character;
    if (!VisitStateMarkers(client)) return false;
    const auto now = tickSource_();
    if (profile.propertySaveCounter.Visit()) {
        // Normal loaded visits save before protection, KO/revival and vital recovery.
        // The original continues after a failed one-way Data write.
        QueuePlayerPropertySave(database_, client.characterId, profile);
    }
    if (client.entryProtected && now >= client.nextAttackAt) {
        ClearEntryProtection(client, now);
    }
    const auto recoverTail = [&] {
        if (!RecoverResting(client,now)) return false;
        if (client.loadedCharacter != character || character->deleting) return true;
        if (!RecoverRunning(client)) return false;
        const bool general = RecoverGeneralState(client,now);
        if (client.loadedCharacter != character || character->deleting || client.socket == INVALID_SOCKET) return general;
        const bool cooked=RecoverCooking(client,now);
        if (client.loadedCharacter != character || character->deleting || client.socket == INVALID_SOCKET)
            return cooked && general;
        const bool paired = VisitPairedPvp(client);
        if (client.loadedCharacter != character || character->deleting || client.socket == INVALID_SOCKET)
            return paired && cooked && general;
        const bool rage = RecoverCocoonTransformation(client, now);
        if (client.loadedCharacter != character || character->deleting || client.socket == INVALID_SOCKET)
            return rage && paired && cooked && general;
        return VisitCocoonGrowth(client, CocoonGrowthSource::Recovery) && rage && paired && cooked && general;
    };
    if (profile.knockedOut) {
        return (now < client.revivalDeadline || BeginRevival(client)) && recoverTail();
    }
    auto& vitals = profile.properties;
    if (now >= client.nextHpRecovery) {
        client.nextHpRecovery = now + hpRecoveryInterval;
        const auto maximum = profile.MaximumHp();
        if (vitals.currentHp < maximum) {
            const auto amount = (std::min)(maximum / 100, hpRecoveryLimit);
            vitals.currentHp = (std::min)(vitals.currentHp + amount, maximum);
            const auto notice = protocol::EncodePropertyWord(protocol::character_property::currentHp,
                                                              static_cast<std::uint16_t>(vitals.currentHp));
            if (!QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) ||
                !QueuePartyMemberHealth(client, maximum)) {
                return false;
            }
        }
    }

    if (now >= client.nextMpRecovery) {
        client.nextMpRecovery = now + mpRecoveryInterval;
        const std::uint32_t maximum = profile.MaximumMp();
        if (vitals.currentMp < maximum) {
            const auto amount = (std::min)(maximum / 100, mpRecoveryLimit);
            vitals.currentMp = (std::min)(vitals.currentMp + amount, maximum);
            const auto notice = protocol::EncodePropertyWord(protocol::character_property::currentMp,
                                                              static_cast<std::uint16_t>(vitals.currentMp));
            if (!QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true)) {
                return false;
            }
        }
    }
    return recoverTail();
}

} // namespace mainsvrt
