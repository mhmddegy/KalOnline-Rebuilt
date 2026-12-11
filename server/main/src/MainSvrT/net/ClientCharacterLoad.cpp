#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/AuthPeer.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/WorldMaps.h"
#include "mainsvrt/world/KnightPhysicalPassive.h"
#include "mainsvrt/world/ArcherPhysicalPassive.h"

#include <algorithm>
#include <bitset>
#include <ctime>
#include <limits>
#include <new>
#include <utility>

namespace mainsvrt {

std::shared_ptr<CClientListener::Connection> CClientListener::FindLoadedCharacter(std::uint32_t characterId) const
{
    const auto session = loadedCharacterSessions_.find(characterId);
    if (session == loadedCharacterSessions_.end()) {
        return {};
    }
    const auto found = clients_.find(session->second);
    if (found == clients_.end() || found->second->socket == INVALID_SOCKET) {
        return {};
    }
    return found->second;
}

std::shared_ptr<CClientListener::Connection> CClientListener::FindLoadedCharacterByName(const char* name) const
{
    const auto character = loadedCharacterNames_.find(name);
    return character == loadedCharacterNames_.end() ? nullptr : FindLoadedCharacter(character->second);
}

bool CClientListener::HandleCharacterSelection(Connection& client, std::uint8_t row, const std::uint8_t* data)
{
    const auto characterId = CClientHandshake::DecodeDword(row, data);
    const auto guildId = CClientHandshake::DecodeDword(row, data + 4);
    // The player constructor samples once before the load request. Timer ownership starts on registration.
    client.nextRestRecovery = client.nextHpRecovery = client.nextMpRecovery = tickSource_();
    client.nextCocoonRage = client.nextRestRecovery;
    client.nextItemUse = client.nextRestRecovery;
    client.revivalDeadline = 0;
    client.lastDamageTick = 0;
    const auto guildLoad = guildRegistry_.SelectLoad(guildId, tickSource_());
    if (!database_.RequestCharacterLoad(client.sessionId, client.accountId, characterId,
                                        guildLoad.loadId, guildLoad.allianceDetails)) {
        return false;
    }
    client.characterId = characterId;
    client.phase = Connection::Phase::CharacterLoading;
    return true;
}

void CClientListener::OnDbCharacterLoad(const DbCharacterLoadResult& result)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto found = clients_.find(result.sessionId);
    if (found == clients_.end() || found->second->socket == INVALID_SOCKET ||
        found->second->phase != Connection::Phase::CharacterLoading) {
        return;
    }
    const auto owner = found->second;
    auto& client = *owner;
    if (result.outcome == protocol::character_load_result::loaded && client.characterId) {
        try {
            auto profile = std::make_shared<CharacterProfile>();
            if (DecodeCharacterProfile(result.body, result.size, config_.eventFlags,
                                       itemDefinitions_, config_.country, *profile)) {
                const char* correctedNames[] = {"XAttack", "XMagic", "XDefense", "XHit", "XDodge"};
                for (const auto mask : profile->armorModifierCorrections) {
                    for (unsigned modifier = 0; modifier < 5; ++modifier) {
                        if (mask & (1u << modifier)) {
                            log_.Add(CLog::Error, "CItemDefense::Init() Error (PID:%d m_n%s:%d)",
                                     client.characterId, correctedNames[modifier], 0);
                        }
                    }
                }
                profile->armorModifierCorrections.clear();
                // Both snapshots precede _Create, which can reject a missing map.
                if (!QueueSkillSnapshot(client, *profile) || !ApplyLoadedEnforcedOptions(client, *profile) ||
                    !QueueQuestSnapshot(client, *profile) || !ActivateLoadedStateMarkers(client, *profile)) {
                    Retire(client);
                    return;
                }
                if (!InstallLoadedGuild(*profile)) {
                    Retire(client);
                    return;
                }
                if (loadedCharacterSessions_.emplace(client.characterId, client.sessionId).second) {
                    client.loadedCharacter = std::move(profile);
                    loadedCharacterNames_.emplace(client.loadedCharacter->name, client.characterId);
                    if (!AssociateLoadedGuild(client)) {
                        Retire(client);
                        return;
                    }
                    if (!maps_.HasSurface(client.loadedCharacter->properties.map)) {
                        if (!ReturnToCharacterSelection(client, protocol::client_message::characterLoadFailed)) Retire(client);
                        return;
                    }
                    // Original452360 registers both PID and runtime ID before
                    // activation; spatial placement remains a later C2S11 step.
                    if (!RegisterCharacterIdentity(client)) {
                        Retire(client);
                        return;
                    }
                    UpdateMentoringPresence(client, true);
                    playerRegistry_.Register(client.loadedCharacter);
                    client.nextChatTick = tickSource_();
                    const auto* marker = client.loadedCharacter->stateMarkers.Find(protocol::StateMarkerType::Knockout);
                    if (marker) {
                        client.nextAttackAt = client.revivalDeadline = tickSource_() + marker->remainingSeconds * 1000u;
                    }
                    client.phase = Connection::Phase::CharacterLoaded;
                    if (!QueueLoadedCharacter(client)) {
                        Retire(client);
                    } else if (config_.eventFlags & protocol::event_flag::authReward) {
                        auth_.QueryReward(client.accountId, client.characterId);
                    }
                    return;
                }
            }
        } catch (const std::bad_alloc&) {
            Retire(client);
            return;
        }
    }
    const auto message = result.outcome == protocol::character_load_result::loaded ||
        result.outcome == protocol::character_load_result::guildMismatch
        ? protocol::client_message::characterLoadFailed : protocol::client_message::characterNotFound;
    if (!ReturnToCharacterSelection(client, message)) {
        Retire(client);
    }
}

