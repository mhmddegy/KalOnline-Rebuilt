#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt { namespace protocol {
namespace main_to_client { namespace paired_pvp {
constexpr std::uint8_t unavailable = 62;
constexpr std::uint8_t tooFar = 63;
constexpr std::uint8_t declined = 64;
constexpr std::uint8_t control = 65;
enum class Side : std::uint8_t { Sender=0, Target=1 };
enum class Mode : std::uint8_t { Countdown=0, Started=1, Won=2, Lost=3, Expired=4,
    NearbyAccepted=5, NearbyEnded=6, NearbyExpired=7 };
}}
namespace client_to_main { namespace paired_pvp {
constexpr std::int32_t surrenderLanguage = 911;
}}

using PairedPvpPacket = std::vector<std::uint8_t>;
bool DecodePairedPvpRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& actorId);
bool DecodePairedPvpAnswer(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    std::uint8_t& answer, std::uint32_t& actorId);
std::array<std::uint8_t,7> EncodePairedPvpRequest(std::uint32_t actorId);
std::array<std::uint8_t,4> EncodePairedPvpTooFar();
std::array<std::uint8_t,5> EncodePairedPvpUnavailable(main_to_client::paired_pvp::Side side);
PairedPvpPacket EncodePairedPvpDeclined(const std::string& name);
PairedPvpPacket EncodePairedPvpCountdown(const std::string& name, std::uint8_t remaining);
std::array<std::uint8_t,9> EncodePairedPvpStarted(std::uint32_t actorId);
PairedPvpPacket EncodePairedPvpResult(main_to_client::paired_pvp::Mode mode, const std::string& name);
PairedPvpPacket EncodePairedPvpNearby(main_to_client::paired_pvp::Mode mode,
    const std::string& first, const std::string& second);
bool IsPairedPvpSurrender(const std::uint8_t* text, std::size_t size, const std::string& configuredCommand);
}} // namespace mainsvrt::protocol
