#include "dbsvrt/gui/ScreenBuffer.h"

#include <cstdarg>
#include <cstdio>

namespace dbsvrt { namespace gui {

void ScreenBuffer::Open(int width, int height)
{
    width_ = width;
    height_ = height;
    lines_.reserve(static_cast<std::size_t>(height));
}

void ScreenBuffer::Add(COLORREF color, const char* format, ...)
{
    char buffer[1024] = {};
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    std::lock_guard<std::mutex> guard(mutex_);
    if (lines_.size() >= static_cast<std::size_t>(height_)) {
        lines_.erase(lines_.begin());
    }
    lines_.push_back({ color, buffer });
}

void ScreenBuffer::Clear()
{
    std::lock_guard<std::mutex> guard(mutex_);
    lines_.clear();
}

void ScreenBuffer::OnPaint(HWND hwnd)
{
    PAINTSTRUCT paint = {};
    HDC hdc = BeginPaint(hwnd, &paint);

    TEXTMETRICA metrics = {};
    GetTextMetricsA(hdc, &metrics);

    int y = 0;
    const int maxLines = metrics.tmHeight > 0 ? (paint.rcPaint.bottom + metrics.tmHeight - 1) / metrics.tmHeight : height_;

    {
        std::lock_guard<std::mutex> guard(mutex_);
        const std::size_t lockedFirst = lines_.size() > static_cast<std::size_t>(maxLines) ? lines_.size() - maxLines : 0;
        for (std::size_t i = lockedFirst; i < lines_.size(); ++i) {
            SetTextColor(hdc, lines_[i].color);
            TextOutA(hdc, 0, y, lines_[i].text.c_str(), static_cast<int>(lines_[i].text.size()));
            y += metrics.tmHeight;
        }
    }

    EndPaint(hwnd, &paint);
}

} } // namespace dbsvrt::gui
