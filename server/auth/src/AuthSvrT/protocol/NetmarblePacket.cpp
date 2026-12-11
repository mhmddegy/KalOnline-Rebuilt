#include "authsvrt/protocol/NetmarblePacket.h"
#include "authsvrt/protocol/PacketCodec.h"

#include <cstring>

namespace authsvrt { namespace protocol {

NMPACKET NetmarbleHandshake(std::uint32_t gameCode, std::uint32_t serverCode)
{
    NMPACKET packet{};
    packet.opcode = 1001;
    packet.payloadSize = 8;
    PacketWriter writer(packet.data, packet.payloadSize);
    writer.Dword(gameCode);
    writer.Dword(serverCode);
    return packet;
}

bool NetmarbleLoginFrame(NMPACKET& packet, std::uint32_t socketId, std::uint32_t currentUsers,
                        std::uint32_t clientId, std::uint32_t address, std::uint32_t port,
                        const char* account, const char* password)
{
    NMUserInfo info{};
    if (std::strlen(account) >= sizeof(info.account) || std::strlen(password) >= sizeof(info.password)) {
        return false;
    }

    info.socketId = socketId;
    info.currentUsers = currentUsers;
    std::strcpy(info.account, account);
    std::strcpy(info.password, password);
    PacketWriter writer(info.userNumber, sizeof(info.userNumber));
    writer.Dword(clientId);
    writer.Dword(address);
    writer.Dword(port);
    packet = {};
    packet.opcode = 1053;
    packet.payloadSize = sizeof(info);
    std::memcpy(packet.data, &info, sizeof(info));
    return true;
}

} } // namespace authsvrt::protocol
