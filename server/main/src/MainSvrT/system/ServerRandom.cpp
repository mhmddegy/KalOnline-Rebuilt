#include "mainsvrt/system/ServerRandom.h"

namespace mainsvrt {

void CServerRandom::Seed(std::uint32_t seconds)
{
    values_[0] = seconds;
    for (std::size_t i = 1; i < values_.size(); ++i) {
        values_[i] = values_[i - 1] * 1103515245u + 12345u;
    }
    index_ = 2;
    for (unsigned i = 0; i < 310; ++i) {
        Next();
    }
}

std::uint32_t CServerRandom::Next()
{
    ++index_;
    auto& entry = values_[index_ & 31u];
    entry += values_[(index_ - 3u) & 31u];
    return entry;
}

} // namespace mainsvrt
