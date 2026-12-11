#include "ClientConnection.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/world/SkillDefinitions.h"

#include <algorithm>

namespace mainsvrt {
namespace {

constexpr std::uint64_t runningMagic = 1;
constexpr std::uint64_t unrecoveredType2Magic = 8;
constexpr std::uint64_t movementBuff12Magic = 0x2000;
constexpr std::int32_t runningVisitCost = 6;

} // namespace

bool CClientListener::SetRunning(Connection& client, bool enabled)
{
    auto& profile = *client.loadedCharacter;
    if (enabled) profile.magicState |= runningMagic;
    else profile.magicState &= ~runningMagic;
    const auto magic = protocol::EncodePlayerMagicState(client.worldCharacterId, profile.magicState);
    return BroadcastPlayerSightPacket(client, magic.data(), static_cast<DWORD>(magic.size()),
                                      profile.properties.x, profile.properties.y);
}

bool CClientListener::SpendRunMana(Connection& client, std::int32_t cost)
{
    auto& current = client.loadedCharacter->properties.currentMp;
    const auto remaining = static_cast<std::int32_t>(current - static_cast<std::uint32_t>(cost));
    current = static_cast<std::uint32_t>((std::max)(remaining, 0));
    const auto notice = protocol::EncodePropertyWord(protocol::character_property::currentMp,
                                                     static_cast<std::uint16_t>(current));
    return QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true);
}

bool CClientListener::HandleRunSkill(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    bool enabled = false;
    if (!protocol::DecodeRunSkillMode(row, data, size, enabled)) return true;
    auto& profile = *client.loadedCharacter;
    constexpr auto index = protocol::active_skill::running;
    const auto* definition = skillDefinitions_.Find(profile.characterClass, index);
    if (!definition || protocol::FindPersistedSkillSlot(profile.skills, index) == profile.skills.size()) return true;

    const bool running = (profile.magicState & runningMagic) != 0;
    if (enabled == running) return true;
    if (!enabled) return SetRunning(client, false);
    if (static_cast<std::int32_t>(profile.properties.currentMp) < definition->mpCost ||
        (profile.magicState & unrecoveredType2Magic)) return true;

    auto& markers = profile.stateMarkers;
    bool queued = true;
    if (profile.magicState & movementBuff12Magic) {
        constexpr auto movement = protocol::StateMarkerType::MovementBuff12;
        if (const auto* marker = markers.Find(movement)) {
            queued = RemoveMovementBuff12(client, profile, marker->magnitude);
            markers.Remove(movement);
        }
    }
    queued = SetRunning(client, true) && queued;
    queued = SetResting(client, 0) && queued;
    return SpendRunMana(client, definition->mpCost) && queued;
}

bool CClientListener::RecoverRunning(Connection& client)
{
    const auto& profile = *client.loadedCharacter;
    if (!(profile.magicState & runningMagic)) return true;
    if (static_cast<std::int32_t>(profile.properties.currentMp) < runningVisitCost) return SetRunning(client, false);
    return SpendRunMana(client, runningVisitCost);
}

bool CClientListener::SetResting(Connection& client, std::uint8_t mode)
{
    auto& profile = *client.loadedCharacter;
    const auto state = GeneralState(client);
    const auto& position = profile.properties;
    bool queued = true;
    if (mode) {
        if (state & character_state::resting) return true;
        profile.generalState |= character_state::resting;
        queued = SetRunning(client, false);
        client.nextRestRecovery = tickSource_() + 5000u;
    } else {
        if (!(state & character_state::resting) || (state & character_state::privateShop)) return true;
        profile.generalState &= ~character_state::resting;
        queued=RemoveRestBuffs(client) && queued;
    }
    const auto action = protocol::EncodeRestAction(client.worldCharacterId, mode);
    return BroadcastPlayerSightPacket(client, action.data(), static_cast<DWORD>(action.size()), position.x, position.y) && queued;
}

bool CClientListener::RecoverResting(Connection& client, std::uint32_t now)
{
    if (!(GeneralState(client) & character_state::resting) || now < client.nextRestRecovery) return true;
    auto& profile = *client.loadedCharacter;
    const auto rank=static_cast<std::uint32_t>(profile.RestingSkillRank());
    const auto amount = [&](unsigned factor, unsigned base) {
        // Original406E10 returns0 without drawing when both bounds are0.
        return factor * rank + (rank ? random_.Next() % (2 * rank + 1) : 0) + base;
    };
    auto& vitals = profile.properties;
    bool queued = true;
    const auto hpMaximum = profile.MaximumHp();
    if (static_cast<std::int32_t>(vitals.currentHp) < static_cast<std::int32_t>(hpMaximum)) {
        const auto total = vitals.currentHp + amount(7, 25);
        vitals.currentHp = static_cast<std::int32_t>(total) > static_cast<std::int32_t>(hpMaximum) ? hpMaximum : total;
        const auto notice = protocol::EncodePropertyWord(protocol::character_property::currentHp, static_cast<std::uint16_t>(vitals.currentHp));
        queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && queued;
        queued = QueuePartyMemberHealth(client, hpMaximum) && queued;
    }
    const std::uint32_t mpMaximum = profile.MaximumMp();
    if (static_cast<std::int32_t>(vitals.currentMp) < static_cast<std::int32_t>(mpMaximum)) {
        const auto total = vitals.currentMp + amount(6, 20);
        vitals.currentMp = static_cast<std::int32_t>(total) > static_cast<std::int32_t>(mpMaximum) ? mpMaximum : total;
        const auto notice = protocol::EncodePropertyWord(protocol::character_property::currentMp, static_cast<std::uint16_t>(vitals.currentMp));
        queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && queued;
    }
    client.nextRestRecovery = now + 4000;
    return queued;
}
} // namespace mainsvrt
