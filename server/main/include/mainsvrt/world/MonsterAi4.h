#pragma once

#include <cstdint>
#include <functional>

namespace mainsvrt {

namespace monster_ai4 {
constexpr int lightningSkill = 29;
constexpr int sparkSkill = 30;
constexpr int physical37 = 37;
constexpr std::uint16_t safeAddressWord = 0;
}

// Skill selection and preparation for the evidenced single-skill AI4 case.
class CMonsterAi4Skill {
public:
    enum class Step { Wait, Prepare, Ready, Execute };
    void Enable(int index, std::int32_t rank) noexcept { enabled_ = true; index_ = index; rank_ = rank; }
    void Select(std::uint32_t now) noexcept;
    Step Advance(std::uint32_t now, std::uint32_t actionDeadline, std::uint32_t preparationDelay) noexcept;
    void Finish(std::uint32_t now, std::uint32_t cooldownDelay) noexcept;
    bool Enabled() const noexcept { return enabled_; }
    int Index() const noexcept { return index_; }
    std::int32_t Rank() const noexcept { return rank_; }
private:
    bool enabled_ = false;
    bool selected_ = false;
    bool ready_ = false;
    int index_ = 0;
    std::int32_t rank_ = 0;
    std::uint32_t preparationDeadline_ = 0;
    std::uint32_t cooldownDeadline_ = 0;
};

std::int32_t RollMonsterAi4LightningPower(std::int32_t level, std::int32_t intelligence,
                                         const std::function<std::uint32_t()>& draw);
std::int32_t RollMonsterAi4SparkPower(std::int32_t level, std::int32_t intelligence, std::int32_t rank,
                                     const std::function<std::uint32_t()>& draw);

} // namespace mainsvrt
