#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/AuthPeer.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/Friends.h"
#include "mainsvrt/protocol/PlayerEvents.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/GeneratedItems.h"

#include <algorithm>
#include <new>

namespace mainsvrt {
namespace {
auto FindEventToken(const std::vector<protocol::InventoryItem>& inventory, std::uint16_t index, std::uint8_t quantity)
{
    return std::find_if(inventory.begin(), inventory.end(), [=](const protocol::InventoryItem& item) {
        return item.index == index && item.SupportsGenericItemOperations() && item.quantity >= quantity &&
            !(item.quantity & 0x80000000u);
    });
}
}

bool CClientListener::HandleClientEvent(Connection& client, std::uint8_t row,
    const std::uint8_t* data, std::size_t size)
{
    if (!client.loadedCharacter || client.loadedCharacter->deleting) return true;
    using Mode = protocol::client_to_main::player_events::Mode;
    switch (protocol::DecodeClientEventMode(row, data, size)) {
    case Mode::Dice: return HandleDiceEvent(client, row, data + 1, size - 1);
    case Mode::Sponsor: return HandleSponsorEvent(client, row, data + 1, size - 1);
    case Mode::Appearance: return HandleAppearanceEvent(client, row, data + 1, size - 1);
    case Mode::ItemExchange: return HandleEventExchange(client);
    default: return true;
    }
}

bool CClientListener::HandleSponsorEvent(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (!(config_.eventFlags & sponsor_event::enabledFlag) ||
        client.loadedCharacter->properties.level < sponsor_event::minimumLevel) return true;

    using Result = protocol::main_to_client::sponsor_event::Result;
    const auto refuse = [&](Result result) {
        const auto packet = protocol::EncodeSponsorEventNotice(static_cast<std::uint8_t>(result));
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    };
    if (client.accountId < sponsor_event::minimumAccountId || (client.accountId & 0x80000000u))
        return refuse(Result::IneligibleAccount);

    std::string name;
    if (!protocol::DecodeFriendName(row,data,size,name)) return refuse(Result::InvalidName);
    const auto sponsor = FindLoadedCharacterByName(name.c_str());
    if (sponsor.get() == &client) return refuse(Result::Self);
    if (sponsor) {
        auth_.RegisterEventSponsor(client.worldCharacterId,client.accountId,sponsor->accountId);
    } else {
        // Keep raw quote bytes out of the existing unbound Data38 lookup.
        if (name.find('\'') != std::string::npos) return refuse(Result::InvalidName);
        database_.LookupEventSponsor(client.worldCharacterId,name);
    }
    return true;
}

void CClientListener::OnSponsorEventReply(const protocol::SponsorEventReply& reply)
{
    using Result = protocol::main_to_client::sponsor_event::Result;
    const std::lock_guard<std::mutex> lock(mutex_);
    const auto owner = FindRegisteredCharacter(reply.actorId);
    if (!owner) return;
    auto result = reply.result;
    if (reply.source == protocol::SponsorReplySource::Data && result == static_cast<std::uint8_t>(Result::Success)) {
        if (reply.sponsorAccountId != owner->accountId) {
            auth_.RegisterEventSponsor(reply.actorId,owner->accountId,reply.sponsorAccountId);
            return;
        }
        result = static_cast<std::uint8_t>(Result::Self);
    }
    const auto packet = protocol::EncodeSponsorEventNotice(result);
    if (!QueueOutput(*owner,packet.data(),static_cast<DWORD>(packet.size()),true)) Retire(*owner);
}

bool CClientListener::HandleAppearanceEvent(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (config_.country == 1 || !(config_.eventFlags & appearance_event::enabledFlag)) return true;
    auto& character = *client.loadedCharacter;
    constexpr auto type = protocol::StateMarkerType::AppearanceCooldown;
    if (character.extendedMagicState & protocol::EpochStateMask(type)) {
        const auto packet = protocol::EncodeAppearanceCooldownNotice();
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }

    protocol::PlayerAppearance appearance;
    if (!protocol::DecodeAppearanceEvent(row,data,size,appearance)) return true;
    character.face = appearance.face;
    character.hair = appearance.hair;
    const bool cooldownQueued = AttachEpochCooldown(client,character,type);
    const auto packet = protocol::EncodeAppearanceNotice(client.worldCharacterId,appearance);
    const auto& position = character.properties;
    const bool sceneQueued = BroadcastPlayerSightPacket(client,packet.data(),static_cast<DWORD>(packet.size()),position.x,position.y);
    database_.SaveAppearance(client.characterId,appearance);
    return cooldownQueued && sceneQueued;
}

bool CClientListener::HandleDiceEvent(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size)
{
    if (!(config_.eventFlags & dice_event::enabledFlag)) return true;
    const auto& character = *client.loadedCharacter;
    using Result = protocol::main_to_client::dice_event::Result;
    if (character.properties.level < dice_event::minimumLevel) {
        const auto packet = protocol::EncodeDiceEventRefusal(Result::BelowLevel);
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }
    protocol::DiceEventRequest request;
    if (!protocol::DecodeDiceEventRequest(row, data, size, request)) return true;
    const auto source = FindEventToken(character.inventory,dice_event::token,request.stake);
    if (source == character.inventory.end()) {
        const auto packet = protocol::EncodeDiceEventRefusal(Result::MissingStake);
        const bool queued = QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
        log_.Add(CLog::Error, "ProcessEvent() RemoveItem Error (%d)", dice_event::token);
        return queued;
    }

    bool queued = ConsumeOwnedItem(client, source->id, request.stake, protocol::item_reason::useItem);
    const auto first = random_.Next();
    const auto second = random_.Next();
    const auto round = ResolveDiceEvent(request.choice, request.stake, first, second);
    if (round.payout) GrantEventReward(client, {event_exchange::currency,0,round.payout,-1}, queued);
    const auto packet = protocol::EncodeDiceEventRound(round);
    return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true) && queued;
}