bool CClientListener::QueueSkillSnapshot(Connection& client, const CharacterProfile& profile)
{
    if (profile.skills.empty()) {
        return true;
    }
    if (profile.characterClass == 0 &&
        protocol::FindPersistedSkillSlot(profile.skills, knight_skill::physicalPassive) != profile.skills.size() &&
        !QueueKnightPhysicalPassiveProperties(client, profile.UnequippedPhysicalAttack())) {
        return false;
    }
    if (profile.characterClass == 2 &&
        protocol::FindPersistedSkillSlot(profile.skills, archer_skill::physicalPassive) != profile.skills.size() &&
        !QueueArcherPhysicalPassiveProperties(client, profile.UnequippedPhysicalAttack())) {
        return false;
    }
    //47FC00 applies slot0..83 before raw16. Archer5's4816F0 is a
    // separate hit callback after physical2 and before vitality30.
    if(profile.characterClass==2 && protocol::FindPersistedSkillSlot(profile.skills,5)!=profile.skills.size()) {
        const auto hit=protocol::EncodePropertyWord(protocol::character_property::hit,
            static_cast<std::uint16_t>(profile.UnequippedPhysicalAttack().hit));
        if(!QueueOutput(client,hit.data(),static_cast<DWORD>(hit.size()),true))return false;
    }
    if (profile.ReinforceVitality()) {
        const auto hp = protocol::EncodeMaximumHpNotice(profile.properties.currentHp, profile.MaximumHp());
        if (!QueueOutput(client, hp.data(), static_cast<DWORD>(hp.size()), true)) {
            return false;
        }
    }
    std::array<std::uint8_t, protocol::maxSkillSnapshotSize> packet;
    const auto size = protocol::EncodeSkillSnapshot(profile.skills, packet.data(), packet.size());
    return size && QueueOutput(client, packet.data(), size, true);
}

bool CClientListener::QueueQuestSnapshot(Connection& client, CharacterProfile& profile)
{
    auto& flags = profile.questFlags;
    if (flags.empty()) {
        return true;
    }

    std::array<std::uint8_t, protocol::maxQuestSnapshotSize> packet;
    const auto size = protocol::EncodeQuestSnapshot(flags, packet.data(), packet.size());
    constexpr auto questIdCount = std::size_t{1} << std::numeric_limits<std::uint16_t>::digits;
    std::bitset<questIdCount> seen;
    const auto duplicates = std::remove_if(flags.begin(), flags.end(), [&](const protocol::QuestFlag& entry) {
        if (seen.test(entry.questId)) {
            log_.Add(CLog::Error, "CPlayer::OnLoadPlayer() Duplicate Quest. (PID:%d, Quest:%d)",
                     static_cast<int>(client.characterId), static_cast<int>(entry.questId));
            return true;
        }
        seen.set(entry.questId);
        return false;
    });
    // The client receives the counted DB snapshot. The profile keeps the first row of each ID.
    flags.erase(duplicates, flags.end());
    return size && QueueOutput(client, packet.data(), size, true);
}

bool CClientListener::QueueLoadedCharacter(Connection& client)
{
    if (!QueueLoadedEquipment(client)) {
        return false;
    }
    const auto& profile = *client.loadedCharacter;
    std::array<std::uint8_t, protocol::maxInventoryPacketSize> inventory;
    const auto inventorySize = protocol::EncodeCharacterInventory(profile.inventory, inventory.data(), inventory.size());
    const auto properties = protocol::EncodeCharacterPropertySnapshot(profile);
    const auto& calendar = calendar_.Date();
    std::uint8_t loaded[13] = {13, 0, protocol::main_to_client::characterLoaded,
                              static_cast<std::uint8_t>(calendar.minute), static_cast<std::uint8_t>(calendar.hour)};
    protocol::WriteU32(loaded + 5, profile.properties.x);
    protocol::WriteU32(loaded + 9, profile.properties.y);
    return inventorySize && QueueOutput(client, inventory.data(), inventorySize, true) &&
        QueueOutput(client, properties.data(), static_cast<DWORD>(properties.size()), true) &&
        QueueOutput(client, loaded, sizeof loaded, true) &&
        QueueMapState(client);
}

bool CClientListener::QueueStorageSnapshot(Connection& client)
{
    std::array<std::uint8_t, protocol::maxStoragePacketSize> packet;
    const auto size = protocol::EncodeStoredInventory(client.loadedCharacter->storage, packet.data(), packet.size());
    return size && QueueOutput(client, packet.data(), size, true);
}

} // namespace mainsvrt
