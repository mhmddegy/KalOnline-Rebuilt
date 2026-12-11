#pragma once

#include <windows.h>

#include <array>
#include <cstdio>
#include <ctime>
#include <deque>
#include <mutex>
#include <string>

namespace mainsvrt {

class CLog {
public:
    enum Level { Info, Normal, Error };

    ~CLog();
    void SetWindow(HWND window);
    void Add(Level level, const char* format, ...);
    void Flush();
    void Paint(HWND window);

private:
    struct Line {
        Level level;
        std::string text;
    };

    void WriteFile(Level level, const char* text);

    std::mutex mutex_;
    std::deque<Line> lines_;
    std::array<std::FILE*, 3> files_ = {};
    std::array<std::time_t, 3> nextDay_ = {};
    HWND window_ = nullptr;
};

} // namespace mainsvrt
