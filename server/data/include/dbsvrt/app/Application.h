#pragma once

#include "dbsvrt/database/Database.h"
#include "dbsvrt/net/DBServer.h"
#include "dbsvrt/system/Logger.h"

#include <windows.h>

namespace dbsvrt { namespace app {

class Application {
public:
    Application();

    int Run(int argc, char** argv);
    bool Start(const char* configPath, HINSTANCE instance = nullptr, HWND parent = nullptr);
    void Stop();
    bool IsStarted() const { return started_; }
    unsigned AddIOThread();
    int ConnectionCount() const;
    int PendingWrite() const;
    int PendingPacket() const;
    system::Logger& Logger() { return logger_; }

private:
    bool OpenDatabase(HINSTANCE instance, HWND parent);

    system::Logger logger_;
    net::CDBServer server_;
    database::CDB db_;
    bool started_;
};

} } // namespace dbsvrt::app
