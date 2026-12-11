#pragma once

#include <cstdarg>

namespace authsvrt { namespace gui { class ScreenBuffer; } }

namespace authsvrt { namespace system {

class CLog {
public:
    static gui::ScreenBuffer& Screen();
    static void Flush();

private:
    static void AddV(int type, const char* format, va_list args);

    friend void LOG_INFO(const char* format, ...);
    friend void LOG_NORMAL(const char* format, ...);
    friend void LOG_ERR(const char* format, ...);
};

void LOG_INFO(const char* format, ...);
void LOG_NORMAL(const char* format, ...);
void LOG_ERR(const char* format, ...);

} } // namespace authsvrt::system
