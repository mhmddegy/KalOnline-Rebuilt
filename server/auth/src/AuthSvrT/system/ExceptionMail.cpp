#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <winsock2.h>

#include "authsvrt/system/IOException.h"

#include <cstdio>
#include <cstring>

namespace authsvrt { namespace system {
namespace {

constexpr DWORD kSocketTimeout = 5000;
constexpr int kSmtpBuffer = 2048;

struct SmtpSocket {
    SOCKET socket = INVALID_SOCKET;

    ~SmtpSocket()
    {
        if (socket != INVALID_SOCKET) closesocket(socket);
        WSACleanup();
    }
};

template <typename... Args>
bool SendLine(SOCKET socket, const char* format, Args... args)
{
    char buffer[kSmtpBuffer];
    const int size = std::snprintf(buffer, sizeof(buffer), format, args...);
    return size > 0 && size < kSmtpBuffer && send(socket, buffer, size, 0) > 0;
}

void ReceiveReply(SOCKET socket)
{
    char buffer[kSmtpBuffer];
    recv(socket, buffer, sizeof(buffer), 0);
}

bool SendBody(SOCKET socket, const char* path)
{
    const HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return true;

    char chunk[1024];
    DWORD count;
    while (ReadFile(file, chunk, sizeof(chunk), &count, nullptr) && count) {
        if (send(socket, chunk, count, 0) > 0) continue;
        CloseHandle(file);
        return false;
    }
    CloseHandle(file);
    return true;
}

bool SendSmtpMessage(SOCKET socket, const char* from, const char* to, const char* bodyPath)
{
    ReceiveReply(socket);
    if (!SendLine(socket, "HELO www.inixsoft.com\r\n")) return false;
    ReceiveReply(socket);
    if (!SendLine(socket, "MAIL From: <%s>\r\n", from)) return false;
    ReceiveReply(socket);

    const char* recipient = to + std::strspn(to, " ,");
    while (*recipient) {
        const auto length = std::strcspn(recipient, ",");
        if (!SendLine(socket, "RCPT To: <%.*s>\r\n", static_cast<int>(length), recipient)) return false;
        ReceiveReply(socket);
        recipient += length;
        recipient += std::strspn(recipient, " ,");
    }
    if (!SendLine(socket, "DATA\r\n")) return false;
    ReceiveReply(socket);

    sockaddr_in local{};
    int size = sizeof(local);
    getsockname(socket, reinterpret_cast<sockaddr*>(&local), &size);
    const auto& ip = local.sin_addr.S_un.S_un_b;
    if (!SendLine(socket, "From: <%s>\r\n", from) ||
        !SendLine(socket, "Subject: Exception (%d.%d.%d.%d)\r\n\r\n\r\n", ip.s_b1, ip.s_b2, ip.s_b3, ip.s_b4) ||
        !SendBody(socket, bodyPath) || !SendLine(socket, "\r\n.\r\n")) return false;
    ReceiveReply(socket);
    if (!SendLine(socket, "QUIT\r\n")) return false;
    ReceiveReply(socket);
    return true;
}

} // namespace

bool CIOException::SendMail(const char* host, const char* from, const char* to, const char* bodyPath)
{
    WSADATA data{};
    if (WSAStartup(MAKEWORD(2, 2), &data) != 0) return false;
    SmtpSocket connection;
    const SOCKET socketHandle = connection.socket = socket(AF_INET, SOCK_STREAM, 0);
    if (socketHandle == INVALID_SOCKET) return false;
    const auto* timeout = reinterpret_cast<const char*>(&kSocketTimeout);
    if (setsockopt(socketHandle, SOL_SOCKET, SO_RCVTIMEO, timeout, sizeof(kSocketTimeout)) == SOCKET_ERROR ||
        setsockopt(socketHandle, SOL_SOCKET, SO_SNDTIMEO, timeout, sizeof(kSocketTimeout)) == SOCKET_ERROR) return false;

    sockaddr_in endpoint{};
    endpoint.sin_family = AF_INET;
    if (bind(socketHandle, reinterpret_cast<const sockaddr*>(&endpoint), sizeof(endpoint)) == SOCKET_ERROR) return false;
    endpoint.sin_addr.s_addr = inet_addr(host);
    if (endpoint.sin_addr.s_addr == INADDR_NONE) {
        const hostent* address = gethostbyname(host);
        if (!address || address->h_length != sizeof(endpoint.sin_addr) || !address->h_addr_list[0]) return false;
        std::memcpy(&endpoint.sin_addr, address->h_addr_list[0], sizeof(endpoint.sin_addr));
    }
    endpoint.sin_port = htons(25);
    return connect(socketHandle, reinterpret_cast<const sockaddr*>(&endpoint), sizeof(endpoint)) != SOCKET_ERROR &&
        SendSmtpMessage(socketHandle, from, to, bodyPath);
}

} } // namespace authsvrt::system
