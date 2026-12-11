#include "mainsvrt/world/ServiceActors.h"
#include "mainsvrt/world/WorldMaps.h"

#include <cstring>
#include <new>

namespace mainsvrt {

bool ChooseNpcTravelDestination(const ServiceActor& actor,const std::function<std::uint32_t()>& draw,
                                WorldDestination& destination)
{
    const auto count = actor.teleports.size();
    const auto index = count > 1 ? draw() % count : 0;
    const std::array<int,3> defaultRow{};
    const auto& row = count ? actor.teleports[index] : defaultRow;
    if (row[1] < 0 || row[2] < 0) return false;

    const auto offset = [&](int center) {
        constexpr std::uint32_t radius = 32;
        const auto bits = static_cast<std::uint32_t>(center) - radius + draw() % (2 * radius + 1);
        std::int32_t coordinate;
        std::memcpy(&coordinate,&bits,sizeof(coordinate));
        return coordinate;
    };
    const auto x = offset(row[1]);
    const auto y = offset(row[2]);
    destination = {row[0],x,y,0};
    return true;
}

bool CServiceActors::Register(ServiceActor actor, bool placed)
{
    actor.id = LastActorId() + 1;
    if (!actor.id) {
        return false;
    }
    actor.placed = placed;
    try {
        actors_.push_back(actor);
    } catch (const std::bad_alloc&) {
        return false;
    }
    return true;
}

const ServiceActor* CServiceActors::Find(std::uint32_t id) const noexcept
{
    return id && id <= actors_.size() ? &actors_[id - 1] : nullptr;
}

bool CServiceActors::CanReply(std::uint32_t actorId, std::uint32_t x, std::uint32_t y) const noexcept
{
    constexpr std::uint32_t replyRadius = 64;
    const auto* actor = Find(actorId);
    if (!actor) {
        return false;
    }
    const auto actorX = actor->x;
    const auto actorY = actor->y;
    const auto dx = x < actorX ? actorX - x : x - actorX;
    const auto dy = y < actorY ? actorY - y : y - actorY;
    const bool pageActor = service_actor_kind::HasPlainPage(actor->kind) ||
        actor->kind == service_actor_kind::siegeService;
    return dx <= replyRadius && dy <= replyRadius &&
        (actor->kind == 3 || (pageActor && actor->html > 0));
}

} // namespace mainsvrt
