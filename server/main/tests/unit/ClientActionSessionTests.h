#pragma once

bool CheckClientActionRelays(MonsterViewer& sender, MonsterViewer& observer, SOCKET database)
{
    using namespace mainsvrt::protocol::client_to_main;
    for (const auto action : {0u, 1u, 9u, 255u}) {
        Bytes body;
        AppendNumber(body, sender.worldId);
        body.push_back(static_cast<std::uint8_t>(action));
        if (!CheckStep(sender.Send(announceActorAction, Bytes{static_cast<std::uint8_t>(action)}) &&
                       sender.Read() == Frame(61, body) && observer.Read() == Frame(61, body) &&
                       GroundViewerQuiet(sender) && GroundViewerQuiet(observer) &&
                       (database == INVALID_SOCKET || SocketsQuiet(database)),
                       "relay the complete actor action to self and sight without side effects")) return false;
    }
    for (const auto identity : {0u, 0x12345678u, 0xffffffffu}) {
        for (const auto action : {0u, 255u}) {
            Bytes body;
            AppendNumber(body, identity);
            body.push_back(static_cast<std::uint8_t>(action));
            if (!CheckStep(observer.Send(relayClaimedAction, body) && sender.Read() == Frame(24, body) &&
                           observer.Read() == Frame(24, body) && GroundViewerQuiet(sender) &&
                           GroundViewerQuiet(observer) && (database == INVALID_SOCKET || SocketsQuiet(database)),
                           "preserve the full claimed identity and action without target lookup")) return false;
        }
    }
    return true;
}
