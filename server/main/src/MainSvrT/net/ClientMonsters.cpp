#include "ClientConnection.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <new>

namespace mainsvrt {
namespace {

constexpr DWORD generationInterval = 1000;

} // namespace

bool CClientListener::ScheduleMonsterGeneration()
{
    try {
        const auto generation = monsterGeneration_;
        return waitLoop_->Schedule(generationInterval, [this, generation] { OnMonsterGeneration(generation); });
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void CClientListener::OnMonsterGeneration(std::uint64_t generation)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!waitLoop_ || socket_ == INVALID_SOCKET || generation != monsterGeneration_) {
        return;
    }

    try {
        monsterGenerator_.Advance([this] { return tickSource_(); },
            [this](const CMonsterDefinitions::Area& area, int x, int y) { return SpawnMonster(area, x, y); },
            [this] { return random_.Next(); });
    } catch (const std::bad_alloc&) {
        log_.Add(CLog::Error, "Could not run monster generation.");
    }
    if (!ScheduleMonsterGeneration()) {
        log_.Add(CLog::Error, "Could not schedule monster generation.");
    }
}

bool CClientListener::SpawnMonster(const CMonsterDefinitions::Area& area, int x, int y)
{
    const auto worldX = static_cast<std::uint32_t>(x);
    const auto worldY = static_cast<std::uint32_t>(y);
    if (!maps_.IsTileAvailable(area.map, worldX, worldY, monsterMovementBlockedAttribute)) {
        return false;
    }
    const auto* definition = monsterDefinitions_.Find(area.definitionIndex);
    if (!definition) {
        return false;
    }
    const auto country = static_cast<unsigned>(config_.country) & 31u;
    if (!(definition->countries & (std::uint32_t{1} << country))) {
        return true;
    }
    const bool supportedAi4 = definition->race == monster_race::undead && definition->ai == 4 &&
        definition->skills.size() == 1 && (definition->skills[0].index == monster_ai4::lightningSkill ||
        definition->skills[0].index == monster_ai4::sparkSkill) && definition->skills[0].rank > 0 &&
        skillDefinitions_.Find(-2, definition->skills[0].index);
    const bool supportedAi5 = definition->race == monster_race::ordinary && definition->ai == 5 &&
        definition->skills.size() == 1 &&
        definition->skills[0].index == monster_ai4::physical37 && definition->skills[0].rank > 0;
    bool supportedAi3 = definition->race == monster_race::undead && definition->ai == 3 &&
        !definition->skills.empty();
    unsigned ai3Mask = 0;
    if (supportedAi3) {
        for (const auto& skill : definition->skills) {
            if (skill.index < monster_ai3::direct17 || skill.index > monster_ai3::area20 ||
                skill.rank <= 0 || skill.rank > 255 || !skillDefinitions_.Find(-2, skill.index)) {
                supportedAi3 = false; break;
            }
            const auto bit = 1u << (skill.index - monster_ai3::direct17);
            if (ai3Mask & bit) { supportedAi3 = false; break; }
            ai3Mask |= bit;
        }
    }
    // Admit only the supplied family and its index-remapped parity control.
    // Unknown AI4 combinations and independent race 7/8 generators stay guarded.
    bool supportedEggParent = false;
    if ((definition->index == 314 || definition->index == 60001) && definition->race == monster_race::ordinary &&
        definition->ai == 4 && definition->skills.size() == 1 && definition->skills[0].index == 16 &&
        definition->skills[0].rank == 1) {
        const auto* summon = skillDefinitions_.Find(-2, 16);
        const auto* egg = monsterDefinitions_.Find(312);
        const auto* larva = monsterDefinitions_.Find(313);
        supportedEggParent = summon && summon->transformationSpecies == 312 && summon->packedValue2 == 0x010301u &&
            egg && egg->race == 7 && egg->skills.size() == 1 && egg->skills[0].index == 15 &&
            egg->skills[0].rank == 1 && larva && larva->race == 8 && larva->ai == 2;
    }
    const bool real = IsRealMonsterRace(definition->race) && (definition->ai == 1 || definition->ai == 2 || supportedAi4 || supportedAi3 || supportedAi5 || supportedEggParent);
    if (!real && definition->race != monster_race::inactive) {
        return false;
    }

    std::int64_t maximum = definition->hp;
    if (real) {
        const std::int64_t health = definition->health;
        maximum += 52 * std::int64_t{definition->level} / 3 + 2 * health * health / 10 + 115;
    }
    const auto hp = static_cast<std::uint32_t>(maximum);
    Monster monster{AllocateWorldId(), area.map, worldX, worldY, hp, hp, definition->level,
                    definition->index, area.id, 1, static_cast<std::uint8_t>(definition->race)};
    monster.nextAction = monster.recoveryDeadline = tickSource_();
    if (supportedEggParent) {
        monster.eggRole = MonsterEggRole::Parent;
        try { monster.eggSummons = std::make_shared<CSealBossSummons>(); }
        catch (const std::bad_alloc&) { return false; }
    }
    if (supportedAi4 || supportedAi5) monster.ai4Skill.Enable(definition->skills[0].index, definition->skills[0].rank);
    if (supportedAi3) for (const auto& skill : definition->skills)
        monster.ai3Skill.Enable(skill.index, static_cast<std::uint8_t>(skill.rank));
    if (real) {
        monster.nextMovement = tickSource_();
    }
    if (!world_.PlaceMonster(monster)) {
        return false;
    }

    const auto packet = protocol::EncodeMonsterCreated(monster);
    BroadcastWorldSightPacket(monster.x, monster.y, packet.data(), static_cast<DWORD>(packet.size()));
    return true;
}

// Original 4401A0: this owner remains uncalled until the complete seal event and
// special combat/skill lifecycle are wired. A disabled country is a successful no-op.
bool CClientListener::SpawnSealBoss(bool* placed)
{
    if (placed) *placed = false;
    constexpr unsigned map = 3;
    constexpr std::uint32_t x = 57367, y = 8931;
    if (!maps_.HasSurface(map)) return false;
    const auto* definition = monsterDefinitions_.Find(213);
    if (!definition) return false;
    const auto country = static_cast<unsigned>(config_.country) & 31u;
    if (!(definition->countries & (std::uint32_t{1} << country))) return true;
    if (!maps_.IsTileAvailable(map, x, y, monsterMovementBlockedAttribute)) return false;
    const std::int64_t health = definition->health;
    const auto hp = static_cast<std::uint32_t>(std::int64_t{definition->hp} +
        52 * std::int64_t{definition->level} / 3 + 2 * health * health / 10 + 115);
    Monster boss{AllocateWorldId(), map, x, y, hp, hp, definition->level,
                 definition->index, 0, 255, static_cast<std::uint8_t>(definition->race)};
    boss.InitializeSealBoss(tickSource_());
    try {
        boss.sealSummons = std::make_shared<CSealBossSummons>();
        for (const auto& skill : definition->skills) {
            if (skill.index >= 0 && skill.index < 41)
                boss.sealBossSkillRuntime.Register(skill.index, skill.rank);
        }
    } catch (const std::bad_alloc&) { return false; }
    if (!world_.PlaceMonster(boss)) return false;
    if (placed) *placed = true;
    const auto packet = protocol::EncodeMonsterCreated(boss);
    BroadcastWorldSightPacket(x, y, packet.data(), static_cast<DWORD>(packet.size()));
    return true;
}

CSealBossSummons::SpawnResult CClientListener::SpawnSealSummonedMonster(Monster& boss, int index,
                                                                                std::int32_t x, std::int32_t y)
{
    using Result = CSealBossSummons::SpawnResult;
    if (x < 0 || y < 0 || !maps_.IsTileAvailable(boss.map, static_cast<std::uint32_t>(x),
                                                  static_cast<std::uint32_t>(y), monsterMovementBlockedAttribute))
        return Result::Failed;
    const auto* definition = monsterDefinitions_.Find(index);
    if (!definition) return Result::Failed;
    const auto country = static_cast<unsigned>(config_.country) & 31u;
    if (!(definition->countries & (std::uint32_t{1} << country))) return Result::CountOnly;
    const bool real = IsRealMonsterRace(definition->race) && (definition->ai == 1 || definition->ai == 2);
    if (!real && definition->race != monster_race::inactive) return Result::Failed;
    std::int64_t hp = definition->hp;
    if (real) {
        const std::int64_t health = definition->health;
        hp += 52 * std::int64_t{definition->level} / 3 + 2 * health * health / 10 + 115;
    }
    Monster child{AllocateWorldId(), boss.map, static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y),
                  static_cast<std::uint32_t>(hp), static_cast<std::uint32_t>(hp), definition->level,
                  definition->index, 0, 1, static_cast<std::uint8_t>(definition->race)};
    child.sealSummons = boss.sealSummons;
    child.nextAction = child.recoveryDeadline = tickSource_();
    if (real) child.nextMovement = tickSource_();
    if (!world_.PlaceMonster(child)) return Result::Failed;
    const auto packet = protocol::EncodeMonsterCreated(child);
    BroadcastWorldSightPacket(child.x, child.y, packet.data(), static_cast<DWORD>(packet.size()));
    return Result::Created;
}

void CClientListener::VisitSealBossSummons(Monster& boss)
{
    if (!boss.sealBoss || !boss.sealSummons) return;
    boss.sealSummons->Visit(static_cast<std::int32_t>(boss.x), static_cast<std::int32_t>(boss.y),
        [this] { return random_.Next(); },
        [this, &boss](int index, std::int32_t x, std::int32_t y) {
            return SpawnSealSummonedMonster(boss, index, x, y);
        });
}

bool CClientListener::QueueVisibleMonster(Connection& recipient, std::uint32_t monsterId)
{
    const auto* monster = world_.FindMonster(monsterId);
    if (!monster) {
        return true;
    }
    const auto packet = protocol::EncodeMonsterCreated(*monster);
    return QueueOutput(recipient, packet.data(), static_cast<DWORD>(packet.size()), true);
}

} // namespace mainsvrt
