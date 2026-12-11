#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/CharacterNames.h"
#include "mainsvrt/protocol/PlayerRename.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/PlayerRename.h"

#include <ctime>
#include <new>

namespace mainsvrt {
namespace {
std::uint32_t RenameEpochNow() noexcept
{
    return static_cast<std::uint32_t>(_time32(nullptr));
}
}

bool CClientListener::QueuePlayerRenameNotice(Connection& client,
    protocol::main_to_client::playerRename::Result result, const std::string& name)
{
    const auto packet = protocol::EncodePlayerRenameNotice(result, name);
    return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
}

bool CClientListener::HandlePlayerRename(Connection& client, std::uint8_t row,
    const std::uint8_t* data, std::size_t size)
{
    using Result = protocol::main_to_client::playerRename::Result;
    const auto character = client.loadedCharacter;
    if (!character) return true;
    std::string proposed;
    if (!protocol::DecodePlayerRenameRequest(row, data, size, proposed)) return false;
    if (character->extendedMagicState & player_rename::extendedCooldownMask)
        return QueuePlayerRenameNotice(client, Result::Cooldown, {});
    const bool valid = protocol::IsValidLocalizedName(proposed.data(), proposed.size(), config_.country);
    const auto nameAdmission = AdmitPlayerRename(character->extendedMagicState, character->name, proposed, valid, true);
    if (nameAdmission == PlayerRenameAdmission::InvalidName)
        return QueuePlayerRenameNotice(client, Result::InvalidName, proposed);
    if (!FindPlayerRenameScroll(character->inventory).found)
        return QueuePlayerRenameNotice(client, Result::MissingScroll, {});

    const auto actor = client.worldCharacterId;
    const auto player = client.characterId;
    const auto oldName = character->name;
    const bool queued = AttachEpochCooldown(client, *character, protocol::StateMarkerType::PlayerRenameCooldown);
    database_.RequestPlayerRename(actor, player, oldName, proposed);
    return queued;
}

bool CClientListener::AttachEpochCooldown(Connection& client, CharacterProfile& character, protocol::StateMarkerType type)
{
    const auto expiry = PlayerRenameDeadline(RenameEpochNow());
    // The original rename and appearance callers share this 21-day period and continue after refused attachment.
    bool attached = false;
    if (CanInstallFreshPlayerRenameEffect(character.magicState)) {
        try { attached = character.stateMarkers.Attach(type, expiry); }
        catch (const std::bad_alloc&) { return true; }
    }
    if (!attached) return true;
    const auto mask = protocol::EpochStateMask(type);
    character.extendedMagicState |= mask;
    const auto packet = protocol::EncodeEpochStateAdd(mask, expiry - RenameEpochNow());
    const bool queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    database_.SaveStateMarker(client.characterId, type, expiry, protocol::main_to_db::StateMarkerMode::Insert);
    return queued;
}

bool CClientListener::HandleGuildRename(Connection& client, std::uint8_t row,
    const std::uint8_t* data, std::size_t size)
{
    using Result = protocol::main_to_client::guildRename::Result;
    const auto send = [&](Result result, const std::string& name = {}) {
        const auto packet = protocol::EncodeGuildRenameNotice(result, name);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    };
    const auto character = client.loadedCharacter;
    if (!character) return true;
    std::string proposed;
    if (!protocol::DecodePlayerRenameRequest(row, data, size, proposed)) return false;
    constexpr auto type = protocol::StateMarkerType::GuildRenameCooldown;
    if (character->extendedMagicState & protocol::EpochStateMask(type)) return send(Result::Cooldown);
    const auto guild = character->guildId;
    if (!guild || guild != client.characterId) return send(Result::NotOwner);
    const auto oldName = character->guild.guildName;
    if (oldName == proposed || !protocol::IsValidLocalizedName(proposed.data(), proposed.size(), config_.country))
        return send(Result::InvalidName, proposed);
    if (!FindGuildRenameScroll(character->inventory).found) return send(Result::MissingScroll);
    const bool queued = AttachEpochCooldown(client, *character, type);
    database_.RequestGuildRename(client.worldCharacterId, guild, oldName, proposed);
    return queued;
}

bool CClientListener::RemovePlayerRenameCooldown(Connection& client, CharacterProfile& character,
    std::uint32_t expiry)
{
    return RemoveExtendedStateMarker(client, character, protocol::StateMarkerType::PlayerRenameCooldown, expiry);
}

bool CClientListener::RemoveExtendedStateMarker(Connection& client, CharacterProfile& character,
    protocol::StateMarkerType type, std::uint32_t expiry)
{
    const auto mask = protocol::EpochStateMask(type) | protocol::PaidDeathBuffMask(type) | protocol::TimedCombatBuffMask(type) |
        (type == protocol::StateMarkerType::ProtectionCharges58 ? protocol::protectionCharges58Mask : 0);
    character.extendedMagicState &= ~mask;
    const auto packet = protocol::EncodeEpochStateRemove(mask);
    const bool queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    database_.SaveStateMarker(client.characterId, type, expiry, protocol::main_to_db::StateMarkerMode::Delete);
    return queued;
}

bool CClientListener::ActivateLoadedStateMarkers(Connection& client, CharacterProfile& character)
{
    bool queued = true;
    auto& markers = character.stateMarkers;
    //40B330 loads in wire order and links at the head. Decode retained the
    //head order; walk backward to emit the original loaded callback sequence.
    for (auto remaining = markers.Size(); remaining; --remaining) {
        const auto index = remaining - 1;
        const auto marker = markers.At(index);
        const auto paidMask = protocol::PaidDeathBuffMask(marker.type) | protocol::TimedCombatBuffMask(marker.type) |
            (marker.type == protocol::StateMarkerType::ProtectionCharges58 ? protocol::protectionCharges58Mask : 0);
        if (paidMask) {
            character.extendedMagicState |= paidMask;
            const auto packet = protocol::EncodeEpochStateAdd(paidMask,marker.remainingSeconds);
            queued = QueueOutput(client,packet.data(),static_cast<DWORD>(packet.size()),true) && queued;
            if (marker.type == protocol::StateMarkerType::HealthBuff107) {
                const ItemModifier modifier{ItemModifierProperty::Health, marker.magnitude, 0, 1};
                queued = ApplyItemModifier(client, character, modifier, true, true) && queued;
            }
            continue;
        }
        if (!protocol::IsEpochStateMarker(marker.type)) continue;
        const auto comparison = RenameEpochNow();
        if (PlayerRenameEffectExpired(marker.EpochExpiry(), comparison)) {
            database_.SaveStateMarker(client.characterId, marker.type, marker.EpochExpiry(), protocol::main_to_db::StateMarkerMode::Delete);
            markers.RemoveAt(index);
        } else {
            const auto load = LoadPlayerRenameEffect(marker.EpochExpiry(), comparison, RenameEpochNow());
            const auto mask = protocol::EpochStateMask(marker.type);
            character.extendedMagicState |= mask;
            const auto packet = protocol::EncodeEpochStateAdd(mask, load.remainingSeconds);
            queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && queued;
        }
    }
    return queued;
}

void CClientListener::OnDbPlayerRename(const protocol::PlayerRenameReply& reply)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindRegisteredCharacter(reply.actorId);
    if (!owner || !owner->loadedCharacter) return;
    auto& client = *owner;
    const auto character = client.loadedCharacter;
    const auto plan = PlanPlayerRenameReply(reply.result, character->deleting);
    bool queued = true;
    if (plan.renameLiveAndIndex) {
        loadedCharacterNames_.erase(character->name);
        character->name = reply.name;
        //Original ignores duplicate insertion's result; no new refusal path.
        loadedCharacterNames_.emplace(character->name, client.characterId);
    }
    const auto guildId = character->guildId;
    const auto playerId = client.characterId;
    if (plan.removeCooldown) {
        const auto type = protocol::StateMarkerType::PlayerRenameCooldown;
        const auto* marker = character->stateMarkers.Find(type);
        if (marker) {
            queued = RemovePlayerRenameCooldown(client, *character, marker->EpochExpiry());
            character->stateMarkers.Remove(type); //Only the first linked97 is removed.
        }
    }
    if (plan.consumeScroll) {
        const auto source = FindPlayerRenameScroll(character->inventory);
        if (source.found) queued = ConsumeOwnedItem(client, source.id, 1, protocol::item_reason::useItem) && queued;
        else log_.Add(CLog::Error, "OnChangePlayerName() RemoveItem Error (%d)", player_rename::scrollIndex);
    }
    if (plan.updateGuildMemberName)
        guildRegistry_.RenameMember(guildId, playerId, reply.name);
    const auto result = plan.succeeded ? protocol::main_to_client::playerRename::Result::Succeeded
                                      : protocol::main_to_client::playerRename::Result::Refused;
    queued = QueuePlayerRenameNotice(client, result, reply.name) && queued;
    if (!queued) Retire(client);
}

