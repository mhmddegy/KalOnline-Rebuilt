#include "dbsvrt/app/Application.h"

#include "dbsvrt/config/DBConfig.h"
#include "dbsvrt/net/IOObject.h"
#include "dbsvrt/net/IOSocket.h"
#include "dbsvrt/system/CrashDump.h"
#include "dbsvrt/system/DbLoginDialog.h"
#include "dbsvrt/system/IOException.h"
#include "dbsvrt/system/Registry.h"

#include <ctime>
#include <iostream>

namespace dbsvrt { namespace app {

Application::Application()
    : server_(logger_), started_(false)
{
}

int Application::Run(int argc, char** argv)
{
    const char* configPath = argc > 1 ? argv[1] : "DBConfig.txt";
    if (!Start(configPath)) {
        Stop();
        return 1;
    }

    logger_.Write(system::LogLevel::Info, "DBSvrT rebuild initialized. Press Ctrl+C to stop.");
    std::cout << "DBSvrT rebuild initialized. Press Enter to stop." << std::endl;
    std::cin.get();

    Stop();
    return 0;
}

bool Application::Start(const char* configPath, HINSTANCE instance, HWND parent)
{
    if (started_) return true;

    system::CIOException::Disable();
    system::CrashDump::Install();
    logger_.Open("Log");
    logger_.Write(system::LogLevel::Info, "Server started");

    if (!config::CDBConfig::Open(configPath)) {
        logger_.Write(system::LogLevel::Error, "'%s' File open failed at CDBConfig::Open", configPath);
        return false;
    }

    system::CIOException::Open(
        config::CDBConfig::s_strMailServer.c_str(),
        config::CDBConfig::s_strMailFrom.c_str(),
        config::CDBConfig::s_strMailTo.c_str());

    database::CDB::ConfigureDiagnostics(&logger_, parent, config::CDBConfig::s_nSqlTick);

    if (!OpenDatabase(instance, parent)) {
        logger_.Write(system::LogLevel::Error, "DB Login failed");
        return false;
    }

    db_.ExecuteNoData("DELETE Mail WHERE [Type] = %d AND [TimetE] <= %d", 0, static_cast<int>(std::time(nullptr)));

    if (!net::CIOObject::RegisterWait(config::CDBConfig::s_nNumberOfThreads)) {
        logger_.Write(system::LogLevel::Error, "RegisterWait error for timer");
        return false;
    }

    const int port = config::CDBConfig::s_nPort;
    if (!server_.Start(static_cast<u16>(port))) {
        net::CIOObject::ShutdownWait();
        logger_.Write(system::LogLevel::Error, "Server listen failed on port %d", port);
        return false;
    }

    started_ = true;
    std::time_t koreanTime = static_cast<std::time_t>(config::CDBConfig::s_nTimeStamp + 32400);
    std::tm ready = {};
    gmtime_s(&ready, &koreanTime);
    logger_.Write(
        system::LogLevel::Info,
        "Server is ready on port %d (time stamp: %02d/%02d/%02d %02d:%02d:%02d (KR))",
        port,
        ready.tm_year % 100,
        ready.tm_mon + 1,
        ready.tm_mday,
        ready.tm_hour,
        ready.tm_min,
        ready.tm_sec);
    logger_.Flush();
    system::CIOException::Enable();
    return true;
}

bool Application::OpenDatabase(HINSTANCE instance, HWND parent)
{
    system::Registry registry;
    system::DbLoginCredentials dbLogin;

    if (registry.ReadDbLoginCredentials(&dbLogin) &&
        db_.Open(config::CDBConfig::s_strODBC.c_str(), dbLogin.user.c_str(), dbLogin.password.c_str())) {
        return true;
    }

    db_.Disconnect();
    if (instance == nullptr) {
        if (!db_.LastError().empty()) {
            logger_.Write(system::LogLevel::Error, "Database connect failed: %s", db_.LastError().c_str());
        }
        return false;
    }

    while (system::DbLoginDialog::Show(instance, parent, &dbLogin)) {
        if (db_.Open(config::CDBConfig::s_strODBC.c_str(), dbLogin.user.c_str(), dbLogin.password.c_str())) {
            if (!registry.WriteDbLoginCredentials(dbLogin)) {
                logger_.Write(system::LogLevel::Error, "can't create registry key");
            }
            return true;
        }

        logger_.Write(system::LogLevel::Error, "Database connect failed: %s", db_.LastError().c_str());
        db_.Disconnect();
    }

    return false;
}

void Application::Stop()
{
    if (!started_) return;
    logger_.Write(system::LogLevel::Info, "Shutdown started");
    server_.Stop();
    server_.Shutdown();
    while (server_.Size() != 0) {
        Sleep(1000);
    }
    net::CIOSocket::CloseIOThread();
    net::CIOObject::ShutdownWait();
    net::CIOSocket::FreeIOThread();
    db_.Disconnect();
    config::CDBConfig::Close();
    logger_.Write(system::LogLevel::Info, "Shutdown completed");
    database::CDB::ConfigureDiagnostics(nullptr, nullptr, 5000);
    logger_.Close();
    started_ = false;
}

unsigned Application::AddIOThread()
{
    if (!started_) return 0;
    const unsigned threadId = net::CIOSocket::AddIOThread();
    if (threadId != 0) {
        ++config::CDBConfig::s_nNumberOfThreads;
        logger_.Write(system::LogLevel::Error, "Add thread count(%d) thread id(%x)", config::CDBConfig::s_nNumberOfThreads, threadId);
    }
    return threadId;
}

int Application::ConnectionCount() const
{
    return server_.Size();
}

int Application::PendingWrite() const
{
    return server_.PendingWrite();
}

int Application::PendingPacket() const
{
    return server_.PendingPacket();
}

} } // namespace dbsvrt::app
