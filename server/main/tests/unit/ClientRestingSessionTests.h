#pragma once

bool CheckClientResting(MonsterViewer& owner, MonsterViewer& observer, SOCKET database)
{
    using namespace mainsvrt::protocol::client_to_main;
    const auto quiet = [&] {
        return GroundViewerQuiet(owner) && GroundViewerQuiet(observer) &&
            (database == INVALID_SOCKET || SocketsQuiet(database));
    };
    Bytes identity;
    AppendNumber(identity, owner.worldId);
    auto magic = identity;
    magic.insert(magic.end(), 8, 0);
    const auto action = [&](std::uint8_t mode) {
        auto body = identity;
        body.insert(body.end(), {3, mode});
        return Frame(61, body);
    };
    for (const auto mode : {1u, 255u}) {
        if (!CheckStep(owner.Send(setResting, Bytes{static_cast<std::uint8_t>(mode)}) &&
                       owner.Read() == Frame(71, magic) && owner.Read() == action(static_cast<std::uint8_t>(mode)) &&
                       observer.Read() == Frame(71, magic) && observer.Read() == action(static_cast<std::uint8_t>(mode)) &&
                       owner.Send(setResting, Bytes{255}) && quiet() &&
                       owner.Send(setResting, Bytes{0}) && owner.Read() == action(0) && observer.Read() == action(0) &&
                       owner.Send(setResting, Bytes{0}) && quiet(),
                       "ordinary rest emits magic before the raw mode and suppresses repeated transitions")) return false;
    }
    auto shop = identity;
    shop.insert(shop.end(), {11, 1, 0});
    if (!owner.Send(openPrivateShop, Bytes{1}) || owner.Read() != Frame(61, shop) || observer.Read() != Frame(61, shop) ||
        !owner.Send(setResting, Bytes{0}) || !owner.Send(setResting, Bytes{255}) || !quiet()) return false;
    shop[shop.size() - 2] = 0;
    return CheckStep(owner.Send(openPrivateShop, Bytes{0}) && owner.Read() == Frame(61, shop) &&
                     observer.Read() == Frame(61, shop) && quiet(), "ordinary rest cannot stop private-shop resting");
}
