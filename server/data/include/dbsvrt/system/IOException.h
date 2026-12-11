#pragma once

#include <ctime>
#include <string>

namespace dbsvrt { namespace system {

class CIOException {
public:
    static void Initialize();
    static void Open(const char* mailServer, const char* mailFrom, const char* mailTo);
    static bool Enable();
    static long Disable();
    static long IsEnable();
    static void SendMail();
    static void ELog(const char* format, ...);
    static void DumpStack(int threadCount, void** threadHandles, unsigned* threadIds);
    static void PrepareExceptionOutputPaths();
    static void Lock();
    static void Unlock();

    static const std::string& MailServer() { return mailServer_; }
    static const std::string& MailFrom() { return mailFrom_; }
    static const std::string& MailTo() { return mailTo_; }
    static const std::string& ExceptionDirectory() { return exceptionDirectory_; }
    static const std::string& ExceptionBodyPath() { return exceptionBodyPath_; }
    static const std::string& DumpPath() { return dumpPath_; }
    static const std::string& FinalExceptionBodyPath() { return finalExceptionBodyPath_; }
    static const std::string& FinalDumpPath() { return finalDumpPath_; }
    static std::time_t StartTime() { return startTime_; }

private:
    static void BuildPath(std::string* path, const char* fileName);
    static void BuildDirectoryPath(std::string* path, const char* directoryName);

    static volatile long enabled_;
    static bool initialized_;
    static std::string mailServer_;
    static std::string mailFrom_;
    static std::string mailTo_;
    static std::string exceptionDirectory_;
    static std::string exceptionBodyPath_;
    static std::string dumpPath_;
    static std::string finalExceptionBodyPath_;
    static std::string finalDumpPath_;
    static std::time_t startTime_;
    static void* criticalSection_;
};

} } // namespace dbsvrt::system
