#include "ClientConnection.h"
#include "mainsvrt/protocol/ChatPackets.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/PairedPvp.h"
#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/config/MainConfig.h"

#include <algorithm>

namespace mainsvrt {
namespace {

constexpr std::uint16_t areaChatPrimaryItem = 513;
constexpr std::uint16_t areaChatFallbackItem = 514;
constexpr std::uint16_t globalChatPrimaryItem = 515;
constexpr std::uint16_t globalChatFallbackItem = 516;
constexpr unsigned areaChatTileRadius = 50;

} // namespace

bool CClientListener::HandleChat(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    constexpr std::uint32_t chatInterval = 1000;
    const auto now = tickSource_();
    if (now < client.nextChatTick) {
        return true;
    }
    client.nextChatTick = now + chatInterval;

    protocol::ChatMessage message;
    const auto route = protocol::DecodeChat(row, data, size, message);
    if (route == protocol::ChatRoute::Direct) {
        return HandleDirectChat(client, message);
    }
    if (route == protocol::ChatRoute::Party) {
        return QueuePartyChat(client, message);
    }
    if (route == protocol::ChatRoute::Guild || route == protocol::ChatRoute::Alliance) {
        return QueueGuildChat(client, message, route == protocol::ChatRoute::Alliance);
    }
    if (route == protocol::ChatRoute::AreaAnnouncement || route == protocol::ChatRoute::GlobalAnnouncement) {
        return HandlePaidChatAnnouncement(client, message, route == protocol::ChatRoute::GlobalAnnouncement);
    }
    if (route != protocol::ChatRoute::Local) {
        const auto invitation=config_.language.find(protocol::client_to_main::guild_message::invitationLanguage);
        std::string targetName;
        if(invitation!=config_.language.end() && protocol::DecodeGuildMemberCommand(
            message.bytes.data(),message.size,invitation->second,targetName))
            return HandleGuildInvitationCommand(client,targetName);
        const auto removal = config_.language.find(protocol::client_to_main::guild_message::removalLanguage);
        if (removal != config_.language.end() && protocol::DecodeGuildMemberCommand(
            message.bytes.data(),message.size,removal->second,targetName))
            return HandleGuildRemovalCommand(client,targetName);
        const auto appointment = config_.language.find(protocol::client_to_main::guild_message::appointmentLanguage);
        protocol::GuildAppointmentCommand appoint;
        if (appointment != config_.language.end() && protocol::DecodeGuildAppointmentCommand(
            message.bytes.data(),message.size,appointment->second,appoint))
            return HandleGuildAppointmentCommand(client,appoint);
        const auto isGuildCommand=[&](std::int32_t index) {
            const auto configured=config_.language.find(index);
            return configured!=config_.language.end() && protocol::IsGuildCommand(
                message.bytes.data(),message.size,configured->second);
        };
        if (isGuildCommand(protocol::client_to_main::guild_message::dissolutionLanguage))
            return HandleGuildDissolution(client,false);
        const auto titleChange = config_.language.find(protocol::client_to_main::guild_message::titleChangeLanguage);
        protocol::GuildTitleCommand title;
        if (titleChange != config_.language.end() && protocol::DecodeGuildTitleCommand(
            message.bytes.data(),message.size,titleChange->second,title)) return HandleGuildTitleChangeCommand(client,title);
        if (isGuildCommand(protocol::client_to_main::guild_message::connectTellEnableLanguage))
            return HandleGuildConnectTell(client,true);
        if (isGuildCommand(protocol::client_to_main::guild_message::connectTellDisableLanguage))
            return HandleGuildConnectTell(client,false);
        if (isGuildCommand(protocol::client_to_main::guild_message::todayMessageReadLanguage))
            return HandleGuildTodayMessageRead(client);
        const auto alliance=config_.language.find(protocol::client_to_main::guild_message::allianceProposalLanguage);
        protocol::GuildAllianceCommand proposal;
        if (alliance!=config_.language.end() && protocol::DecodeGuildAllianceCommand(
            message.bytes.data(),message.size,alliance->second,proposal)) return HandleGuildAllianceProposal(client,proposal);
        const auto command=config_.language.find(protocol::client_to_main::paired_pvp::surrenderLanguage);
        if (command!=config_.language.end() &&
            protocol::IsPairedPvpSurrender(message.bytes.data(),message.size,command->second))
            return FinishPairedPvp(client);
        return true;
    }
    const auto& profile = *client.loadedCharacter;
    const auto packet = protocol::EncodeChat(profile.name, message);
    if (!packet.size) {
        return false;
    }

    bool senderQueued = true;
    world_.VisitVisible(profile.properties.x, profile.properties.y, [&](SceneResident resident) {
        if (resident.kind != SceneResidentKind::Player) {
            return;
        }
        const auto peer = FindWorldCharacter(resident.id);
        if (peer && !peer->finishAfterWrite) {
            const bool queued = QueueOutput(*peer, packet.bytes.data(), packet.size, true);
            if (peer.get() == &client) {
                senderQueued = queued;
            }
        }
    }, SceneOrder::ReverseTileScan);
    return senderQueued;
}

bool CClientListener::HandlePaidChatAnnouncement(Connection& client, const protocol::ChatMessage& message, bool global)
{
    const auto& profile = *client.loadedCharacter;
    const auto& inventory = profile.inventory;
    const auto findToken = [&](std::uint16_t prototype) {
        return std::find_if(inventory.begin(), inventory.end(), [&](const protocol::InventoryItem& item) {
            return item.index == prototype && static_cast<std::int32_t>(item.quantity) > 0;
        });
    };
    auto source = findToken(global ? globalChatPrimaryItem : areaChatPrimaryItem);
    if (source == inventory.end()) source = findToken(global ? globalChatFallbackItem : areaChatFallbackItem);
    if (source == inventory.end() || !source->SupportsGenericItemOperations() || source->questCommon) return true;

    const auto packet = protocol::EncodeChat(profile.name, message);
    if (!packet.size) return false;
    bool senderQueued = ConsumeOwnedItem(client, source->id, 1, protocol::item_reason::useItem);
    const auto deliver = [&](Connection& recipient) {
        if (recipient.finishAfterWrite) return;
        const auto queued = QueueOutput(recipient, packet.bytes.data(), packet.size, true);
        if (&recipient == &client) senderQueued = senderQueued && queued;
    };
    if (global) {
        // The original global route walks successful load registrations in their original order.
        playerRegistry_.Visit([&](const CharacterProfile& loaded) {
            const auto owner = FindLoadedCharacterByName(loaded.name.c_str());
            if (owner && owner->loadedCharacter.get() == &loaded) deliver(*owner);
        });
    } else {
        world_.VisitPlayersInTileSquare(profile.properties.x, profile.properties.y, areaChatTileRadius,
            [&](std::uint32_t id) {
                if (const auto owner = FindWorldCharacter(id)) deliver(*owner);
            });
    }
    return senderQueued;
}

bool CClientListener::QueueGuildChat(Connection& client, const protocol::ChatMessage& message, bool alliance)
{
    const auto& profile = *client.loadedCharacter;
    if (!profile.guildAssociated) return true;
    const auto recipients = guildRegistry_.ChatRecipients(profile.guildId,client.characterId,client.sessionId,alliance);
    if (recipients.empty()) return true;
    const auto packet = protocol::EncodeChat(profile.name,message);
    if (!packet.size) return false;
    bool senderQueued = true;
    for (const auto sessionId : recipients) {
        const auto found = clients_.find(sessionId);
        if (found == clients_.end()) continue;
        const auto& recipient = found->second;
        if (!recipient->loadedCharacter || !recipient->loadedCharacter->guildAssociated ||
            (!alliance && recipient->loadedCharacter->guildId != profile.guildId) || recipient->finishAfterWrite) continue;
        const bool queued = QueueOutput(*recipient,packet.bytes.data(),packet.size,true);
        if (recipient.get() == &client) senderQueued = queued;
    }
    return senderQueued;
}

bool CClientListener::HandleDirectChat(Connection& client, const protocol::ChatMessage& message)
{
    protocol::ChatRecipient name;
    if (!protocol::DecodeDirectChatRecipient(message, name)) {
        return true;
    }
    const auto recipient = FindLoadedCharacterByName(name.data());
    if (!recipient) {
        const std::uint8_t unavailable[] = {4, 0, protocol::main_to_client::message,
                                            protocol::client_message::chatRecipientNotFound};
        return QueueOutput(client, unavailable, sizeof unavailable, true);
    }
    if (recipient.get() == &client) {
        return true;
    }
    const auto packet = protocol::EncodeChat(client.loadedCharacter->name, message);
    if (!packet.size) {
        return false;
    }
    const auto queued = QueueOutput(client, packet.bytes.data(), packet.size, true);
    QueueOutput(*recipient, packet.bytes.data(), packet.size, true);
    return queued;
}

} // namespace mainsvrt
