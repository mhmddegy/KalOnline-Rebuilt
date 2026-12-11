#include "dbsvrt/gui/GuiApp.h"

#include "dbsvrt/config/DBConfig.h"
#include "dbsvrt/gui/Resource.h"
#include "dbsvrt/net/IOSocket.h"
#include "dbsvrt/system/CrashDump.h"
#include "dbsvrt/system/IOException.h"

#include <process.h>

namespace {

constexpr DWORD kOriginalWindowExStyle = 0x300;
constexpr DWORD kOriginalWindowStyle = 0x00CF0000;
constexpr UINT kOriginalStopTimerMs = 0x36EE80;
constexpr UINT kOriginalStatusTimerMs = 0x0BB8;
constexpr COLORREF kInfoColor = RGB(0, 0, 0);
constexpr COLORREF kErrorColor = RGB(192, 0, 0);

dbsvrt::gui::GuiApp* GetGui(HWND hwnd)
{
    return reinterpret_cast<dbsvrt::gui::GuiApp*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
}

void TestException()
{
    dbsvrt::system::CIOException::ELog("Exception Test\n");
    __try {
        *reinterpret_cast<volatile int*>(0) = 0;
    } __except (dbsvrt::system::CrashDump::WriteExceptionDump(GetExceptionInformation()), EXCEPTION_EXECUTE_HANDLER) {
    }
}

} // namespace

namespace dbsvrt { namespace gui {

GuiApp::GuiApp()
    : instance_(nullptr),
      hwnd_(nullptr),
      activeScreen_(&mainScreen_),
      ioThreadCount_(0),
      startThread_(nullptr),
      stopThread_(nullptr),
      startThreadId_(0),
      stopThreadId_(0),
      stopStarted_(0)
{
}

int GuiApp::Run(HINSTANCE instance, int showCommand)
{
    instance_ = instance;

    char title[100] = {};
    char className[100] = {};
    LoadStringA(instance, IDS_APP_TITLE, title, sizeof(title));
    LoadStringA(instance, IDC_DBSVRT, className, sizeof(className));
    if (title[0] == '\0') lstrcpyA(title, "DBSvr");
    if (className[0] == '\0') lstrcpyA(className, "DBSvr");

    mainScreen_.Open(200, 50);
    statusScreen_.Open(80, 20);
    activeScreen_ = &mainScreen_;

    if (!MyRegisterClass(instance) || !InitInstance(instance, showCommand)) {
        return 0;
    }

    HACCEL accelerator = LoadAcceleratorsA(instance, MAKEINTRESOURCEA(IDC_DBSVRT));
    startThread_ = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, StartThread, this, 0, &startThreadId_));

