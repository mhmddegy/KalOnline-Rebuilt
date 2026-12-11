#pragma once

#include "mainsvrt/world/PlayerEvents.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt { namespace protocol {
namespace client_to_main { namespace player_events {
enum class Mode : std::uint8_t { None = 0, Dice = 1, Sponsor = 3, Appearance = 4, ItemExchange = 7 };
} }
namespace main_to_client { namespace dice_event {
enum class Result : std::uint8_t { BelowLevel = 24, MissingStake = 25, Rolled = 26 };
} }
namespace main_to_client { namespace sponsor_event {
enum class Result : std::uint8_t { InvalidName = 6, IneligibleAccount = 7, Self = 8, Success = 9 };
} }
namespace main_to_db { namespace event_exchange {
constexpr std::uint8_t itemReason = 24;
} }
client_to_main::player_events::Mode DecodeClientEventMode(std::uint8_t row, const std::uint8_t* data,
    std::size_t size) noexcept;
struct DiceEventRequest {
    std::uint8_t choice = 0;
    std::uint8_t stake = 0;
};
bool DecodeDiceEventRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    DiceEventRequest& request) noexcept;
std::array<std::uint8_t,5> EncodeDiceEventRefusal(main_to_client::dice_event::Result result);
std::array<std::uint8_t,8> EncodeDiceEventRound(const DiceEventRound& round);
std::array<std::uint8_t,10> EncodeEventExchangeMissingToken();
std::array<std::uint8_t,4> EncodeEventExchangeInventoryFull();

struct PlayerAppearance {
    std::uint8_t face = 0;
    std::uint8_t hair = 0;
};
bool DecodeAppearanceEvent(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    PlayerAppearance& appearance) noexcept;
std::array<std::uint8_t,4> EncodeAppearanceCooldownNotice();
std::array<std::uint8_t,9> EncodeAppearanceNotice(std::uint32_t actorId, PlayerAppearance appearance);
std::array<std::uint8_t,9> EncodeAppearanceSave(std::uint32_t characterId, PlayerAppearance appearance);

enum class SponsorReplySource { Data, Auth };
struct SponsorEventReply {
    std::uint32_t actorId = 0;
    std::uint32_t sponsorAccountId = 0;
    std::uint8_t result = 0;
    SponsorReplySource source = SponsorReplySource::Data;
};
bool DecodeSponsorEventReply(const std::uint8_t* frame, std::size_t size, SponsorReplySource source,
    SponsorEventReply& reply) noexcept;
std::vector<std::uint8_t> EncodeSponsorLookup(std::uint32_t actorId, const std::string& name);
std::array<std::uint8_t,16> EncodeSponsorRegistration(std::uint32_t actorId, std::uint32_t requesterAccountId,
    std::uint32_t sponsorAccountId);
std::array<std::uint8_t,6> EncodeSponsorEventNotice(std::uint8_t result);

// Called only when Event bit4 supplies this section. Leaves cursor/output
// unchanged on truncation. Wire order prepends; duplicate/unknown types remain.
bool DecodePlayerEvents(const std::uint8_t*& cursor,const std::uint8_t* end,PlayerEventList& events);
// Empty list means no request. Count/type project to BYTE, tick stays DWORD;
// packedState is never saved. Beyond a WORD frame is explicitly unsupported.
std::vector<std::uint8_t> EncodePlayerEventSave(std::uint32_t characterId,const PlayerEventList& events);
}} // namespace mainsvrt::protocol
