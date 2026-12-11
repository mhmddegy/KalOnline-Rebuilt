#include "dbsvrt/system/Logger.h"

#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <direct.h>
#include <windows.h>

namespace dbsvrt { namespace system {

bool Logger::Open(const std::string& directory)
{
    std::lock_guard<std::mutex> guard(mutex_);
    directory_ = directory.empty() ? "Log" : directory;
    _mkdir(directory_.c_str());
    next_.fill(0);
    return true;
}

void Logger::Close()
{
    std::lock_guard<std::mutex> guard(mutex_);
    for (std::size_t i = 0; i < files_.size(); ++i) {
        if (files_[i].is_open()) files_[i].close();
    }
}

void Logger::Flush()
{
    std::lock_guard<std::mutex> guard(mutex_);
    for (std::size_t i = 0; i < files_.size(); ++i) {
        if (files_[i].is_open()) files_[i].flush();
    }
}

void Logger::Write(LogLevel level, const char* format, ...)
{
    char stackBuffer[1024] = {};
    va_list args;
    va_start(args, format);
    const int written = vsnprintf(stackBuffer, sizeof(stackBuffer), format, args);
    va_end(args);
    if (written < 0) stackBuffer[0] = '\0';

    std::lock_guard<std::mutex> guard(mutex_);
    const int type = TypeFromLevel(level);
    if (screenSink_ != nullptr) {
        screenSink_(screenSinkContext_, type, ColorForType(type), stackBuffer);
    }

    if (type < 1 || type > 2) return;

    std::time_t now = std::time(nullptr);
    std::tm local = {};
    localtime_s(&local, &now);
    RotateIfNeeded(type, local, now);

    if (files_[type].is_open()) {
        char line[1100] = {};
        const int length = std::snprintf(
            line,
            sizeof(line),
            "%02d/%02d/%02d %02d:%02d:%02d %s\r\n",
            local.tm_year % 100,
            local.tm_mon + 1,
            local.tm_mday,
            local.tm_hour,
            local.tm_min,
            local.tm_sec,
            stackBuffer);
        if (length > 0) {
            files_[type].write(line, length);
        }
    }
}

void Logger::SetScreenSink(ScreenSink sink, void* context)
{
    std::lock_guard<std::mutex> guard(mutex_);
    screenSink_ = sink;
    screenSinkContext_ = context;
}

int Logger::TypeFromLevel(LogLevel level) const
{
    switch (level) {
    case LogLevel::Debug: return 0;
    case LogLevel::Info: return 1;
    case LogLevel::Warning:
    case LogLevel::Error: return 2;
    default: return 1;
    }
}

unsigned long Logger::ColorForType(int type) const
{
    switch (type) {
    case 0: return 0x00ff0000;
    case 1: return 0x00000000;
    case 2: return 0x000000ff;
    default: return 0x00000000;
    }
}

void Logger::RotateIfNeeded(int type, const std::tm& local, std::time_t now)
{
    if (now < next_[type] && files_[type].is_open()) return;

    if (files_[type].is_open()) {
        files_[type].close();
    }

    char path[MAX_PATH] = {};
    if (type == 1) {
        std::snprintf(
            path,
            sizeof(path),
            "%s\\%02d%02d%02d.log",
            directory_.c_str(),
            local.tm_year % 100,
            local.tm_mon + 1,
            local.tm_mday);
    } else {
        std::snprintf(
            path,
            sizeof(path),
            "%s\\%02d%02d%02d.err.log",
            directory_.c_str(),
            local.tm_year % 100,
            local.tm_mon + 1,
            local.tm_mday);
    }

    files_[type].open(path, std::ios::out | std::ios::app | std::ios::binary);

    std::tm midnight = local;
    midnight.tm_sec = 0;
    midnight.tm_min = 0;
    midnight.tm_hour = 0;
    next_[type] = std::mktime(&midnight) + 86400;
}

Logger::Logger()
    : directory_("Log"),
      screenSink_(nullptr),
      screenSinkContext_(nullptr)
{
    next_.fill(0);
}

} } // namespace dbsvrt::system