    MSG msg = {};
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        if (!TranslateAcceleratorA(msg.hwnd, accelerator, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return static_cast<int>(msg.wParam);
}

unsigned __stdcall GuiApp::StartThread(void* arg)
{
    GuiApp* gui = reinterpret_cast<GuiApp*>(arg);
    return gui != nullptr ? gui->StartServer() : 0;
}

unsigned __stdcall GuiApp::StopThread(void* arg)
{
    const ULONG_PTR packed = reinterpret_cast<ULONG_PTR>(arg);
    GuiApp* gui = reinterpret_cast<GuiApp*>(packed & ~static_cast<ULONG_PTR>(1));
    const bool closeWindow = (packed & 1) != 0;
    return gui != nullptr ? gui->StopServer(closeWindow) : 0;
}

void GuiApp::LogSink(void* context, int, unsigned long color, const char* text)
{
    GuiApp* gui = reinterpret_cast<GuiApp*>(context);
    if (gui != nullptr) {
        gui->AddLogLine(color, text);
    }
}

ATOM GuiApp::MyRegisterClass(HINSTANCE instance)
{
    char className[100] = {};
    LoadStringA(instance, IDC_DBSVRT, className, sizeof(className));
    if (className[0] == '\0') lstrcpyA(className, "DBSvr");

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = instance;
    wc.hIcon = LoadIconA(instance, MAKEINTRESOURCEA(IDI_DBSVRT));
    if (!wc.hIcon) wc.hIcon = LoadIconA(nullptr, IDI_APPLICATION);
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszMenuName = MAKEINTRESOURCEA(IDC_DBSVRT);
    wc.lpszClassName = className;
    wc.hIconSm = LoadIconA(instance, MAKEINTRESOURCEA(IDI_SMALL));
    if (!wc.hIconSm) wc.hIconSm = LoadIconA(nullptr, IDI_APPLICATION);
    return RegisterClassExA(&wc);
}

bool GuiApp::InitInstance(HINSTANCE instance, int showCommand)
{
    char title[100] = {};
    char className[100] = {};
    LoadStringA(instance, IDS_APP_TITLE, title, sizeof(title));
    LoadStringA(instance, IDC_DBSVRT, className, sizeof(className));
    if (title[0] == '\0') lstrcpyA(title, "DBSvr");
    if (className[0] == '\0') lstrcpyA(className, "DBSvr");

    hwnd_ = CreateWindowExA(
        kOriginalWindowExStyle,
        className,
        title,
        kOriginalWindowStyle,
        CW_USEDEFAULT,
        0,
        CW_USEDEFAULT,
        0,
        nullptr,
        nullptr,
        instance,
        this);

    if (!hwnd_) return false;
    ShowWindow(hwnd_, showCommand);
    UpdateWindow(hwnd_);
    return true;
}

unsigned GuiApp::StartServer()
{
    application_.Logger().SetScreenSink(LogSink, this);
    if (application_.Start("DBConfig.txt", instance_, hwnd_)) {
        ioThreadCount_ = config::CDBConfig::s_nNumberOfThreads;
    }
    if (hwnd_ != nullptr) InvalidateRect(hwnd_, nullptr, TRUE);
    return 0;
}

unsigned GuiApp::StopServer(bool closeWindow)
{
    if (startThread_ != nullptr) {
        WaitForSingleObject(startThread_, INFINITE);
    }

    application_.Stop();
    if (closeWindow && hwnd_ != nullptr) {
        PostMessageA(hwnd_, WM_CLOSE, 0, 0);
    }
    return 0;
}

void GuiApp::BeginStopServer(bool closeWindow)
{
    if (!system::CIOException::Disable()) return;
    stopStarted_ = 1;

    if (stopThread_ != nullptr) {
        CloseHandle(stopThread_);
        stopThread_ = nullptr;
    }

    const ULONG_PTR packed = reinterpret_cast<ULONG_PTR>(this) | (closeWindow ? 1u : 0u);
    stopThread_ = reinterpret_cast<HANDLE>(_beginthreadex(
        nullptr,
        0,
        StopThread,
        reinterpret_cast<void*>(packed),
        0,
        &stopThreadId_));
    if (stopThread_ == nullptr) {
        system::CIOException::Enable();
        stopStarted_ = 0;
        return;
    }

    SelectMainScreen();
    if (hwnd_ != nullptr) InvalidateRect(hwnd_, nullptr, TRUE);
}

void GuiApp::AddLogLine(unsigned long color, const char* text)
{
    mainScreen_.Add(static_cast<COLORREF>(color), "%s", text != nullptr ? text : "");
    if (activeScreen_ == &mainScreen_ && hwnd_ != nullptr) {
        InvalidateRect(hwnd_, nullptr, TRUE);
    }
}

LRESULT CALLBACK GuiApp::WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_NCCREATE) {
        CREATESTRUCTA* create = reinterpret_cast<CREATESTRUCTA*>(lParam);
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }

    GuiApp* gui = GetGui(hwnd);
    if (gui) {
        return gui->HandleMessage(hwnd, message, wParam, lParam);
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}

LRESULT GuiApp::HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CREATE:
        SetTimer(hwnd, TIMER_STOP_CHECK, kOriginalStopTimerMs, nullptr);
        return 0;

