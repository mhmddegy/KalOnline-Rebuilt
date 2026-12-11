#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt { namespace protocol {
namespace main_to_db { namespace auth_reward {
constexpr std::uint8_t itemReason = 3;
} }
namespace main_to_client { namespace auth_reward {
constexpr std::uint8_t invalidRequestMessage = 112;
} }
struct AuthRewardDelivery {
    std::uint32_t characterId = 0;
    std::uint32_t flags = 0;
    std::int32_t score = 0;
};
bool DecodeAuthRewardDelivery(const std::uint8_t* frame, std::size_t size, AuthRewardDelivery& result);
std::array<std::uint8_t, 11> EncodeAuthRewardQuery(std::uint32_t accountId, std::uint32_t characterId);
std::array<std::uint8_t, 19> EncodeAuthRewardAcknowledgement(std::uint32_t accountId, std::uint32_t flags,
                                                             std::int32_t score, std::uint32_t itemIndex);
} }
