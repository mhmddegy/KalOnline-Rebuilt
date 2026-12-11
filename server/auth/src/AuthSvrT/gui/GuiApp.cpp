#include <winsock2.h>

#include "authsvrt/gui/GuiApp.h"
#include "authsvrt/gui/ScreenBuffer.h"
#include "authsvrt/auth/Login.h"
#include "authsvrt/auth/ProtocolSocket.h"
#include "authsvrt/billing/BillingSocket.h"
#include "authsvrt/database/Database.h"
#include "authsvrt/netmarble/NMSocket.h"
#include "authsvrt/system/IOException.h"
#include "authsvrt/system/Log.h"

#include <atomic>
#include <ctime>
#include <mutex>
#include <process.h>
#ifdef AUTHSVRT_ODBC_FIXTURE
#include <cstdlib>
#endif

namespace authsvrt { namespace gui {
namespace {

using system::CLog;
using system::CIOException;
using system::LOG_ERR;
using system::LOG_INFO;
using system::LOG_NORMAL;

HINSTANCE g_instance = nullptr;
bool g_repackGui = false;
HWND g_window = nullptr;
HANDLE g_startThread = nullptr;
#ifdef AUTHSVRT_ODBC_FIXTURE
bool g_failStopThread = false;
#endif
constexpr UINT kBackendStopped = WM_APP + 1;
char g_title[100] = {};
char g_windowClass[100] = {};
ScreenBuffer g_statusScreen;
std::atomic<ScreenBuffer*> g_currentScreen{&CLog::Screen()};

constexpr UINT_PTR kNoticeTimer = 2;
constexpr int kNoticeText = 1000;
constexpr int kNoticeStartYear = 1012;
constexpr int kNoticeShutdown = 1016;
constexpr int kNoticeEndYear = 1017;
constexpr int kNoticeInterval = 1021;
constexpr int kNoticeShutdownMinutes = 1022;
char g_noticeText[512]{};
std::tm g_noticeStartDate{};
std::tm g_noticeEndDate{};
std::time_t g_noticeStart = 0;
std::time_t g_noticeEnd = 0;
unsigned int g_noticeInterval = 60;

void SetNoticeMenu(HWND window, bool active)
{
    const auto menu = GetMenu(window);
    EnableMenuItem(menu, IDM_NOTICE_START, MF_BYCOMMAND | (active ? MF_GRAYED : MF_ENABLED));
    EnableMenuItem(menu, IDM_NOTICE_STOP, MF_BYCOMMAND | (active ? MF_ENABLED : MF_GRAYED));
}

void SetNoticeDate(HWND dialog, int first, const std::tm& date)
{
    SetDlgItemInt(dialog, first, date.tm_year + 1900, TRUE);
    SetDlgItemInt(dialog, first + 1, date.tm_mon + 1, TRUE);
    SetDlgItemInt(dialog, first + 2, date.tm_mday, TRUE);
    SetDlgItemInt(dialog, first + 3, date.tm_hour, TRUE);
}

std::time_t ReadNoticeDate(HWND dialog, int first, std::tm& date)
{
    date.tm_year = static_cast<int>(GetDlgItemInt(dialog, first, nullptr, FALSE)) - 1900;
    date.tm_mon = static_cast<int>(GetDlgItemInt(dialog, first + 1, nullptr, FALSE)) - 1;
    date.tm_mday = static_cast<int>(GetDlgItemInt(dialog, first + 2, nullptr, FALSE));
    date.tm_hour = static_cast<int>(GetDlgItemInt(dialog, first + 3, nullptr, FALSE));
    return std::mktime(&date);
}

void SetNoticeError(HWND dialog, const char* message, const char* title, int control)
{
    MessageBoxA(dialog, message, title, MB_OK);
    if (control) SetFocus(GetDlgItem(dialog, control));
}

INT_PTR CALLBACK Notice(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    if (message == WM_INITDIALOG) {
        if (g_noticeStart == 0 || g_noticeEnd == 0) {
            const auto now = std::time(nullptr);
            localtime_s(&g_noticeStartDate, &now);
            g_noticeStartDate.tm_min = 0;
            g_noticeStartDate.tm_sec = 0;
            g_noticeEndDate = g_noticeStartDate;
        }
        SetDlgItemTextA(dialog, kNoticeText, g_noticeText);
        SetNoticeDate(dialog, kNoticeStartYear, g_noticeStartDate);
        SetNoticeDate(dialog, kNoticeEndYear, g_noticeEndDate);
        SetDlgItemInt(dialog, kNoticeInterval, g_noticeInterval, TRUE);
        return TRUE;
    }
    if (message != WM_COMMAND) return FALSE;
    switch (LOWORD(wParam)) {
    case IDCANCEL:
        EndDialog(dialog, 0);
        return TRUE;
    case kNoticeShutdown: {
        if (HIWORD(wParam) != BN_CLICKED) return FALSE;
        const bool shutdown = IsDlgButtonChecked(dialog, kNoticeShutdown) != BST_UNCHECKED;
        for (int field = 0; field < 4; ++field) {
            EnableWindow(GetDlgItem(dialog, kNoticeStartYear + field), !shutdown);
            EnableWindow(GetDlgItem(dialog, kNoticeEndYear + field), !shutdown);
        }
        EnableWindow(GetDlgItem(dialog, kNoticeInterval), !shutdown);
        EnableWindow(GetDlgItem(dialog, kNoticeShutdownMinutes), shutdown);
        return FALSE;
    }
    case IDOK:
        break;
    default:
        return FALSE;
    }

    GetDlgItemTextA(dialog, kNoticeText, g_noticeText, sizeof(g_noticeText));
    if (IsDlgButtonChecked(dialog, kNoticeShutdown) != BST_UNCHECKED) {
        const auto minutes = GetDlgItemInt(dialog, kNoticeShutdownMinutes, nullptr, FALSE);
        if (minutes > 60) {
            SetNoticeError(dialog, "Shutdown Time Setting Error. (Max 60)", "Shutdown Error", kNoticeShutdownMinutes);
            return TRUE;
        }
        if (minutes) LOG_NORMAL("All main server will be closed after %d min.", static_cast<int>(minutes));
        else LOG_NORMAL("Shutdown is canceled.");
        auth::CServer::BroadcastNotice(static_cast<int>(minutes), g_noticeText);
    } else {
        if (!*g_noticeText) {
            SetNoticeError(dialog, "Input Notice.", "Notice Error", kNoticeText);
            return TRUE;
        }
        g_noticeStart = ReadNoticeDate(dialog, kNoticeStartYear, g_noticeStartDate);
        g_noticeEnd = ReadNoticeDate(dialog, kNoticeEndYear, g_noticeEndDate);
        const auto interval = GetDlgItemInt(dialog, kNoticeInterval, nullptr, FALSE);
        g_noticeInterval = interval < 1440 ? interval : 1440;
        if (g_noticeStart >= g_noticeEnd || std::time(nullptr) >= g_noticeEnd) {
            SetNoticeError(dialog, "Term of Notice Setting Error.", "Notice Error", 0);
            return TRUE;
        }
        SetTimer(g_window, kNoticeTimer, g_noticeInterval * 60000U, nullptr);
        SetNoticeMenu(g_window, true);
        auth::CServer::BroadcastNotice(-1, g_noticeText);
    }
    EndDialog(dialog, 1);
    return TRUE;
}

void UpdateStatus(HWND window)
{
    {
        std::lock_guard<ScreenBuffer> guard(g_statusScreen);
        g_statusScreen.Empty();
        g_statusScreen.Add(0, " Running Thread : %d", static_cast<int>(net::CIOSocket::RunningWorkers()));
        g_statusScreen.Add(0, " Running DB Thread: %d", static_cast<int>(database::CDB::s_nCount));
        g_statusScreen.Add(0, " Pending NM Auth Output : %d", static_cast<int>(netmarble::CNMSocket::PendingOutput()));
        g_statusScreen.Add(0, " Pending Output : %d", static_cast<int>(auth::CServer::PendingWrite()));
        g_statusScreen.Add(0, " Pending Packet : %d", static_cast<int>(auth::CServer::PendingPacket()));
        g_statusScreen.Add(0, " ====================");
        g_statusScreen.Add(0, " Total Max User: %d (%d)", static_cast<int>(auth::CSocket::MaxUserCount()),
                           static_cast<int>(auth::CSocket::MaxPaidUserCount()));
        g_statusScreen.Add(0, " Total Current User: %d (%d)", static_cast<int>(auth::CSocket::UserCount()),
                           static_cast<int>(auth::CSocket::PaidUserCount()));
    }
    InvalidateRect(window, nullptr, TRUE);
}

void StopRuntime(auth::CServer& game, auth::CCmdServer& command)
{
    command.Stop();
    game.Stop();
    auth::CServer::Shutdown();
    netmarble::CNMSocket::Stop();
    billing::CBillingSocket::Stop();
    do {
        Sleep(1000);
    } while (auth::CServer::PendingPacket() != 0);
    net::CIOSocket::CloseIOThread();
}

void CloseBackend()
{
    database::CDB::Close();
    config::CAuthConfig::Close();
}

#ifdef AUTHSVRT_ODBC_FIXTURE
void RecordBackendClose(const char* stage, DWORD length)
{
    if (const char* path = std::getenv("AUTHSVRT_SHUTDOWN_ORDER_CAPTURE")) {
        const HANDLE file = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, OPEN_ALWAYS,
                                        FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) {
            DWORD written;
            WriteFile(file, stage, length, &written, nullptr);
            CloseHandle(file);
        }
    }
}
#endif

enum class ShutdownResult { StartupExit, PeerStartupExit, StopThread };

struct Listeners {
    auth::CServer game;
    auth::CCmdServer command;
};

Listeners& ServerListeners()
{
    static Listeners listeners;
    return listeners;
}

unsigned __stdcall StopThread(void* closeWindow)
{
    LOG_NORMAL("Shutdown started");
    auto& listeners = ServerListeners();
    StopRuntime(listeners.game, listeners.command);
#ifdef AUTHSVRT_ODBC_FIXTURE
    RecordBackendClose("close-started\n", sizeof("close-started\n") - 1);
#endif
    CloseBackend();
#ifdef AUTHSVRT_ODBC_FIXTURE
    RecordBackendClose("close-finished\n", sizeof("close-finished\n") - 1);
#endif
    WaitForSingleObject(g_startThread, INFINITE);
    LOG_NORMAL("Shutdown completed. (MaxUser:%d)", static_cast<int>(auth::CSocket::MaxUserCount()));
    CLog::Flush();
    PostMessageA(g_window, kBackendStopped, 0, 0);
    if (closeWindow) PostMessageA(g_window, WM_CLOSE, 0, 0);
    return 0;
}

bool OpenBackend()
{
    using config::CAuthConfig;
    using database::CDB;

#ifdef AUTHSVRT_ODBC_FIXTURE
    const char* connection = std::getenv("AUTHSVRT_SHUTDOWN_CAPTURE_ODBC");
    const bool configOpened = connection ? CAuthConfig::OpenFixture() : CAuthConfig::Open();
#else
    const bool configOpened = CAuthConfig::Open();
#endif
    if (!configOpened) {
        LOG_ERR("Config is invalid");
        return false;
    }
    CIOException::Open(CAuthConfig::s_strMailServer.c_str(), CAuthConfig::s_strMailFrom.c_str(),
                      CAuthConfig::s_strMailTo.c_str());
#ifdef AUTHSVRT_ODBC_FIXTURE
    // Keep native handle cleanup on this disposable integrated connection.
    if (connection) return CDB::OpenFixture(connection, false);
#endif
    if (!CDB::Open(CAuthConfig::s_strODBC.c_str())) {
        LOG_ERR("DB open failed");
        CAuthConfig::Close();
        return false;
    }
    return true;
}

ShutdownResult RunServices()
{
    using config::CAuthConfig;
    using net::CIOSocket;

    // IDA 0x403804 falls through to Billing regardless of the pool setup result.
    CIOSocket::CreateIOThread(CAuthConfig::s_nNumberOfThreads, CIOSocket::WorkerRetirement::Suspend);
    // Both peer startup failures jump directly to the native thread epilogue.
    if (!billing::CBillingSocket::Start() || !netmarble::CNMSocket::Start()) {
        return ShutdownResult::PeerStartupExit;
    }
    auto& listeners = ServerListeners();
    auth::CLogin::Start();
    billing::CBillingLogin::Start(CAuthConfig::s_nSystem);
    listeners.game.Start();
    listeners.command.Start();
    if (g_repackGui) {
        const std::time_t koreanTimestamp = static_cast<std::time_t>(CAuthConfig::s_nTimeStamp) + 32400;
        std::tm date{};
        gmtime_s(&date, &koreanTimestamp);
        LOG_NORMAL("Server is ready on port %d, %d (time stamp: %02d/%02d/%02d %02d:%02d:%02d (KR))",
                   CAuthConfig::s_nPort, CAuthConfig::s_nCmdPort, date.tm_year % 100, date.tm_mon + 1,
                   date.tm_mday, date.tm_hour, date.tm_min, date.tm_sec);
    } else {
        LOG_NORMAL("Server ready on ports %d/%d. (Version: 1 ENG)",
                   CAuthConfig::s_nPort, CAuthConfig::s_nCmdPort);
    }
    CLog::Flush();
    CIOException::Enable();
    CIOSocket::WaitThread();
    return ShutdownResult::StopThread;
}

ShutdownResult RunBackend()
{
    return OpenBackend() ? RunServices() : ShutdownResult::StartupExit;
}

unsigned RunStartup(const char* mutexName)
{
    CIOException::Disable();
    auto stopped = ShutdownResult::StartupExit;
    // Keep any returned handle open until process exit. The native gate uses only GetLastError.
    CreateMutexA(nullptr, FALSE, mutexName);
    if (GetLastError() != ERROR_SUCCESS) {
        LOG_INFO("Another Server is running");
    } else {
        LOG_NORMAL("Server started");
        WSADATA winsock{};
        const int error = WSAStartup(MAKEWORD(2, 2), &winsock);
        if (error == 0) {
            stopped = RunBackend();
            // The GUI retains the startup handle and lets process exit reclaim the backend.
            if (stopped == ShutdownResult::PeerStartupExit) return 0;
        } else {
            LOG_ERR("WSAStartup error 0x%x", static_cast<unsigned>(error));
        }
    }
    if (stopped != ShutdownResult::StopThread) {
        PostMessageA(g_window, kBackendStopped, 0, 0);
    }
    return 0;
}

unsigned __stdcall StartThread(void*)
{
    return RunStartup("Global\\KAL_AuthSvr");
}

INT_PTR CALLBACK About(HWND dialog, UINT message, WPARAM wParam, LPARAM)
{
    if (message == WM_INITDIALOG) return TRUE;
    if (message == WM_COMMAND && (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)) {
        EndDialog(dialog, LOWORD(wParam));
        return TRUE;
    }
    return FALSE;
}

LRESULT CALLBACK WndProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDM_ABOUT:
            DialogBoxParamA(g_instance, MAKEINTRESOURCEA(IDD_ABOUTBOX), window, About, 0);
            return 0;
        case IDM_EXIT:
            PostMessageA(window, WM_CLOSE, 0, 0);
            return 0;
        case IDM_CLEAR_LOGIN:
            auth::CLogin::Stop();
            LOG_INFO("[ All Login Data is cleared ]");
            return 0;
        case IDM_SHUTDOWN: {
            if (!CIOException::Disable()) return 0;
            HANDLE thread = nullptr;
            unsigned int threadId = 0;
#ifdef AUTHSVRT_ODBC_FIXTURE
            if (g_failStopThread) g_failStopThread = false;
            else
#endif
                thread = reinterpret_cast<HANDLE>(_beginthreadex(
                    nullptr, 0, StopThread, reinterpret_cast<void*>(lParam), 0, &threadId));
            if (thread) CloseHandle(thread);
            KillTimer(window, 1);
            g_currentScreen = &CLog::Screen();
            InvalidateRect(window, nullptr, TRUE);
            return 0;
        }
        case IDM_VIEW_LOG:
            KillTimer(window, 1);
            g_currentScreen = &CLog::Screen();
            InvalidateRect(window, nullptr, TRUE);
            return 0;
        case IDM_LOG_FLUSH:
            KillTimer(window, 1);
            g_currentScreen = &CLog::Screen();
            CLog::Flush();
            LOG_INFO("Log Flushed");
            return 0;
        case IDM_STACK_DUMP:
            KillTimer(window, 1);
            g_currentScreen = &CLog::Screen();
            LOG_INFO("Stack dump started");
            UpdateWindow(window);
            net::CIOSocket::DumpStack();
            LOG_INFO("Stack dump completed");
            return 0;
        case IDM_EXCEPTION:
            KillTimer(window, 1);
            g_currentScreen = &CLog::Screen();
            LOG_INFO("Exception test started");
            UpdateWindow(window);
            system::TestException();
            LOG_INFO("Exception test completed");
            return 0;
        case IDM_ADD_THREAD: {
            const unsigned int id = net::CIOSocket::AddIOThread();
            auto& count = config::CAuthConfig::s_nNumberOfThreads;
            const int configuredCount = id ? ++count : count.load();
            KillTimer(window, 1);
            g_currentScreen = &CLog::Screen();
            LOG_ERR("Add thread count(%d) thread id(%x)", configuredCount, id);
            return 0;
        }
        case IDM_VIEW_STATUS:
            KillTimer(window, 1);
            g_currentScreen = &g_statusScreen;
            UpdateStatus(window);
            SetTimer(window, 1, 3000, nullptr);
            return 0;
        case IDM_NOTICE_START:
            if (g_repackGui) DialogBoxParamA(g_instance, MAKEINTRESOURCEA(IDD_NOTICE), window, Notice, 0);
            return 0;
        case IDM_NOTICE_STOP:
            if (g_repackGui) {
                KillTimer(window, kNoticeTimer);
                SetNoticeMenu(window, false);
            }
            return 0;
        default:
            return DefWindowProcA(window, message, wParam, lParam);
        }
    case WM_TIMER:
        if (wParam == 1) UpdateStatus(window);
        if (wParam == kNoticeTimer && g_repackGui) {
            const auto now = std::time(nullptr);
            if (g_noticeStart < now && now < g_noticeEnd) {
                auth::CServer::BroadcastNotice(-1, g_noticeText);
            } else {
                PostMessageA(window, WM_COMMAND, IDM_NOTICE_STOP, 0);
            }
        }
        return 0;
#ifdef AUTHSVRT_ODBC_FIXTURE
    case WM_APP + 2:
        if (const char* path = std::getenv("AUTHSVRT_SCREEN_CAPTURE")) {
            g_currentScreen.load()->CaptureFixture(window, path);
        }
        return 0;
#endif
    case WM_PAINT:
        g_currentScreen.load()->OnPaint(window);
        return 0;
    case WM_CLOSE:
        if (CIOException::IsEnable()) {
            const int response = g_repackGui
                ? MessageBoxA(window, "Do you shutdown system?", "AuthSvr", MB_YESNOCANCEL)
                : MessageBoxA(window, "Shutdown the server?", "Authsvr", MB_YESNOCANCEL);
            if (response == IDYES) {
                PostMessageA(window, WM_COMMAND, IDM_SHUTDOWN, 1);
                return 0;
            }
            if (response == IDCANCEL) return 0;
        }
        DestroyWindow(window);
        return 0;
    case kBackendStopped:
        if (g_startThread != nullptr) {
            WaitForSingleObject(g_startThread, INFINITE);
            CloseHandle(g_startThread);
            g_startThread = nullptr;
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcA(window, message, wParam, lParam);
    }
}

