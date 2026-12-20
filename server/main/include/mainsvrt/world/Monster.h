#pragma once

#include "mainsvrt/world/MonsterMovement.h"
#include "mainsvrt/world/MonsterAi4.h"
#include "mainsvrt/world/MonsterAi3.h"
#include "mainsvrt/world/SealBossAi.h"

#include <cstddef>
#include <cstdint>
#include <array>
#include <map>
#include <memory>
#include <vector>

namespace mainsvrt {

namespace monster_race {
constexpr int undead = 0;
constexpr int ordinary = 1;
constexpr int inactive = 6;
}

constexpr bool IsRealMonsterRace(int race) noexcept
{
    return race == monster_race::undead || race == monster_race::ordinary;
}

enum class MonsterEggRole : std::uint8_t { None, Parent, Egg, Larva };

enum class MonsterAiState : std::uint8_t { Roam = 1, Chase = 2, Attack = 4 };
enum class MonsterEffectChange : std::uint8_t { Rejected, Added, Refreshed, Reactivated };
using MonsterIceSlowChange = MonsterEffectChange;

struct Monster {
    std::uint32_t id;
    unsigned map;
    std::uint32_t x;
    std::uint32_t y;
    std::uint32_t currentHp;
    std::uint32_t maximumHp;
    int level;
    int definitionIndex;
    int generatorAreaId;
    std::uint16_t direction;
    std::uint8_t race;
    std::uint32_t totalDamage = 0;
    std::map<std::uint32_t, std::uint32_t> hostility;
    std::uint32_t targetWorldId = 0;
    std::uint32_t targetContribution = 0;
    std::uint32_t nextAction = 0;
    std::uint32_t recoveryDeadline = 0;
    std::uint32_t nextMovement = 0;
    std::uint32_t corpseExpiresAt = 0;
    bool iceSlowTracked = false;
    bool iceSlowActive = false;
    std::uint32_t iceSlowDeadline = 0;
    std::uint32_t iceSlowRefreshes = 0;
    std::int32_t iceSlowMagnitude = 0;
    bool tempestMarkerTracked = false;
    bool tempestMarkerActive = false;
    std::uint32_t tempestMarkerDeadline = 0;
    std::uint32_t tempestMarkerRefreshes = 0;
    struct ShadowFangControl {
        bool tracked = false;
        bool active = false;
        std::uint32_t deadline = 0;
        std::uint32_t refreshes = 0;
    };
    std::array<ShadowFangControl, 2> shadowFangControl{};
    bool freezeTracked = false;
    bool freezeActive = false;
    std::uint32_t freezeDeadline = 0;
    std::uint32_t freezeRefreshes = 0;
    bool stunTracked = false;
    bool stunActive = false;
    std::uint32_t stunDeadline = 0;
    std::uint32_t stunRefreshes = 0;
    bool poisonTracked = false;
    bool poisonActive = false;
    std::uint32_t poisonDeadline = 0;
    std::uint32_t poisonRefreshes = 0;
    std::uint32_t poisonNextTick = 0;
    std::int32_t poisonDamage = 0;
    std::uint32_t roamStepCount = 0;
    MonsterAiState aiState = MonsterAiState::Roam;
    CMonsterAi4Skill ai4Skill;
    CMonsterAi3Runtime ai3Skill;
    std::vector<MonsterPoint> chasePath;
    std::size_t nextChasePoint = 0;
    MonsterEggRole eggRole = MonsterEggRole::None;
    std::uint32_t eggDeadline = 0;
    std::uint32_t eggPreparationDeadline = 0;
    bool eggPreparing = false;
    std::shared_ptr<CSealBossSummons> eggSummons;
    std::shared_ptr<CSealBossSummons> eggParentSummons;
    bool sealBoss = false;
    std::uint32_t sealBossState = 0;
    std::uint32_t sealBossInitialStateDeadline = 0;
    CSealBossSkillSchedule sealBossSkills;
    CSealBossSkillRuntime sealBossSkillRuntime;
    std::uint32_t sealBossLastActivity = 0;
    bool sealBossEngaged = false;
    std::shared_ptr<CSealBossSummons> sealSummons;
    std::array<std::uint32_t, 2> sealReactiveDeadlines{};
    std::array<bool, 2> sealReactiveActive{};
    std::uint8_t sealReactiveNewest = 0;
    std::uint32_t sealAscensionPulseDeadline = 0;
    std::uint32_t sealAscensionPulseCount = 0;
    bool sealAscensionFinalPhase = false;

