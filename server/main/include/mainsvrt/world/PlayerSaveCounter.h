#pragma once

#include <cstdint>

namespace mainsvrt {

constexpr std::uint32_t periodicPlayerSaveVisits = 600;

// Original player+0x5A0 counts normal visits, independently of elapsed game time.
class PlayerSaveCounter {
public:
    bool Visit() noexcept { return ++visits_ >= periodicPlayerSaveVisits; }
    void Saved() noexcept { visits_ = 0; }
    std::uint32_t Count() const noexcept { return visits_; }

private:
    std::uint32_t visits_ = 0;
};

} // namespace mainsvrt
