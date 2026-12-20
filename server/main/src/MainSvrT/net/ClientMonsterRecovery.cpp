#include "ClientConnection.h"

#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/system/Log.h"

#include <algorithm>
#include <new>

namespace mainsvrt {
namespace {

constexpr DWORD monsterRecoveryInterval = 1000;

} // namespace

bool CClientListener::ScheduleMonsterRecovery()
{
    try {
        const auto generation = monsterGeneration_;
        return waitLoop_->Schedule(monsterRecoveryInterval, [this, generation] { OnMonsterRecovery(generation); });
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void CClientListener::OnMonsterRecovery(std::uint64_t generation)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!waitLoop_ || socket_ == INVALID_SOCKET || generation != monsterGeneration_) {
        return;
    }

    world_.VisitMonsters([this](Monster& monster) {
        const auto now = tickSource_();
        if (monster.eggRole != MonsterEggRole::None) {
            const auto id = monster.id;
            VisitEggLifecycle(monster, now);
            if (!world_.FindMonster(id)) return;
        }
        while (monster.sealBoss && monster.currentHp && monster.ExpireSealReactiveEffect(now)) {
            const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
            BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
        }
        if (monster.sealBoss && (monster.sealBossState & 0x10000u) && now >= monster.nextAction) {
            const auto packet = protocol::EncodeMonsterRemoved(monster.id);
            BroadcastWorldSightPacket(monster.x, monster.y, packet.data(), static_cast<DWORD>(packet.size()));
            RemoveGeneratedMonster(monster);
            return;
        }
        if (monster.SealBossInitialStateExpired(now)) {
            monster.sealBossState &= ~std::uint32_t{0x2000};
            const auto state = protocol::EncodePlayerState(monster.id, monster.sealBossState);
            BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
            return; // 4406A0 finishes this visit after clearing the initial state.
        }
        if (monster.IsCorpse()) {
            if (now >= monster.corpseExpiresAt) {
                const auto fade = protocol::EncodeActorAction(monster.id, protocol::main_to_client::ActorAction::Death);
                BroadcastWorldSightPacket(monster.x, monster.y, fade.data(), static_cast<DWORD>(fade.size()));
                RemoveGeneratedMonster(monster);
            }
            return;
        }
        if (monster.poisonActive) {
            if (static_cast<std::int32_t>(now - monster.poisonNextTick) >= 0) {
                if (monster.currentHp > 1u) {
                    const auto loss = (std::min)(monster.currentHp - 1u,
                        static_cast<std::uint32_t>((std::max)(monster.poisonDamage, 0)));
                    monster.currentHp -= loss;
                    monster.recoveryDeadline = now + 20000u;
                    const auto health = protocol::EncodeMonsterHealth(monster.id, monster.currentHp);
                    BroadcastWorldSightPacket(monster.x, monster.y, health.data(), static_cast<DWORD>(health.size()));
                }
                monster.poisonNextTick = now + 2000u;
            }
            if (static_cast<std::int32_t>(now - monster.poisonDeadline) >= 0) {
                monster.poisonActive = false;
                const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
                BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
            }
        }
        if (monster.FreezeExpired(now)) {
            monster.freezeActive = false;
            const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
            BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
        }
        if (monster.StunExpired(now)) {
            monster.stunActive = false;
            const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
            BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
        }
        for (const bool effect22 : {true, false}) {
            if (monster.ExpireShadowFangMarker(now, effect22)) {
                const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
                BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
            }
        }
        // Type20 was inserted after type0, so it recovers first on the same visit.
        if (monster.TempestMarkerExpired(now)) {
            monster.tempestMarkerActive = false;
            const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
            BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
        }
        if (monster.IceSlowExpired(now)) {
            monster.iceSlowActive = false;
            monster.iceSlowMagnitude = 0;
            const auto* definition = monsterDefinitions_.Find(monster.definitionIndex);
            if (definition) {
                const auto remaining = monster.nextMovement - now;
                const auto runInterval = static_cast<std::uint32_t>(definition->runInterval);
                if (remaining && remaining < runInterval) monster.nextMovement = now;
            }
            const auto modifier = protocol::EncodeMonsterMovementModifier(monster.id, 0);
            BroadcastWorldSightPacket(monster.x, monster.y, modifier.data(), static_cast<DWORD>(modifier.size()));
            const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
            BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
        }
        if (!IsRealMonsterRace(monster.race) || !monster.currentHp) {
            return;
        }
        if (monster.RecoveryDue(now)) {
            monster.currentHp = monster.maximumHp;
            const auto packet = protocol::EncodeMonsterHealth(monster.id, monster.currentHp);
            BroadcastWorldSightPacket(monster.x, monster.y, packet.data(), static_cast<DWORD>(packet.size()));
            monster.ClearRecoveryContributions();
        }
        if (monster.ai3Skill.Enabled() && !monster.hostility.empty()) {
            monster.ai3Skill.Select(now, [this] { return random_.Next(); });
        }
        if (monster.sealBoss && monster.sealBossEngaged && !monster.sealBossSkillRuntime.Active() &&
            !monster.hostility.empty() && now - monster.sealBossLastActivity <= 10000u) {
            if (monster.sealSummons) {
                monster.sealSummons->Add(232, 5, 24, 6,
                    static_cast<std::int32_t>(monster.x), static_cast<std::int32_t>(monster.y));
                VisitSealBossSummons(monster);
            }
            const auto choice = monster.sealBossSkills.Select(now, static_cast<std::int32_t>(monster.currentHp),
                static_cast<std::int32_t>(monster.maximumHp), [this] { return random_.Next() % 100u + 1u; });
            if (choice >= 0) monster.sealBossSkillRuntime.Select(choice, now);
        }
    });
    if (!ScheduleMonsterRecovery()) {
        log_.Add(CLog::Error, "Could not schedule monster recovery.");
    }
}

} // namespace mainsvrt
