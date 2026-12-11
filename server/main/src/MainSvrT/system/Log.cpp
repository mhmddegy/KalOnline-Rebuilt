#include "mainsvrt/system/Log.h"

#include <algorithm>
#include <cstdarg>
#include <cstring>
#include <share.h>
#include <vector>

namespace mainsvrt {
namespace {

constexpr std::size_t logWidth = 200;
constexpr std::size_t logHeight = 50;
constexpr COLORREF severityColors[] = {RGB(0, 0, 255), RGB(0, 0, 0), RGB(255, 0, 0)};

} // namespace

CLog::~CLog()
{
    for (std::FILE* file : files_) {
        if (file) {
            std::fclose(file);
        }
    }
}

void CLog::SetWindow(HWND window)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    window_ = window;
}

void CLog::Add(Level level, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    va_list measure;
    va_copy(measure, args);
    const int length = std::vsnprintf(nullptr, 0, format, measure);
    va_end(measure);
    if (length < 0) {
        va_end(args);
        return;
    }
    std::vector<char> text(static_cast<std::size_t>(length) + 1);
    std::vsnprintf(text.data(), text.size(), format, args);
    va_end(args);

    const std::lock_guard<std::mutex> lock(mutex_);
    if (lines_.size() == logHeight) {
        lines_.pop_front();
    }
    lines_.push_back({level, std::string(text.data(), (std::min)(std::strlen(text.data()), logWidth))});
    if (level != Info) {
        WriteFile(level, text.data());
    }
    if (window_) {
        InvalidateRect(window_, nullptr, TRUE);
    }
}

void CLog::WriteFile(Level level, const char* text)
{
    const std::time_t now = std::time(nullptr);
    std::tm local = {};
    if (localtime_s(&local, &now) != 0) {
        return;
    }

    const int year = local.tm_year % 100;
    const int month = local.tm_mon + 1;
    const int day = local.tm_mday;
    std::FILE*& file = files_[level];
    if (now >= nextDay_[level]) {
        if (file) {
            std::fclose(file);
            file = nullptr;
        }
        char path[MAX_PATH] = {};
        const char* extension = level == Normal ? ".log" : ".err.log";
        std::snprintf(path, sizeof path, "Log\\%02d%02d%02d%s", year, month, day, extension);
        std::tm midnight = local;
        midnight.tm_hour = 0;
        midnight.tm_min = 0;
        midnight.tm_sec = 0;
        nextDay_[level] = std::mktime(&midnight) + 86400;
        file = _fsopen(path, "ab", _SH_DENYNO);
    }

    if (file) {
        std::fprintf(file, "%02d/%02d/%02d %02d:%02d:%02d %s\r\n",
                     year, month, day, local.tm_hour, local.tm_min, local.tm_sec, text);
    }
}

void CLog::Flush()
{
    const std::lock_guard<std::mutex> lock(mutex_);
    for (std::FILE* file : files_) {
        if (file) {
            std::fflush(file);
        }
    }
}

void CLog::Paint(HWND window)
{
    PAINTSTRUCT paint = {};
    HDC dc = BeginPaint(window, &paint);
    RECT client = {};
    GetClientRect(window, &client);
    RECT header = {0, 0, client.right, 32};
    FillRect(dc, &header, GetSysColorBrush(COLOR_BTNFACE));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, GetSysColor(COLOR_BTNTEXT));
    constexpr char heading[] = "Activity log";
    TextOutA(dc, 12, 8, heading, sizeof heading - 1);

    HFONT font = static_cast<HFONT>(GetStockObject(ANSI_FIXED_FONT));
    const HGDIOBJ previousFont = SelectObject(dc, font);
    TEXTMETRICA metrics = {};
    GetTextMetricsA(dc, &metrics);
    const int rowHeight = metrics.tmHeight + 4;
    int y = 40;
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        const auto capacity = static_cast<std::size_t>((std::max)(0L, (client.bottom - y) / rowHeight));
        const auto visible = (std::min)(capacity, lines_.size());
        for (auto line = lines_.end() - static_cast<std::ptrdiff_t>(visible); line != lines_.end(); ++line) {
            SetTextColor(dc, severityColors[line->level]);
            TextOutA(dc, 12, y, line->text.c_str(), static_cast<int>(line->text.size()));
            y += rowHeight;
        }
    }
    SelectObject(dc, previousFont);
    EndPaint(window, &paint);
}

} // namespace mainsvrt
