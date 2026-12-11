#pragma once

#include "dbsvrt/compat/Types.h"

#include <mutex>
#include <string>
#include <vector>

namespace dbsvrt { namespace gui {

class ScreenBuffer {
public:
    void Open(int width, int height);
    void Add(COLORREF color, const char* format, ...);
    void Clear();
    void OnPaint(HWND hwnd);

private:
    struct Line {
        COLORREF color;
        std::string text;
    };

    int width_;
    int height_;
    std::mutex mutex_;
    std::vector<Line> lines_;
};

} } // namespace dbsvrt::gui
