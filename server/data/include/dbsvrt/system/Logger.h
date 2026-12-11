#pragma once

#include <fstream>
#include <array>
#include <ctime>
#include <mutex>
#include <string>

namespace dbsvrt { namespace system {

enum class LogLevel {
    Debug,
    Info,
    Warning,
    Error
};

class Logger {
public:
    typedef void (*ScreenSink)(void* context, int type, unsigned long color, const char* text);

    Logger();
    bool Open(const std::string& directory);
    void Close();
    void Flush();
    void Write(LogLevel level, const char* format, ...);
    void SetScreenSink(ScreenSink sink, void* context);

private:
    int TypeFromLevel(LogLevel level) const;
    unsigned long ColorForType(int type) const;
    void RotateIfNeeded(int type, const std::tm& local, std::time_t now);

    std::mutex mutex_;
    std::string directory_;
    std::array<std::ofstream, 3> files_;
    std::array<std::time_t, 3> next_;
    ScreenSink screenSink_;
    void* screenSinkContext_;
};

} } // namespace dbsvrt::system
