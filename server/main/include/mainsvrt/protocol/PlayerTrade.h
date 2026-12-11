#pragma once

#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/world/PlayerTrade.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mainsvrt {
namespace protocol {

namespace main_to_client {
namespace trade {
constexpr std::uint8_t itemReason = 10;
namespace answer {
constexpr std::uint8_t refused = 0;
constexpr std::uint8_t accepted = 1;
}
namespace end {
constexpr std::uint8_t completed = 1;
constexpr std::uint8_t failed = 2;
constexpr std::uint8_t canceled = 3;
}
namespace message {
constexpr std::uint8_t busy = 19;
constexpr std::uint8_t capacity = 20;
constexpr std::uint8_t invalidOffer = 21;
constexpr std::uint8_t confirmed = 22;
constexpr std::uint8_t tooFar = 24;
constexpr std::uint8_t answerTargetState = 60;
}
namespace control {
constexpr std::uint8_t ownerControl = 7;
constexpr std::uint8_t targetControl = 8;
}
}
}
namespace main_to_db {
namespace trade {
constexpr std::uint8_t itemReason = 10;
}
}

struct TradeAnswerRequest {
    std::uint8_t accepted;
    std::uint32_t targetId;
};

bool DecodeTradeTarget(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& target);
bool DecodeTradeAnswer(std::uint8_t row, const std::uint8_t* data, std::size_t size, TradeAnswerRequest& result);
bool DecodeTradeOffers(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                       std::vector<PlayerTradeOffer>& offers);
std::array<std::uint8_t, 7> EncodeTradeRequest(std::uint32_t requesterId);
std::array<std::uint8_t, 8> EncodeTradeAnswer(std::uint8_t mode, std::uint32_t otherId);
std::array<std::uint8_t, 4> EncodeTradeEnd(std::uint8_t mode);
std::array<std::uint8_t, 4> EncodeTradeMessage(std::uint8_t code, bool control = false);
std::array<std::uint8_t, 8> EncodeTradedItemRemoval(std::uint32_t itemId);
std::vector<std::uint8_t> EncodeTradeOffers(const std::vector<InventoryItem>& items);

} // namespace protocol
} // namespace mainsvrt
