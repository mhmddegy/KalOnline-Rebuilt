#include "ClientConnection.h"

#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/world/CharacterPoints.h"

namespace mainsvrt {

bool CClientListener::HandlePropertyAllocation(Connection& client, std::uint8_t property)
{
    auto& profile = *client.loadedCharacter;
    auto& properties = profile.properties;
    auto* base = properties.BaseProperty(property);
    if (!base) {
        return true;
    }
    const auto cost = profile.BasePropertyPointCost(property, *base);
    if (!cost || properties.propertyPoints < static_cast<std::int32_t>(cost)) {
        const auto denial = protocol::EncodePropertyAllocationDenied(cost);
        return QueueOutput(client, denial.data(), static_cast<DWORD>(denial.size()), true);
    }

    const auto remaining = AddCharacterPoints(properties.propertyPoints, -static_cast<std::int32_t>(cost));
    const auto wireRemaining = static_cast<std::uint16_t>(remaining);
    const auto value = static_cast<std::uint8_t>(*base + 1);
    properties.propertyPoints = remaining;
    const auto points = protocol::EncodePropertyWord(protocol::character_property::unspentPoints, wireRemaining);
    const bool pointsQueued = QueueOutput(client, points.data(), static_cast<DWORD>(points.size()), true);
    *base = value;
    profile.RebaseModifierAttribute(property);
    const auto effective = static_cast<std::uint8_t>(profile.EffectiveAttribute(static_cast<PlayerAttribute>(property)));
    const auto stats = protocol::EncodeBasePropertyNotice(property, effective, profile);
    const bool statsQueued = QueueOutput(client, stats.bytes.data(), stats.size, true);
    const bool partyQueued = property != protocol::character_property::health ||
        QueuePartyMemberHealth(client, profile.MaximumHp());
    // Original property23 and selected-stat updates precede its one-way chained DB16.
    // No queue acknowledgment rolls the already visible full runtime values back.
    database_.UpdateBaseProperty(client.characterId, wireRemaining, property, value);
    return pointsQueued && statsQueued && partyQueued;
}

} // namespace mainsvrt
