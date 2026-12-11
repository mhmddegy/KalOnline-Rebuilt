#pragma once

#include "mainsvrt/world/RewardBoxes.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt { namespace protocol {
namespace client_to_main { namespace rewardBox {
constexpr std::uint8_t armSelector = 2;
}}
namespace main_to_client { namespace rewardBox {
enum class CapacityMessage : std::uint8_t { Capacity = 40, Followup = 17 };
}}
namespace main_to_db { namespace rewardBox {
constexpr std::uint8_t sourceReason = 9, rewardReason = 2;
}}
struct RewardBoxRequest {
    RewardBoxCommand command = RewardBoxCommand::Open;
    RewardBoxVariant variant = RewardBoxVariant::Regular;
    std::uint8_t selector = 0;
};
// One decoded BYTE; trailing bytes belong to no additional field. A missing
// byte is bounded here rather than fabricating the Original stack destination.
bool DecodeRewardBoxRequest(std::uint8_t row, const std::uint8_t* data,
    std::size_t size, RewardBoxRequest& request) noexcept;
std::array<std::uint8_t, 4> EncodeRewardBoxCapacityMessage(
    main_to_client::rewardBox::CapacityMessage message);
}} // namespace mainsvrt::protocol
