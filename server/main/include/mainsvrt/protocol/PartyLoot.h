#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt {
namespace protocol {
namespace main_to_db {
namespace partyLoot {
constexpr std::uint8_t itemReason = 25;
}
}
namespace main_to_client {
namespace partyLoot {
namespace awarded {
constexpr std::uint8_t item = 42;
}
}
}
std::vector<std::uint8_t> EncodePartyLootAwarded(const std::string& name, std::uint16_t index);
} // namespace protocol
} // namespace mainsvrt
