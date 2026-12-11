#pragma once

#include <cstdint>

namespace mainsvrt {
namespace protocol {

namespace client_message {
constexpr std::uint8_t serverStopping = 2;
constexpr std::uint8_t invalidCharacterName = 4;
constexpr std::uint8_t characterLoadFailed = 7;
constexpr std::uint8_t characterNotFound = 8;
constexpr std::uint8_t chatRecipientNotFound = 25;
constexpr std::uint8_t propertyAllocationDenied = 26;
constexpr std::uint8_t storageCapacity = 39;
constexpr std::uint8_t inventoryCapacity = 40;
constexpr std::uint8_t fishTrapTimer = 44;
constexpr std::uint8_t savedDestination = 80;
constexpr std::uint8_t friends = 83;
constexpr std::uint8_t mailbox = 85;
constexpr std::uint8_t characterDeletionRestricted = 103;
}

enum class CountdownUnit : std::uint8_t { Minutes = 0, Seconds = 1 };

} // namespace protocol
} // namespace mainsvrt
