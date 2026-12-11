#include "ClientConnection.h"

#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <cstring>

namespace mainsvrt {

void CClientListener::BroadcastNotice(const char* text)
{
    if (!text || !*text) {
        return;
    }
    const auto length = std::strlen(text);
    constexpr DWORD headerSize = 3;
    if (length > Connection::bufferSize - headerSize - 1) {
        return;
    }
    std::array<std::uint8_t, Connection::bufferSize> packet;
    const auto size = headerSize + static_cast<DWORD>(length) + 1;
    protocol::WriteU16(packet.data(), static_cast<std::uint16_t>(size));
    packet[2] = protocol::main_to_client::notice;
    std::memcpy(packet.data() + headerSize, text, length + 1);
    BroadcastCharacterPacket(packet.data(), size);
}

void CClientListener::BroadcastShutdownCountdown(protocol::CountdownUnit unit, std::uint8_t remaining)
{
    const std::uint8_t packet[] = {5, 0, protocol::main_to_client::messageWithValue,
                                  static_cast<std::uint8_t>(unit), remaining};
    BroadcastCharacterPacket(packet, sizeof packet);
}

void CClientListener::BroadcastServerStopping()
{
    const std::uint8_t packet[] = {4, 0, protocol::main_to_client::message,
                                  protocol::client_message::serverStopping};
    BroadcastCharacterPacket(packet, sizeof packet);
}

void CClientListener::BroadcastCharacterPacket(const std::uint8_t* packet, DWORD size)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    for (auto entry = clients_.begin(); entry != clients_.end();) {
        const auto owner = (entry++)->second;
        auto& client = *owner;
        if (client.loadedCharacter && client.socket != INVALID_SOCKET && !client.finishAfterWrite &&
            !QueueOutput(client, packet, size, true)) {
            Retire(client);
        }
    }
}

} // namespace mainsvrt
