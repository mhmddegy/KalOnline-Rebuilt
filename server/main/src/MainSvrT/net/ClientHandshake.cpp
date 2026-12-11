#include "mainsvrt/net/ClientHandshake.h"

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/system/ServerRandom.h"

namespace mainsvrt {
namespace {

#include "ClientSubstitution.inc"

struct DecodingRows {
    DecodingRows()
    {
        for (unsigned row = 0; row < 64; ++row) {
            for (unsigned value = 0; value < 256; ++value) {
                bytes[row][wireRows[row][value]] = static_cast<std::uint8_t>(value);
            }
        }
    }

    std::uint8_t bytes[64][256];
};

void WriteUInt32(std::uint8_t* target, std::uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i) {
        target[i] = static_cast<std::uint8_t>(value >> (i * 8));
    }
}

} // namespace

std::uint8_t CClientHandshake::DecodeByte(std::uint8_t row, std::uint8_t value)
{
    static const DecodingRows decoding;
    return decoding.bytes[row & 63][value];
}

std::uint8_t CClientHandshake::EncodeByte(std::uint8_t row, std::uint8_t value)
{
    return wireRows[row & 63][value];
}

std::uint32_t CClientHandshake::DecodeDword(std::uint8_t row, const std::uint8_t* bytes)
{
    std::uint32_t value = 0;
    for (unsigned i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(DecodeByte(row, bytes[i])) << (i * 8);
    }
    return value;
}

CClientHandshake::CloseReply CClientHandshake::MakeCloseReply(std::uint8_t row, CloseReason reason)
{
    const auto& encoding = wireRows[row & 63];
    return {{4, 0, encoding[protocol::main_to_client::close], encoding[static_cast<std::uint8_t>(reason)]}};
}

CClientHandshake::Keepalive CClientHandshake::MakeKeepalive(std::uint8_t row)
{
    return {{3, 0, wireRows[row & 63][protocol::main_to_client::keepalive]}};
}

CClientHandshake::Greeting CClientHandshake::MakeGreeting(const CMainConfig& config, std::uint32_t serverStarted,
                                                           CServerRandom& random)
{
    Greeting result = {};
    result.row = static_cast<std::uint8_t>(1 + random.Next() % 63u);
    result.challenge = static_cast<std::int32_t>(100000u + random.Next() % 1999900001u);
    auto& greeting = result.bytes;
    greeting[0] = static_cast<std::uint8_t>(greeting.size());
    greeting[2] = protocol::main_to_client::greeting;
    WriteUInt32(greeting.data() + 3, static_cast<std::uint32_t>(result.challenge));
    greeting[7] = result.row;
    WriteUInt32(greeting.data() + 8, static_cast<std::uint32_t>(config.timeStamp));
    WriteUInt32(greeting.data() + 12, serverStarted);
    WriteUInt32(greeting.data() + 16, config.systemFlags);
    WriteUInt32(greeting.data() + 20, config.eventFlags);
    greeting[24] = static_cast<std::uint8_t>(config.serverId);
    greeting[25] = static_cast<std::uint8_t>(config.ageLimit);
    greeting[26] = static_cast<std::uint8_t>(config.country);
    for (std::size_t i = 2; i < greeting.size(); ++i) {
        greeting[i] = wireRows[0][greeting[i]];
    }
    return result;
}

} // namespace mainsvrt
