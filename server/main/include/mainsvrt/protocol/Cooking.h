#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt { namespace protocol {
namespace client_to_main { namespace cooking {
enum class Mode : std::uint8_t { SevenColumns=0, ThreeColumns=1 };
}}
namespace main_to_client { namespace cooking {
constexpr std::uint8_t started = 49;
constexpr std::uint8_t failed = 51;
constexpr std::uint8_t invalidModeClose = 1;
}}
namespace main_to_auth { namespace cooking {
constexpr std::uint8_t invalidModeLogout = 1;
}}
namespace main_to_db { namespace cooking {
constexpr std::uint8_t consumeReason = 16;
constexpr std::uint8_t rewardReason = 2;
}}

struct CookingRequest {
    std::uint8_t mode = 0;
    std::array<std::uint16_t,7> amounts{};
};
enum class CookingDecode { Complete, Malformed, InvalidMode };
CookingDecode DecodeCookingRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    CookingRequest& result);
std::array<std::uint8_t,4> EncodeCookingStarted();
std::array<std::uint8_t,5> EncodeCookingFailure(std::uint8_t mode);
}} // namespace mainsvrt::protocol
