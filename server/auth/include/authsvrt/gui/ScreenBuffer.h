#pragma once

#include <windows.h>

#include <cstdarg>
#include <vector>

namespace authsvrt { namespace gui {

class ScreenBuffer {
public:
    ScreenBuffer();
    ~ScreenBuffer();
    ScreenBuffer(const ScreenBuffer&) = delete;
    ScreenBuffer& operator=(const ScreenBuffer&) = delete;

    void Open(int width, int height);
    void Add(COLORREF color, const char* format, ...);
    void AddString(COLORREF color, const char* string);
    void Empty();
    void OnPaint(HWND window);
#ifdef AUTHSVRT_ODBC_FIXTURE
    bool CaptureFixture(HWND window, const char* path);
    bool RowMatchesFixture(int offsetFromEnd, COLORREF color, const char* value);
#endif
    void lock();
    void unlock();

private:
    void Draw(HDC dc, HWND window);
    char* AppendRow(COLORREF color);
    void AddV(COLORREF color, const char* format, va_list args);

    int width_;
    int height_;
    int pitch_;
    int lineCount_;
    CRITICAL_SECTION lock_;
    DWORD lockSites_[2]{};
    std::vector<unsigned char> storage_;
};

} } // namespace authsvrt::gui
