#pragma once

#include <array>
#include <cstdint>

namespace mainsvrt {

class CServerRandom {
public:
    void Seed(std::uint32_t seconds);
    std::uint32_t Next();

private:
    std::array<std::uint32_t, 32> values_ = {};
    std::uint32_t index_ = 2;
};

} // namespace mainsvrt
