#pragma once

#include <cstdint>
#include <functional>

namespace mainsvrt {

// Static recovery of the original per-map seal-event owner at 0x493CD0.
// The live eighth activation remains fenced while its special monster is unsupported.
enum class SealEventTransition : std::uint8_t { None, Started, StageTwo, StageThree, StageFour, SpawnBoss };

struct SealEventEffects {
    std::function<void(bool central, std::uint32_t bits, bool add)> actors;
    std::function<void(std::uint8_t state, std::uint8_t notice)> map;
    std::function<void()> spawn;
};

void DispatchSealEventTransition(SealEventTransition transition, const SealEventEffects& effects);

class CSealEvent {
public:
    SealEventTransition Start(std::uint32_t now) noexcept;
    SealEventTransition Advance(std::uint32_t now) noexcept;
    std::uint8_t State() const noexcept { return state_; }
    std::uint32_t Deadline() const noexcept { return deadline_; }
    void Reset() noexcept { state_ = 0; deadline_ = 0; }

private:
    std::uint8_t state_ = 0;
    std::uint32_t deadline_ = 0;
};

} // namespace mainsvrt
