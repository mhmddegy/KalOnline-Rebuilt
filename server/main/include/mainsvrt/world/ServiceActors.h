#pragma once

#include <cstdint>
#include <vector>
#include <array>
#include <functional>

namespace mainsvrt {

struct WorldDestination;

namespace service_actor_kind {
constexpr int sealScenario = 4;
constexpr int randomTravel = 5;
constexpr int timedScenario = 6;
constexpr int siegeService = 7;

constexpr bool HasPlainPage(int kind) noexcept
{
    return kind == 0 || kind == 1 || kind == 2 || kind == 4 ||
        kind == randomTravel || kind == timedScenario || kind == 8;
}
}

struct ServiceActor {
    std::int32_t index;
    std::uint8_t shape;
    std::uint32_t x;
    std::uint32_t y;
    std::int32_t z;
    std::uint16_t direction;
    std::uint32_t id = 0;
    bool placed = false;
    int kind = 3;
    std::int32_t html = 0;
    std::int32_t castleId = 0;
    std::uint32_t questKey = 0;
    int warRelation = 0;
    std::array<int, 2> scenario{};
    std::array<int, 2> siegePosition{};
    std::array<int, 2> siegeDirection{};
    std::vector<std::array<int, 3>> teleports;
    int map = 0;
};

bool ChooseNpcTravelDestination(const ServiceActor& actor,const std::function<std::uint32_t()>& draw,
                                WorldDestination& destination);

class CServiceActors {
public:
    bool Register(ServiceActor actor, bool placed);
    bool CanReply(std::uint32_t actorId, std::uint32_t x, std::uint32_t y) const noexcept;
    const ServiceActor* Find(std::uint32_t id) const noexcept;
    std::uint32_t LastActorId() const noexcept { return static_cast<std::uint32_t>(actors_.size()); }
    const std::vector<ServiceActor>& Actors() const noexcept { return actors_; }

private:
    std::vector<ServiceActor> actors_;
};

} // namespace mainsvrt