    case WM_COMMAND: {
        const WORD command = LOWORD(wParam);
        switch (command) {
        case IDC_ABOUT:
            DialogBoxParamA(instance_, MAKEINTRESOURCEA(IDD_ABOUTBOX), hwnd, About, 0);
            return 0;
        case IDC_EXIT:
            PostMessageA(hwnd, WM_CLOSE, 0, 0);
            return 0;
        case IDM_STOP_SERVER:
            BeginStopServer(lParam != 0);
            return 0;
        case IDM_LOG_VIEW:
            SelectMainScreen();
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case IDM_EXCEPTION_TEST:
            SelectMainScreen();
            application_.Logger().Write(system::LogLevel::Debug, "Exception test started");
            UpdateWindow(hwnd);
            TestException();
            application_.Logger().Write(system::LogLevel::Debug, "Exception test completed");
            return 0;
        case IDM_STACK_DUMP:
            SelectMainScreen();
            application_.Logger().Write(system::LogLevel::Debug, "Stack dump started");
            UpdateWindow(hwnd);
            net::CIOSocket::DumpStack();
            application_.Logger().Write(system::LogLevel::Debug, "Stack dump completed");
            return 0;
        case IDM_FLUSH_LOG:
            SelectMainScreen();
            application_.Logger().Flush();
            application_.Logger().Write(system::LogLevel::Debug, "Log Flushed");
            return 0;
        case IDM_ADD_IO_THREAD:
        {
            const unsigned threadId = application_.AddIOThread();
            if (threadId != 0) {
                ioThreadCount_ = config::CDBConfig::s_nNumberOfThreads;
            }
            SelectMainScreen();
            return 0;
        }
        case IDM_SHOW_STATUS:
            SelectStatusScreen();
            UpdateStatus();
            SetTimer(hwnd, TIMER_STATUS, kOriginalStatusTimerMs, nullptr);
            return 0;
        default:
            return DefWindowProcA(hwnd, message, wParam, lParam);
        }
    }

    case WM_TIMER:
        if (wParam == TIMER_STATUS) {
            UpdateStatus();
            return 0;
        }
        return 0;

    case WM_PAINT:
        activeScreen_->OnPaint(hwnd);
        return 0;

    case WM_CLOSE:
        if (application_.IsStarted()) {
            const int result = MessageBoxA(hwnd, "Do you shutdown system?", "DBSvr", MB_YESNOCANCEL);
            if (result == IDYES) {
                PostMessageA(hwnd, WM_COMMAND, IDM_STOP_SERVER, 1);
                return 0;
            }
            if (result == IDCANCEL) {
                return 0;
            }
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (stopThread_ != nullptr) {
            WaitForSingleObject(stopThread_, INFINITE);
            CloseHandle(stopThread_);
            stopThread_ = nullptr;
        }
        if (startThread_ != nullptr) {
            WaitForSingleObject(startThread_, INFINITE);
            CloseHandle(startThread_);
            startThread_ = nullptr;
        }
        application_.Stop();
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcA(hwnd, message, wParam, lParam);
    }
}

INT_PTR CALLBACK GuiApp::About(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    if (message == WM_INITDIALOG) return TRUE;
    if (message == WM_COMMAND && (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)) {
        EndDialog(dialog, LOWORD(wParam));
        return TRUE;
    }
    return FALSE;
}

void GuiApp::UpdateStatus()
{
    statusScreen_.Clear();
    statusScreen_.Add(kInfoColor, " Running Thread : %d", ioThreadCount_);
    statusScreen_.Add(kInfoColor, " Running DB Thread: %d", ioThreadCount_);
    statusScreen_.Add(kInfoColor, " Pending Output : %d", application_.PendingWrite());
    statusScreen_.Add(kInfoColor, " Pending Packet : %d", application_.PendingPacket());
    if (hwnd_) InvalidateRect(hwnd_, nullptr, TRUE);
}

void GuiApp::SelectMainScreen()
{
    KillTimer(hwnd_, TIMER_STATUS);
    activeScreen_ = &mainScreen_;
}

void GuiApp::SelectStatusScreen()
{
    activeScreen_ = &statusScreen_;
}

} } // namespace dbsvrt::gui

int APIENTRY WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand)
{
    dbsvrt::gui::GuiApp app;
    return app.Run(instance, showCommand);
}
