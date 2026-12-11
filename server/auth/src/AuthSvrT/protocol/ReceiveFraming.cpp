#include "authsvrt/protocol/ReceiveFraming.h"
#include "authsvrt/protocol/PacketCodec.h"
#include "authsvrt/net/IOBuffer.h"

#include <cstring>

namespace authsvrt { namespace protocol {

FrameState InspectAuthFrame(const char* data, std::size_t available, std::uint16_t& size)
{
    if (available < sizeof(std::uint16_t)) return FrameState::NeedMore;

    const auto* bytes = reinterpret_cast<const std::uint8_t*>(data);
    const auto length = static_cast<std::uint16_t>(bytes[0] | (std::uint16_t{bytes[1]} << 8));
    if (length < sizeof(AUTHPACKET) || length > net::CIOBuffer::kCapacity) {
        return FrameState::Invalid;
    }
    if (available < length) return FrameState::NeedMore;
    size = length;
    return FrameState::Complete;
}

FrameState TakeCommandLine(char*& next, std::size_t& available, char*& line)
{
    while (available != 0 && *next == '\n') {
        ++next;
        --available;
    }
    if (available == 0) return FrameState::NeedMore;

    auto* end = static_cast<char*>(std::memchr(next, '\r', available));
    if (end == nullptr) {
        return available < net::CIOBuffer::kCapacity ? FrameState::NeedMore : FrameState::Invalid;
    }

    *end = '\0';
    line = next;
    available -= static_cast<std::size_t>(end + 1 - next);
    next = end + 1;
    return FrameState::Complete;
}

std::size_t WriteGameStartupFrame(std::uint8_t (&frame)[9], std::uint32_t timestamp, int country)
{
    const bool hasCountry = country >= 0;
    const std::uint16_t size = hasCountry ? 9 : 8;
    PacketWriter writer(frame, size);
    writer.Word(size);
    writer.Byte(static_cast<std::uint8_t>(GameReply::Version));
    writer.Byte(hasCountry ? 2 : 1);
    writer.Dword(timestamp);
    if (hasCountry) writer.Byte(static_cast<std::uint8_t>(country));
    return size;
}

} } // namespace authsvrt::protocol
