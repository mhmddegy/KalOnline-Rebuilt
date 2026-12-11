#pragma once
#include <array>
#include <cstdint>
#include <functional>

namespace mainsvrt {
namespace monster_ai3 { constexpr int direct17 = 17; constexpr int area18 = 18; constexpr int area19 = 19; constexpr int area20 = 20; }

class CMonsterAi3Runtime {
public:
    enum class Step { Wait, Prepare, Ready, Execute };
    void Enable(int index, std::uint8_t rank) noexcept;
    bool Enabled() const noexcept { return enabled_; }
    bool Active() const noexcept { return active_; }
    std::uint8_t Rank() const noexcept { return index_ >= 17 && index_ <= 20 ? skills_[index_ - 17].rank : 0; }
    int Index() const noexcept { return index_; }
    void Select(std::uint32_t now, const std::function<std::uint32_t()>& draw);
    Step Advance(std::uint32_t now, std::uint32_t actionDeadline, std::uint32_t preparationDelay) noexcept;
    void Finish(std::uint32_t now, std::uint32_t cooldownDelay) noexcept;
    void Cancel() noexcept;
private:
    bool enabled_ = false, active_ = false, preparing_ = false, ready_ = false;
    struct Skill { std::uint8_t rank = 0; std::uint32_t cooldown = 0; };
    std::array<Skill, 4> skills_{};
    int index_ = 0;
    std::uint32_t deadline17_ = 0, deadline19_ = 0, deadline20_ = 0, deadline18_ = 0;
    std::uint32_t preparationDeadline_ = 0;
};

std::int32_t MonsterAi3AreaPower(std::int32_t level, std::int32_t strength,
                                    std::int32_t dexterity, std::int32_t maximumAttack) noexcept;
std::int32_t MonsterAi3GroundPower(std::int32_t level, std::int32_t strength) noexcept;
} // namespace mainsvrt
