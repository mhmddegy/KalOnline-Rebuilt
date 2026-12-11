#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"

namespace mainsvrt {

bool CClientListener::QueueBulletin(Connection& client)
{
    if (!(config_.systemFlags & protocol::system_flag::bulletin)) {
        return true;
    }
    std::array<std::uint8_t, protocol::maxBulletinSnapshotSize> packet;
    const auto size = database_.WriteBulletinSnapshot(packet.data(), packet.size());
    return !size || QueueOutput(client, packet.data(), size, true);
}

} // namespace mainsvrt