    void InitializeSealBoss(std::uint32_t now) noexcept
    {
        sealBoss = true;
        sealBossState = 0x2000u;
        sealBossInitialStateDeadline = now + 10000u;
        nextAction = sealBossInitialStateDeadline;
        nextMovement = sealBossInitialStateDeadline;
        sealBossSkills.Reset(now);
    }
    bool SealBossInitialStateExpired(std::uint32_t now) const noexcept
    {
        // Original 4406A0 compares GetTickCount as an unsigned DWORD.
        return sealBoss && (sealBossState & 0x2000u) && now >= sealBossInitialStateDeadline;
    }

    bool RecoveryDue(std::uint32_t now) const noexcept
    {
        return currentHp && currentHp < maximumHp && now >= recoveryDeadline;
    }
    void ClearRecoveryContributions() noexcept
    {
        hostility.clear();
        totalDamage = 0;
    }

    bool IsCorpse() const noexcept { return race == monster_race::undead && !currentHp; }
    bool AdvanceSealAscension(std::uint32_t now) noexcept
    {
        if (now < sealAscensionPulseDeadline || sealAscensionFinalPhase) return false;
        if (++sealAscensionPulseCount > 13) {
            sealAscensionFinalPhase = true;
            return false;
        }
        if (sealAscensionPulseCount == 1) sealBossState |= 0x4000u;
        sealAscensionPulseDeadline = now + 5000u;
        return true;
    }
    bool AttachSealReactiveEffect(int skill, std::uint32_t now) noexcept
    {
        if (skill != seal_boss_skill::physicalReaction && skill != seal_boss_skill::magicReaction) return false;
        const auto index = static_cast<std::size_t>(skill - seal_boss_skill::physicalReaction);
        if (sealReactiveActive[index]) return false;
        sealReactiveActive[index] = true;
        sealReactiveDeadlines[index] = now + 180000u;
        sealReactiveNewest = static_cast<std::uint8_t>(index);
        return true;
    }
    bool ExpireSealReactiveEffect(std::uint32_t now) noexcept
    {
        for (unsigned n = 0; n < 2; ++n) {
            const auto index = static_cast<std::size_t>((sealReactiveNewest + 2u - n) % 2u);
            if (sealReactiveActive[index] && static_cast<std::int32_t>(sealReactiveDeadlines[index] - now) <= 0) {
                sealReactiveActive[index] = false;
                return true;
            }
        }
        return false;
    }
    std::uint64_t MagicState() const noexcept
    {
        return (iceSlowActive ? 2u : 0u) | (tempestMarkerActive ? 0x00400000u : 0u) | (stunActive ? 0x100u : 0u) | (freezeActive ? 0x200u : 0u) |
            (shadowFangControl[0].active ? 0x00800000u : 0u) |
            (shadowFangControl[1].active ? 0x01000000u : 0u) | (poisonActive ? 0x1000u : 0u) | (sealReactiveActive[0] ? 0x400000000000ULL : 0u) |
            (sealReactiveActive[1] ? 0x800000000000ULL : 0u);
    }

    std::uint32_t MovementInterval(std::uint32_t base) const noexcept
    {
        return iceSlowActive ? base * (100u + static_cast<std::uint32_t>(-iceSlowMagnitude)) / 100u : base;
    }

    MonsterEffectChange AttachIceSlow(std::uint32_t now, std::uint32_t rank) noexcept
    {
        if (!rank || rank > 5) return MonsterEffectChange::Rejected;
        return AttachMovementSlow(now, 1000u * (rank + 2u), -20 * static_cast<std::int32_t>(rank));
    }

