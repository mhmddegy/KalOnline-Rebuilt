#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {
namespace main_to_db {
namespace quest { constexpr std::uint8_t itemReason = 16; }
namespace fishTrap { constexpr std::uint8_t itemReason = 2; }
}
namespace client_to_main {
namespace quest_state { constexpr std::uint32_t controlKey = 0x17710003; }
}
namespace main_to_client {
namespace quest_state { constexpr std::uint8_t blockedControl = 9; }
}
std::array<std::uint8_t, 4> EncodeQuestStateControl();
bool DecodeQuestRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::uint32_t& key);
std::array<std::uint8_t, 10> EncodeQuestPointWrite(std::uint32_t owner, std::uint8_t property, std::uint16_t value);
std::array<std::uint8_t, 7> EncodeQuestFlagNotice(std::uint16_t quest, std::uint8_t flag, std::uint8_t cleared);
std::array<std::uint8_t, 11> EncodeQuestFlagWrite(std::uint32_t owner, std::uint16_t quest, std::uint8_t flag,
                                                std::uint8_t cleared, bool insert);
} // namespace protocol
} // namespace mainsvrt
