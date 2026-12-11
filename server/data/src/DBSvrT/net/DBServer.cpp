#include "dbsvrt/net/DBServer.h"

#include "dbsvrt/net/DBSocket.h"

#include <cstdio>

namespace dbsvrt { namespace net {

CDBServer::CDBServer(system::Logger& logger)
    : logger_(logger)
{
}

std::unique_ptr<CIOSocket> CDBServer::CreateSocket(SOCKET socket, const sockaddr_in& address)
{
    std::unique_ptr<CIOSocket> client(new CSocket(logger_, address.sin_addr));
    client->Attach(socket);
    return client;
}

void CDBServer::LogError(const char* format, int value)
{
    char buffer[256] = {};
    std::snprintf(buffer, sizeof(buffer), format, value);
    logger_.Write(system::LogLevel::Error, "%s", buffer);
}

} } // namespace dbsvrt::net