    MonsterEffectChange AttachMovementSlow(std::uint32_t now, std::uint32_t duration, std::int32_t magnitude) noexcept
    {
        const auto change = RefreshEffect(now, duration, iceSlowTracked, iceSlowActive, iceSlowDeadline, iceSlowRefreshes);
        if (change != MonsterEffectChange::Rejected) iceSlowMagnitude = magnitude;
        return change;
    }

    MonsterEffectChange AttachTempestMarker(std::uint32_t now) noexcept
    {
        return RefreshEffect(now, 8000u, tempestMarkerTracked, tempestMarkerActive, tempestMarkerDeadline, tempestMarkerRefreshes);
    }

    bool TempestMarkerExpired(std::uint32_t now) const noexcept
    {
        return tempestMarkerActive && static_cast<std::int32_t>(tempestMarkerDeadline - now) <= 0;
    }

    MonsterEffectChange AttachShadowFangMarker(std::uint32_t now, bool effect22) noexcept
    {
        auto& marker = shadowFangControl[effect22 ? 1 : 0];
        return RefreshEffect(now, 10000u, marker.tracked, marker.active, marker.deadline, marker.refreshes);
    }

    bool ExpireShadowFangMarker(std::uint32_t now, bool effect22) noexcept
    {
        auto& marker = shadowFangControl[effect22 ? 1 : 0];
        if (!marker.active || static_cast<std::int32_t>(marker.deadline - now) > 0) return false;
        marker.active = false;
        return true;
    }

    bool IceSlowExpired(std::uint32_t now) const noexcept
    {
        return iceSlowActive && static_cast<std::int32_t>(iceSlowDeadline - now) <= 0;
    }

    MonsterEffectChange AttachFreeze(std::uint32_t now, std::uint32_t duration) noexcept
    {
        const auto change = RefreshEffect(now, duration, freezeTracked, freezeActive, freezeDeadline, freezeRefreshes);
        if (change != MonsterEffectChange::Rejected) { nextMovement = freezeDeadline; chasePath.clear(); nextChasePoint = 0; }
        return change;
    }
    bool FreezeExpired(std::uint32_t now) const noexcept
    {
        return freezeActive && static_cast<std::int32_t>(freezeDeadline - now) <= 0;
    }

    MonsterEffectChange AttachStun(std::uint32_t now, std::uint32_t duration) noexcept
    {
        const auto change = RefreshEffect(now, duration, stunTracked, stunActive, stunDeadline, stunRefreshes);
        if (change != MonsterEffectChange::Rejected) {
            nextAction = nextMovement = stunDeadline;
            chasePath.clear();
            nextChasePoint = 0;
        }
        return change;
    }

    MonsterEffectChange AttachPoison(std::uint32_t now, std::uint32_t duration, std::int32_t damage) noexcept
    {
        const auto change = RefreshEffect(now, duration, poisonTracked, poisonActive, poisonDeadline, poisonRefreshes);
        if (change == MonsterEffectChange::Added) {
            poisonNextTick = now + 2000u;
        }
        if (change != MonsterEffectChange::Rejected) poisonDamage = damage;
        return change;
    }

    bool StunExpired(std::uint32_t now) const noexcept
    {
        return stunActive && static_cast<std::int32_t>(stunDeadline - now) <= 0;
    }

private:
    static MonsterEffectChange RefreshEffect(std::uint32_t now, std::uint32_t duration, bool& tracked,
                                             bool& active, std::uint32_t& deadline, std::uint32_t& refreshes) noexcept
    {
        constexpr std::uint32_t shortening[] = {0, 25, 50, 75, 90, 95};
        const bool first = !tracked;
        const bool wasActive = active;
        if (tracked && refreshes < 5) {
            ++refreshes;
        } else if (tracked && deadline + 600000u > now) {
            return MonsterEffectChange::Rejected;
        } else {
            refreshes = 0;
        }
        deadline = now + duration - shortening[refreshes] * duration / 100u;
        tracked = active = true;
        if (first) return MonsterEffectChange::Added;
        return wasActive ? MonsterEffectChange::Refreshed : MonsterEffectChange::Reactivated;
    }
};

} // namespace mainsvrt