ATOM RegisterWindowClass(HINSTANCE instance)
{
    WNDCLASSEXA windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WndProc;
    windowClass.hInstance = instance;
    windowClass.hIcon = LoadIconA(instance, MAKEINTRESOURCEA(IDI_AUTHSVRT));
    windowClass.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszMenuName = MAKEINTRESOURCEA(IDR_MAINFRAME);
    windowClass.lpszClassName = g_windowClass;
    windowClass.hIconSm = LoadIconA(instance, MAKEINTRESOURCEA(IDI_SMALL));
    return RegisterClassExA(&windowClass);
}

bool InitInstance(HINSTANCE instance, int showCommand)
{
    g_instance = instance;
    g_window = CreateWindowExA(
        g_repackGui ? WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE : WS_EX_LEFT | WS_EX_LTRREADING,
        g_windowClass,
        g_title,
        WS_OVERLAPPEDWINDOW,
        g_repackGui ? CW_USEDEFAULT : 0,
        0,
        g_repackGui ? CW_USEDEFAULT : 624,
        g_repackGui ? 0 : 256,
        nullptr,
        nullptr,
        instance,
        nullptr);
    if (!g_window) return false;
    ShowWindow(g_window, showCommand);
    UpdateWindow(g_window);
    return true;
}

int RunMessageLoop(HACCEL accelerator)
{
    MSG message{};
    while (GetMessageA(&message, nullptr, 0, 0)) {
        if (!accelerator || !TranslateAcceleratorA(message.hwnd, accelerator, &message)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    }
    return static_cast<int>(message.wParam);
}

} // namespace

