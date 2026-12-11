#include "mainsvrt/gui/StatusScreen.h"

#include <cstdio>

namespace mainsvrt {
namespace {

void DrawTextLine(HDC dc, int x, int y, const char* text)
{
    TextOutA(dc, x, y, text, lstrlenA(text));
}

void DrawCounter(HDC dc, int y, const char* label, unsigned value)
{
    char line[80] = {};
    std::snprintf(line, sizeof line, "%s  %u", label, value);
    DrawTextLine(dc, 32, y, line);
}

void DrawSection(HDC dc, int y, const char* section)
{
    SetTextColor(dc, GetSysColor(COLOR_HIGHLIGHT));
    DrawTextLine(dc, 24, y, section);
    SetTextColor(dc, GetSysColor(COLOR_WINDOWTEXT));
}

void DrawCurrencyChange(HDC dc, std::int32_t value)
{
    char line[80] = {};
    std::snprintf(line, sizeof line, "Currency change  %d", static_cast<int>(value));
    DrawTextLine(dc, 32, 274, line);
}

} // namespace

void PaintStatusScreen(HWND window, const StatusMetrics& metrics)
{
    PAINTSTRUCT paint = {};
    const HDC dc = BeginPaint(window, &paint);
    RECT client = {};
    GetClientRect(window, &client);
    FillRect(dc, &client, GetSysColorBrush(COLOR_WINDOW));
    const RECT header{0, 0, client.right, 44};
    FillRect(dc, &header, GetSysColorBrush(COLOR_HIGHLIGHT));
    const HFONT font = CreateFontA(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                   DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    const auto previousFont = SelectObject(dc, font ? font : GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, GetSysColor(COLOR_HIGHLIGHTTEXT));
    DrawTextLine(dc, 24, 13, "Server status");

    DrawSection(dc, 62, "Connections");
    DrawCounter(dc, 87, "Current connections", metrics.currentConnections);
    DrawCounter(dc, 108, "Peak connections", metrics.peakConnections);

    DrawSection(dc, 145, "I/O activity");
    DrawCounter(dc, 170, "Busy workers", metrics.busyWorkers);
    DrawCounter(dc, 191, "DB output bytes", metrics.dbOutput);
    DrawCounter(dc, 212, "Auth output bytes", metrics.authOutput);

    DrawSection(dc, 249, "World state");
    DrawCurrencyChange(dc, metrics.currencyChange);
    DrawCounter(dc, 295, "Monsters", 0);
    DrawCounter(dc, 316, "NPCs", 0);

    SelectObject(dc, previousFont);
    if (font) {
        DeleteObject(font);
    }
    EndPaint(window, &paint);
}

} // namespace mainsvrt
