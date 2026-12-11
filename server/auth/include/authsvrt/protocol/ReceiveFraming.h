#pragma once

#include <cstddef>
#include <cstdint>

namespace authsvrt { namespace protocol {

#pragma pack(push, 1)
struct AUTHPACKET {
    std::uint16_t size;
    std::uint8_t type;
};
#pragma pack(pop)

static_assert(sizeof(AUTHPACKET) == 3, "AUTHPACKET header size");
static_assert(offsetof(AUTHPACKET, type) == 2, "AUTHPACKET opcode offset");

// A2S_PROTOCOL values written to the single-byte AUTHPACKET opcode field.
enum class GameReply : std::uint8_t {
    Version = 0,
    Login = 1,
    User = 2,
    UserAll = 3,
    Kickout = 4,
    Block = 5,
    Free = 6,
    Event = 7,
    RequestCopy = 8,
    AnswerRequestCopy = 9,
    Notice = 12
};

enum class FrameState { NeedMore, Complete, Invalid };

// Returns the complete frame length, including the header, on Complete.
FrameState InspectAuthFrame(const char* data, std::size_t available, std::uint16_t& size);

// Skips leading LF and replaces the first CR with a null terminator on Complete.
FrameState TakeCommandLine(char*& next, std::size_t& available, char*& line);

std::size_t WriteGameStartupFrame(std::uint8_t (&frame)[9], std::uint32_t timestamp, int country);

} } // namespace authsvrt::protocol