HWND MainWindow()
{
    return g_window;
}

void InvalidateLogScreen()
{
    if (g_window && g_currentScreen == &CLog::Screen()) InvalidateRect(g_window, nullptr, TRUE);
}

#ifdef AUTHSVRT_ODBC_FIXTURE
void FailNextStopThreadFixture()
{
    g_failStopThread = true;
}

void SetStartupThreadFixture(HANDLE thread)
{
    g_startThread = thread;
}

void RunServicesFixture()
{
    RunServices();
}

void RunStartupFixture(const char* mutexName)
{
    RunStartup(mutexName);
}

int RunMessageLoopFixture()
{
    return RunMessageLoop(nullptr);
}

HWND CreateMenuFixtureWindow()
{
    constexpr char className[] = "AuthSvrTMenuFixture";
    WNDCLASSA windowClass{};
    windowClass.lpfnWndProc = WndProc;
    windowClass.hInstance = GetModuleHandleA(nullptr);
    windowClass.lpszClassName = className;
    if (!RegisterClassA(&windowClass)) return nullptr;
    CLog::Screen().Open(200, 50);
    g_statusScreen.Open(80, 20);
    g_currentScreen = &CLog::Screen();
    g_window = CreateWindowExA(0, className, "", WS_OVERLAPPEDWINDOW, 0, 0, 624, 256,
                               nullptr, nullptr, windowClass.hInstance, nullptr);
    return g_window;
}

ScreenBuffer& ActiveScreenFixture()
{
    return *g_currentScreen.load();
}
#endif

int Run(HINSTANCE instance, int showCommand)
{
    g_repackGui = FindResourceA(instance, MAKEINTRESOURCEA(IDD_NOTICE), RT_DIALOG) != nullptr;
    LoadStringA(instance, IDS_APP_TITLE, g_title, 100);
    LoadStringA(instance, IDC_AUTHSVRT, g_windowClass, 100);
    RegisterWindowClass(instance);
    CLog::Screen().Open(200, 50);
    g_statusScreen.Open(80, 20);
    g_currentScreen = &CLog::Screen();
    if (!InitInstance(instance, showCommand)) return 0;

    HACCEL accelerator = LoadAcceleratorsA(instance, MAKEINTRESOURCEA(IDR_MAINFRAME));
    unsigned threadId = 0;
    g_startThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, StartThread, nullptr, 0, &threadId));

    // WinMain returns to the CRT even when the startup thread is still active.
    return RunMessageLoop(accelerator);
}

} } // namespace authsvrt::gui
