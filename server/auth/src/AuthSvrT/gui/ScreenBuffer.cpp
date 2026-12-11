#include "authsvrt/gui/ScreenBuffer.h"
#include "authsvrt/system/IOException.h"

#include <cstdio>
#include <cstring>
#include <intrin.h>

namespace authsvrt { namespace gui {

ScreenBuffer::ScreenBuffer()
    : width_(0), height_(0), pitch_(0), lineCount_(0)
{
    InitializeCriticalSection(&lock_);
}

ScreenBuffer::~ScreenBuffer()
{
    if (lockSites_[0] != 0) system::EBREAK();
    DeleteCriticalSection(&lock_);
}

#pragma optimize("y", off)
__declspec(noinline) void ScreenBuffer::lock()
{
    if (!TryEnterCriticalSection(&lock_)) EnterCriticalSection(&lock_);
    if (lockSites_[0] != 0) {
        system::ELOG("CIOCriticalSection::Enter EIP(%p %p)\n",
                     reinterpret_cast<void*>(lockSites_[0]), reinterpret_cast<void*>(lockSites_[1]));
        system::EBREAK();
    }
    system::RecordCallSites(lockSites_, _AddressOfReturnAddress());
}
#pragma optimize("", on)

void ScreenBuffer::unlock()
{
    if (lockSites_[0] == 0) system::EBREAK();
    lockSites_[1] = 0;
    lockSites_[0] = 0;
    LeaveCriticalSection(&lock_);
}

void ScreenBuffer::Open(int width, int height)
{
    EnterCriticalSection(&lock_);
    width_ = width;
    height_ = height;
    pitch_ = (width + 8) & ~3;
    lineCount_ = 0;
    storage_.assign(static_cast<std::size_t>(height_) * pitch_, 0);
    LeaveCriticalSection(&lock_);
}

void ScreenBuffer::Add(COLORREF color, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    AddV(color, format, args);
    va_end(args);
}

char* ScreenBuffer::AppendRow(COLORREF color)
{
    if (storage_.empty()) return nullptr;
    int line = lineCount_;
    if (lineCount_ == height_) {
        line = lineCount_ - 1;
        std::memmove(storage_.data(), storage_.data() + pitch_, static_cast<std::size_t>(pitch_) * line);
    } else {
        ++lineCount_;
    }
    unsigned char* row = storage_.data() + static_cast<std::size_t>(pitch_) * line;
    *reinterpret_cast<COLORREF*>(row) = color;
    return reinterpret_cast<char*>(row + sizeof(COLORREF));
}

void ScreenBuffer::AddV(COLORREF color, const char* format, va_list args)
{
    // Log and Status take the diagnostic lock around a group of updates.
    EnterCriticalSection(&lock_);
    if (char* text = AppendRow(color)) {
        // The pitch leaves at least one byte of padding after all width_ text bytes.
        std::vsnprintf(text, static_cast<std::size_t>(width_) + 1, format, args);
    }
    LeaveCriticalSection(&lock_);
}

void ScreenBuffer::AddString(COLORREF color, const char* string)
{
    EnterCriticalSection(&lock_);
    if (char* text = AppendRow(color)) std::strncpy(text, string, static_cast<std::size_t>(width_));
    LeaveCriticalSection(&lock_);
}

void ScreenBuffer::Empty()
{
    EnterCriticalSection(&lock_);
    lineCount_ = 0;
    LeaveCriticalSection(&lock_);
}

#ifdef AUTHSVRT_ODBC_FIXTURE
bool ScreenBuffer::RowMatchesFixture(int offsetFromEnd, COLORREF color, const char* value)
{
    bool matches = false;
    EnterCriticalSection(&lock_);
    if (offsetFromEnd >= 0 && offsetFromEnd < lineCount_) {
        const auto* row = storage_.data() + static_cast<std::size_t>(lineCount_ - 1 - offsetFromEnd) * pitch_;
        matches = *reinterpret_cast<const COLORREF*>(row) == color &&
            std::strncmp(reinterpret_cast<const char*>(row + sizeof(COLORREF)), value, width_) == 0;
    }
    LeaveCriticalSection(&lock_);
    return matches;
}

bool ScreenBuffer::CaptureFixture(HWND window, const char* path)
{
    HDC reference = GetDC(window);
    if (!reference) return false;
    HDC recording = CreateEnhMetaFileA(reference, path, nullptr, nullptr);
    ReleaseDC(window, reference);
    if (!recording) return false;
    Draw(recording, window);
    HENHMETAFILE image = CloseEnhMetaFile(recording);
    return image != nullptr && DeleteEnhMetaFile(image);
}
#endif

void ScreenBuffer::OnPaint(HWND window)
{
    PAINTSTRUCT paint = {};
    HDC dc = BeginPaint(window, &paint);
    Draw(dc, window);
    EndPaint(window, &paint);
}

void ScreenBuffer::Draw(HDC dc, HWND window)
{
    TEXTMETRICA metrics = {};
    RECT client = {};
    GetTextMetricsA(dc, &metrics);
    GetClientRect(window, &client);
    EnterCriticalSection(&lock_);
    int visibleLines = metrics.tmHeight ? client.bottom / metrics.tmHeight : 0;
    unsigned char* row = storage_.data();
    if (lineCount_ > visibleLines) {
        row += static_cast<std::size_t>(lineCount_ - visibleLines) * pitch_;
    } else {
        visibleLines = lineCount_;
    }
    int y = 0;
    while (visibleLines-- > 0) {
        SetTextColor(dc, *reinterpret_cast<COLORREF*>(row));
        const char* text = reinterpret_cast<const char*>(row + sizeof(COLORREF));
        TextOutA(dc, 0, y, text, static_cast<int>(std::strlen(text)));
        row += pitch_;
        y += metrics.tmHeight;
    }
    LeaveCriticalSection(&lock_);
}

} } // namespace authsvrt::gui
