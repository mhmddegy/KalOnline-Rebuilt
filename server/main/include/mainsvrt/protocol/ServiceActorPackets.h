#pragma once

#include <array>
#include <cstdint>

namespace mainsvrt {

struct ServiceActor;

namespace protocol {

std::array<std::uint8_t, 32> MakeServiceActorCreated(const ServiceActor& actor, std::uint32_t generalState = 0);
std::array<std::uint8_t, 7> EncodeServiceActorRemoved(std::uint32_t id);

} // namespace protocol
} // namespace mainsvrt
