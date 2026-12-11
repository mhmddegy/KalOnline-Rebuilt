#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace mainsvrt {

namespace seal_boss_skill {
constexpr int area0 = 0;
constexpr int area1 = 1;
constexpr int summon = 2;
constexpr int ground = 3;
constexpr int teleport = 4;
constexpr int absorption = 5;
constexpr int physicalReaction = 6;
constexpr int magicReaction = 7;
constexpr int ascension = 8;
constexpr int overrun = 13;
}

// Priority/deadline portion of the special seal boss's 0x4406A0 callback.
// The caller must first enforce the original target and skill-manager gates.
class CSealBossSkillSchedule {
public:
    void Reset(std::uint32_t now) noexcept;
    int Select(std::uint32_t now, std::int32_t hp, std::int32_t maximumHp,
               const std::function<std::uint32_t()>& drawPercent);

private:
    std::uint32_t ascension_ = 0;
    std::uint32_t spirit_ = 0;
    std::uint32_t teleport_ = 0;
    std::uint32_t summon_ = 0;
    std::uint32_t ground_ = 0;
    std::uint32_t rage_ = 0;
    std::uint32_t overrun_ = 0;
};

// Original 480970/480B70/480C50 selection and two-visit preparation state.
// Registration keeps the first duplicate, like the original skill map.
class CSealBossSkillRuntime {
public:
    enum class Step { None, Prepare, Ready, Execute };
    void Register(int index, int rank) { skills_.emplace(index, Entry{rank, 0}); }
    bool Select(int index, std::uint32_t now) noexcept;
    bool SelectReactive(std::uint32_t damage, bool physical, std::uint32_t now,
                        const std::function<std::uint32_t()>& draw);
    Step Advance(std::uint32_t now, std::uint32_t actionDeadline, std::uint32_t preparationDelay) noexcept;
    void Finish(std::uint32_t now, std::uint32_t cooldownDelay) noexcept;
    void Cancel() noexcept;
    bool Active() const noexcept { return selected_ >= 0; }
    bool Preparing() const noexcept { return preparing_ && !ready_; }
    int Selected() const noexcept { return selected_; }
    int Rank() const noexcept;
private:
    struct Entry { int rank; std::uint32_t cooldown; };
    std::map<int, Entry> skills_;
    int selected_ = -1;
    std::uint32_t preparationDeadline_ = 0;
    bool preparing_ = false;
    bool ready_ = false;
};

struct SealBossTeleportPoint { std::uint32_t x; std::uint32_t y; };
SealBossTeleportPoint ChooseSealBossTeleportCenter(std::uint32_t draw) noexcept;
SealBossTeleportPoint ChooseSealBossTeleportPoint(SealBossTeleportPoint center, std::uint32_t xDraw,
                                                  std::uint32_t yDraw) noexcept;
std::int32_t RollSealBossAreaPower(int skill, std::int32_t level, std::int32_t intelligence,
                                   std::int32_t wisdom, std::int32_t minimumMagic,
                                   std::int32_t maximumMagic, const std::function<std::uint32_t()>& draw);
std::int32_t SealBossGroundPower(std::int32_t level, std::int32_t strength) noexcept;
std::int32_t RollSealBossAscensionPower(bool finalPhase, std::int32_t level, std::int32_t strength,
                                        std::int32_t intelligence, std::int32_t wisdom,
                                        std::int32_t minimumMagic, std::int32_t maximumMagic,
                                        const std::function<std::uint32_t()>& draw);
struct SealBossAbsorptionDamage { std::uint32_t remainingHp; std::uint32_t sharedOutput; };
SealBossAbsorptionDamage ApplySealBossAliasedDamage(std::uint32_t hp, std::uint32_t firstLoss) noexcept;

// One boss-owned generator record per summoned definition. New records are
// visited first, matching the original intrusive head insertion.
class CSealBossSummons {
public:
    struct Record {
        int index = 0;
        int radius = 0;
        std::int32_t desired = 0;
        std::int32_t live = 0;
        std::int32_t originX = 0;
        std::int32_t originY = 0;
    };
    enum class SpawnResult { Failed, Created, CountOnly };
    using RandomDraw = std::function<std::uint32_t()>;
    using Spawn = std::function<SpawnResult(int, std::int32_t, std::int32_t)>;

    bool Add(int index, int radius, std::int32_t maximum, std::int32_t amount,
             std::int32_t originX, std::int32_t originY);
    void Visit(std::int32_t x, std::int32_t y, const RandomDraw& draw, const Spawn& spawn);
    void RetireBoss() noexcept { retired_ = true; }
    void RetireChild(int index) noexcept;
    bool Retired() const noexcept { return retired_; }
    std::uint32_t RetainedChildren() const noexcept { return children_; }
    const std::vector<Record>& Records() const noexcept { return records_; }

private:
    std::vector<Record> records_;
    std::uint32_t children_ = 0;
    bool retired_ = false;
};

} // namespace mainsvrt
