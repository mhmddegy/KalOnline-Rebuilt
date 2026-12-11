#include "ClientConnection.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"

namespace mainsvrt {
bool CClientListener::QueueArcherPhysicalPassiveProperties(Connection& client, const PhysicalAttackStats& stats)
{
    const auto maximum = protocol::EncodePropertyWord(protocol::character_property::maximumPhysicalAttack,
        static_cast<std::uint16_t>(stats.maximumAttack));
    const auto minimum = protocol::EncodePropertyWord(protocol::character_property::minimumPhysicalAttack,
        static_cast<std::uint16_t>(stats.minimumAttack));
    const bool maximumQueued = QueueOutput(client, maximum.data(), static_cast<DWORD>(maximum.size()), true);
    return QueueOutput(client, minimum.data(), static_cast<DWORD>(minimum.size()), true) && maximumQueued;
}
} // namespace mainsvrt
