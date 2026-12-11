#include "authsvrt/system/Log.h"

#include "authsvrt/gui/GuiApp.h"
#include "authsvrt/gui/ScreenBuffer.h"

#include <cstdint>
#include <cstdio>
#include <ctime>
#include <mutex>

namespace authsvrt { namespace system {
namespace {

gui::ScreenBuffer g_screen;
std::FILE* g_files[3]{};
std::uint32_t g_nextRotation[3]{};
constexpr COLORREF kColors[] = { RGB(0, 0, 255), RGB(0, 0, 0), RGB(255, 0, 0) };

void WriteFileRow(int type, const char* message)
{
    const auto now = std::time(nullptr);
    std::tm local{};
    if (localtime_s(&local, &now) != 0) return;

    auto& file = g_files[type];
    if (static_cast<std::uint32_t>(now) >= g_nextRotation[type]) {
        if (file) std::fclose(file);
        char path[MAX_PATH];
        const char* pattern = type == 1 ? "AuL\\%02d%02d%02d.log" : "AuL\\%02d%02d%02d.err.log";
        std::sprintf(path, pattern, local.tm_year % 100, local.tm_mon + 1, local.tm_mday);

        // The original computes local midnight plus 86,400 seconds, including on DST transition days.
        std::tm midnight = local;
        midnight.tm_hour = midnight.tm_min = midnight.tm_sec = 0;
        g_nextRotation[type] = static_cast<std::uint32_t>(std::mktime(&midnight)) + 86400U;
        file = std::fopen(path, "ab");
    }
    if (file) {
        std::fprintf(file, "%02d/%02d/%02d %02d:%02d:%02d %s\r\n",
                     local.tm_year % 100, local.tm_mon + 1, local.tm_mday,
                     local.tm_hour, local.tm_min, local.tm_sec, message);
    }
}

} // namespace

gui::ScreenBuffer& CLog::Screen()
{
    return g_screen;
}

void CLog::AddV(int type, const char* format, va_list args)
{
    char message[1024]{};
    _vsnprintf_s(message, sizeof(message), _TRUNCATE, format, args);
    {
        std::lock_guard<gui::ScreenBuffer> lock(g_screen);
        g_screen.AddString(kColors[type], message);
        if (type >= 1) WriteFileRow(type, message);
    }
    gui::InvalidateLogScreen();
}

void CLog::Flush()
{
    std::lock_guard<gui::ScreenBuffer> lock(g_screen);
    for (auto* file : g_files) {
        if (file) std::fflush(file);
    }
}

void LOG_INFO(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    CLog::AddV(0, format, args);
    va_end(args);
}

void LOG_NORMAL(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    CLog::AddV(1, format, args);
    va_end(args);
}

void LOG_ERR(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    CLog::AddV(2, format, args);
    va_end(args);
}

} } // namespace authsvrt::system