bool CClientListener::HandleEventExchange(Connection& client)
{
    if (config_.country != 1 || !(config_.eventFlags & event_exchange::enabledFlag)) return true;
    const auto& character = *client.loadedCharacter;
    const auto& inventory = character.inventory;
    if (FindEventToken(inventory,event_exchange::token,1) == inventory.end()) {
        const auto packet = protocol::EncodeEventExchangeMissingToken();
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }

    const bool protectedFromDeathCount = (character.extendedMagicState & protocol::deathCountProtectionMask) != 0;
    const auto reward = ChooseEventExchangeReward(protectedFromDeathCount, random_.Next());
    const bool buffReward = reward == EventExchangeReward::DeathProtection;
    if (!buffReward && character.InventorySlotsUsed() >= static_cast<std::int64_t>(protocol::maxCharacterInventoryItems)) {
        const auto packet = protocol::EncodeEventExchangeInventoryFull();
        return QueueOutput(client, packet.data(), static_cast<DWORD>(packet.size()), true);
    }

    constexpr auto reason = protocol::main_to_db::event_exchange::itemReason;
    bool queued = true;
    if (buffReward) {
        queued = AttachPaidDeathBuff(client, protocol::StateMarkerType::DeathCountProtection,
            event_exchange::protectionSeconds);
    } else {
        const auto request = reward == EventExchangeReward::Currency
            ? GeneratedItemRequest{event_exchange::currency,0,event_exchange::currencyReward,-1}
            : GeneratedItemRequest{ChooseEventExchangeItem(random_.Next()),0,1,-1};
        GrantEventReward(client, request, queued);
    }

    const auto token = FindEventToken(inventory,event_exchange::token,1);
    if (token == inventory.end()) {
        log_.Add(CLog::Error, "CPlayer::ProcessEvent() Failed to remove item(%d) on Event(%d)",
            event_exchange::token, static_cast<int>(protocol::client_to_main::player_events::Mode::ItemExchange));
        return queued;
    }
    return ConsumeOwnedItem(client, token->id, 1, reason) && queued;
}

void CClientListener::GrantEventReward(Connection& client, const GeneratedItemRequest& request, bool& queued)
{
    protocol::InventoryItem item;
    GeneratedItemStatus status;
    try {
        status = CreateGeneratedItem(itemDefinitions_, config_.country, config_.itemVersion, request, item);
    } catch (const std::bad_alloc&) {
        return;
    }
    if (status == GeneratedItemStatus::Created) {
        InsertOwnedItem(client, item, protocol::main_to_db::event_exchange::itemReason, queued, false);
    } else if (status != GeneratedItemStatus::MissingDefinition) {
        log_.Add(CLog::Error, "Event exchange item creation is not reconstructed. (pid:%d, index:%d, result:%d)",
            static_cast<int>(client.characterId), request.index, static_cast<int>(status));
    }
}
} // namespace mainsvrt
