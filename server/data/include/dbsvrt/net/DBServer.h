#pragma once

#include "dbsvrt/net/IOServer.h"
#include "dbsvrt/system/Logger.h"

namespace dbsvrt { namespace net {

class CDBServer : public CIOServer {
public:
    explicit CDBServer(system::Logger& logger);

protected:
    std::unique_ptr<CIOSocket> CreateSocket(SOCKET socket, const sockaddr_in& address) override;
    void LogError(const char* format, int value) override;

private:
    system::Logger& logger_;
};

} } // namespace dbsvrt::net