void CClientListener::OnDbGuildRename(const protocol::GuildRenameReply& reply)
{
    using Result = protocol::main_to_client::guildRename::Result;
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindRegisteredCharacter(reply.actorId);
    if (!owner || !owner->loadedCharacter) return;
    auto& client = *owner;
    const auto character = client.loadedCharacter;
    auto result = Result::Refused;
    bool queued = true;
    if (!reply.result) {
        constexpr auto type = protocol::StateMarkerType::GuildRenameCooldown;
        const auto* marker = character->stateMarkers.Find(type);
        if (marker) {
            queued = RemoveExtendedStateMarker(client, *character, type, marker->EpochExpiry());
            character->stateMarkers.Remove(type);
        }
    } else {
        result = Result::Succeeded;
        character->guild.guildName = reply.name;
        const auto scroll = FindGuildRenameScroll(character->inventory);
        if (scroll.found) queued = ConsumeOwnedItem(client, scroll.id, 1, protocol::item_reason::useItem);
        else log_.Add(CLog::Error, "OnChangeGuildName() RemoveItem Error (%d)", guild_rename::scrollIndex);

        const auto recipients = guildRegistry_.RenameGuild(character->guildId, client.characterId, reply.name);
        const auto news = protocol::EncodeGuildRenameNotice(Result::Changed, reply.name);
        for (const auto sessionId : recipients) {
            const auto found = clients_.find(sessionId);
            if (found == clients_.end()) continue;
            const auto recipient = found->second;
            if (!recipient->loadedCharacter || recipient->socket == INVALID_SOCKET) continue;
            recipient->loadedCharacter->guild.guildName = reply.name;
            const bool sent = QueueOutput(*recipient, news.data(), static_cast<DWORD>(news.size()), true);
            if (recipient == owner) queued = sent && queued;
            else if (!sent) Retire(*recipient);
        }
    }

    const auto notice = protocol::EncodeGuildRenameNotice(result, reply.name);
    queued = QueueOutput(client, notice.data(), static_cast<DWORD>(notice.size()), true) && queued;
    if (!queued) Retire(client);
}
} // namespace mainsvrt
