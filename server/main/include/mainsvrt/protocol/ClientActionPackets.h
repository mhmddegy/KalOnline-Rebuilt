#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

struct ClaimedAction {
    std::uint32_t identity;
    std::uint8_t action;
};

bool DecodeActorAnnouncement(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint8_t& action);
bool DecodeClaimedAction(std::uint8_t row, const std::uint8_t* data, std::size_t size, ClaimedAction& action);
std::array<std::uint8_t, 8> EncodeActorAnnouncement(std::uint32_t actor, std::uint8_t action);
std::array<std::uint8_t, 8> EncodeClaimedAction(const ClaimedAction& action);

} // namespace protocol
} // namespace mainsvrt
