#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

namespace main_to_client {
namespace npc {
constexpr std::uint8_t neutralTaxRate = 100;
constexpr std::uint8_t siegePageMode = 0;
constexpr std::uint32_t initialSiegeState = 0;
constexpr std::uint8_t rateChanged = 69;
constexpr std::uint8_t sealAlreadyActive = 91;
constexpr std::uint8_t sealMissingItem = 92;
constexpr std::uint8_t sealStarted = 93;
constexpr std::uint8_t sealEnded = 94;
constexpr std::uint32_t sealActiveState = 1;
constexpr std::uint8_t scenarioMissingItem = 115;
constexpr std::uint8_t scenarioStarted = 116;
constexpr std::uint8_t scenarioEnded = 117;
constexpr std::uint32_t scenarioActiveState = 16;
}
}
namespace main_to_db {
namespace npc {
constexpr std::uint8_t scenarioItemReason = 9;
}
namespace merchant {
constexpr std::uint8_t buyReason = 7;
constexpr std::uint8_t sellReason = 8;
}
}

struct NpcBuyRow { std::uint16_t index; std::uint16_t quantity; };
struct NpcSaleRow { std::uint32_t id; std::uint16_t quantity; };
struct NpcBuyRequest {
    std::uint32_t actorId;
    std::uint8_t suppliedRate;
    std::uint8_t count;
    std::array<NpcBuyRow, 255> items;
};
struct NpcSaleRequest {
    std::uint32_t actorId;
    std::uint8_t count;
    std::array<NpcSaleRow, 255> items;
};

bool DecodeNpcActorRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& actorId);
bool DecodeNpcActionRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& actorId);
bool DecodeNpcBuy(std::uint8_t row, const std::uint8_t* data, std::size_t size, NpcBuyRequest& request);
bool DecodeNpcSale(std::uint8_t row, const std::uint8_t* data, std::size_t size, NpcSaleRequest& request);
std::array<std::uint8_t, 7> EncodeNpcPage(std::uint32_t html);
std::array<std::uint8_t, 12> EncodeSiegeNpcPage(std::uint32_t state, std::uint32_t html);
std::array<std::uint8_t, 4> EncodeNpcTaxQuote(std::uint8_t rate);
std::array<std::uint8_t, 5> EncodeNpcRateChanged(std::uint8_t rate);
std::array<std::uint8_t, 6> EncodeNpcScenarioNotice(std::uint8_t message, std::uint16_t value);

} // namespace protocol
} // namespace mainsvrt
